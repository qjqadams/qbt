#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

#include "port.h"

#define HANDLER_MAX_NUM (16)
#define TIMER_MAX_NUM (16)

typedef struct {
	void *param;
	void (* process)(void *param);
} pipe_msg_t;

typedef struct timer_s {
	unsigned int timeout;
	void *param;
	void (* process)(void *param);
} timer_t;
// static timer_t *loop_timer[TIMER_MAX_NUM] = {0};

static handler_t posix_handler[HANDLER_MAX_NUM] = {0};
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

static unsigned char posix_async_call_func(void *param)
{

    data[0] = handler_id;
    data[1] = (unsigned int)param;
    if(write(s_pipe_fd[1], &data, sizeof(data)) != sizeof(data)) {
        printf("posix_triggle_handler: fialed!!! handler_id=0x%08x param=0x%08x\n", data[0], data[1]);
        return -1;
    }
    return 0;
}

static void posix_debug_log(unsigned char *data, unsigned short data_len)
{
    return;
}

static void posix_hci_log(unsigned char *data, unsigned short data_len)
{
    return;
}

static port_ui_t posix_port_ui =  {
    .transport_send = &posix_transport_send,
    .transport_receive = &posix_transport_receive,
    .handler_register = &posix_handler_register,
    .handler_unregister = &posix_handler_unregister,
    .triggle_handler = &posix_triggle_handler,
    .debug_log = &posix_debug_log,
    .hci_log = posix_hci_log
};

int posix_loop_init(void)
{
	int ret = 0;

	// TODO: create pipe
    ret = pipe(s_pipe_fd);
    if (ret != 0){
        printf("pipe() failed!!!");
        return ret;
    }
	// TODO: open uart
	// collect FDs
	FD_ZERO(&s_descriptors_read);
	FD_ZERO(&s_descriptors_write);
	// add fd for select()
	FD_SET(s_pipe_fd[0], &s_descriptors_read);
	// FD_SET(s_uart_fd, &s_descriptors_read);
	// FD_SET(s_uart_fd, &s_descriptors_write);
	s_highest_fd = s_pipe_fd[0];
	// start loop
	is_loop = 1;
    // register port_ui
    port_ui_register(&posix_port_ui);
    return 0;
}

void posix_loop_execute(void)
{
    struct timeval tv;
    void *data[2];
    int ret;
    
    while (is_loop) {
        // TODO: get next timeout
		tv.tv_sec = 0;
		tv.tv_usec = 1000000;
        // wait for ready FDs
        ret = select( s_highest_fd+1 , &s_descriptors_read, &s_descriptors_write, NULL, &tv);
        if (ret < 0){
            printf("posix_loop_execute: select error %d\n", ret);
        }
        else if(ret == 0) {
            printf("posix_loop_execute: timeout\n");
        }
        else {
			// pipe fd
            if (FD_ISSET(s_pipe_fd[0], &s_descriptors_read)) {
            	// TODO: call handler
                if(read(s_pipe_fd[0], data, sizeof(data)) != sizeof(data)) {
                    printf("posix_loop_execute: read error\n");
                }
			}
        }
        // TODO: process timers
    }
}
