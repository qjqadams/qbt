#include <stdio.h>
#include <sys/errno.h>
#include <sys/select.h>
#include <unistd.h>
#include <sys/time.h>
#include "port.h"

#define TIMER_MAX_NUM (16)

typedef struct {
	void *param;
	async_func_t func;
} pipe_msg_t;

typedef struct loop_timer_s {
    struct timeval expired_time;
	void *param;
	timeout_cb_t cb;
    unsigned char is_valid;
} loop_timer_t;
loop_timer_t loop_timers[TIMER_MAX_NUM];

static int s_highest_fd = -1;
static fd_set s_descriptors_read = {0};
static fd_set s_descriptors_write = {0};
static int s_pipe_fd[2] = {0};
// static int s_uart_fd = 0;
static unsigned char is_loop = 0;

static void posix_transport_send(unsigned char *data, unsigned short data_len, cb_fun_t sent_cb)
{
    return;
}

static void posix_transport_receive(unsigned char *data, unsigned short data_len, cb_fun_t received_cb)
{
    return;
}

static void posix_async_call_func(async_func_t func, void *param)
{
    pipe_msg_t msg = {0};

    msg.func = func;
    msg.param = param;
    // printf("posix_async_call_func: pipe_fd=%d func=0x%p param=0x%p\n", s_pipe_fd[1], msg.func, msg.param);
    if(write(s_pipe_fd[1], &msg, sizeof(msg)) != sizeof(msg)) {
        printf("posix_async_call_func: fialed!!! func=0x%p param=0x%p\n", msg.func, msg.param);
    }
}

void posix_add_timer(unsigned int timeout_ms, timeout_cb_t cb, void *param)
{
    unsigned char i = 0;

    for(; i < TIMER_MAX_NUM; i++) {
        if(!loop_timers[i].is_valid) {
            
            if(gettimeofday(&loop_timers[i].expired_time, NULL) == -1) {
                printf("gettimeofday error!!!\n");
            }
            else {
				loop_timers[i].expired_time.tv_usec += timeout_ms * 1000;
                loop_timers[i].cb = cb;
                loop_timers[i].param = param;
                loop_timers[i].is_valid = 1;
                // printf("posix_add_timer %d 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec);
                break;
            }
        }
    }
}

static void posix_debug_log(unsigned char *data, unsigned short data_len)
{
    // stdout
    write(1, data, data_len);
    return;
}

static void posix_hci_log(unsigned char *data, unsigned short data_len)
{
    return;
}

static port_ui_t posix_port_ui =  {
    .transport_send = &posix_transport_send,
    .transport_receive = &posix_transport_receive,
    .async_call_func = &posix_async_call_func,
    .add_timer = &posix_add_timer,
    .debug_log = &posix_debug_log,
    .hci_log = &posix_hci_log
};

int posix_loop_init(void)
{
	int ret = 0;

	// create pipe
    ret = pipe(s_pipe_fd);
    if (ret != 0){
        printf("pipe() failed!!!");
        return ret;
    }
	// TODO: open uart

	// start loop
	is_loop = 1;
    // register port_ui
    if(port_ui_register(&posix_port_ui)) {
        printf("port_ui_register failed!!!\n");
    }
    return 0;
}

void posix_loop_execute(void)
{
    struct timeval tv = {0};
    long fastest_expired_time = 0; // 0: indicates no timer
    long deleta_time = 0;
    int ret = 0;
    unsigned char i = 0;
    pipe_msg_t msg = {0};
    
    while (is_loop) {
        // get next timeout
        gettimeofday(&tv, NULL);
        // Set the waiting time to the earliest expiration time
        for(i = 0; i < TIMER_MAX_NUM; i++) {
            if(loop_timers[i].is_valid) {
                deleta_time = ((loop_timers[i].expired_time.tv_sec - tv.tv_sec) * 1000000) + (loop_timers[i].expired_time.tv_usec - tv.tv_usec); // us
                if(deleta_time <= 0) {
                    // set select timeout to 0
                    tv.tv_sec = 0;
                    tv.tv_usec = 0;
                    break;
                }
                else if(!fastest_expired_time || deleta_time < fastest_expired_time) {
                    fastest_expired_time = deleta_time;
                }
            }
        }

        // wait for ready FDs
        // collect FDs
        FD_ZERO(&s_descriptors_read);
        FD_ZERO(&s_descriptors_write);
        // add fd for select()
        FD_SET(s_pipe_fd[0], &s_descriptors_read);
        // FD_SET(s_uart_fd, &s_descriptors_read);
        // FD_SET(s_uart_fd, &s_descriptors_write);
        s_highest_fd = s_pipe_fd[0];
        if(fastest_expired_time) {
            tv.tv_sec = fastest_expired_time / 1000000;
            tv.tv_usec = fastest_expired_time % 1000000;
            // printf("select: 0x%lx 0x%lx\n", tv.tv_sec, tv.tv_usec);
            ret = select(s_highest_fd+1 , &s_descriptors_read, &s_descriptors_write, NULL, &tv);
        }
        else {
    	// printf("select:NULL");
            ret = select(s_highest_fd+1 , &s_descriptors_read, &s_descriptors_write, NULL, NULL);
        }
        if (ret < 0){
            printf("posix_loop_execute: select errno %u\n", errno);
        }
        else if(ret == 0) {
            // printf("posix_loop_execute: timeout\n");
            fastest_expired_time = 0;
        }
        else {
			// pipe fd
            if (FD_ISSET(s_pipe_fd[0], &s_descriptors_read)) {
            	// TODO: call handler
                // printf("read:\n");
                if(read(s_pipe_fd[0], &msg, sizeof(msg)) != sizeof(msg)) {
                    printf("posix_loop_execute: read error\n");
                }
                else {
                    msg.func(msg.param);
                }
			}
        }

        // process timers
        gettimeofday(&tv, NULL);
        // printf("cur_time 0x%lx 0x%lx\n", tv.tv_sec, tv.tv_usec);

        for(i = 0; i < TIMER_MAX_NUM; i++) {
            // if(i < 5) {
            //     printf("timeout %d 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec);
            // }
            if(loop_timers[i].is_valid){
                deleta_time = ((loop_timers[i].expired_time.tv_sec - tv.tv_sec) * 1000000) + (loop_timers[i].expired_time.tv_usec - tv.tv_usec); // us
                if(deleta_time <= 0) {
                    loop_timers[i].is_valid = 0;
                    // printf("timeout %d 0x%lx 0x%lx 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec, tv.tv_sec, tv.tv_usec);
                    loop_timers[i].cb(loop_timers[i].param);
                }
            }
        }
    }
}
