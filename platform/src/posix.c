#include <stdint.h>
#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

#include "port.h"

#define CALLBACK_MAX_NUM (16)
#define TIMER_MAX_NUM (16)

static void (* loop_handler[CALLBACK_MAX_NUM])(void *param) = {0};

typedef struct timer_s {
	uint32_t timeout;
	void (* process)(void *param);
} timer_t;
// static timer_t *loop_timer[TIMER_MAX_NUM] = {0};

static int32_t s_highest_fd = -1;
static fd_set s_descriptors_read = {0};
static fd_set s_descriptors_write = {0};
static int32_t s_pipe_fd[2] = {0};
// static int32_t s_uart_fd = 0;
static uint8_t is_loop = 0;

static void posix_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb)
{
    return;
}

static void posix_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb)
{
    return;
}

static uint32_t posix_handler_register(handler_t handler)
{
    uint8_t i = 0;

    for(; i < CALLBACK_MAX_NUM; i++) {
        if(!loop_handler[i]) {
            loop_handler[i] = handler;
            return (uint32_t)&loop_handler[i];
        }
    }
    return 0;
}

static uint8_t posix_handler_unregister(uint32_t handler_id)
{
    if(handler_id) {
        *(uint32_t *)handler_id = 0;
    }
    return 0;
}

static uint8_t posix_triggle_handler(uint32_t handler_id, void *param)
{
    uint32_t data[2];

    data[0] = handler_id;
    data[1] = (uint32_t)param;
    if(write(s_pipe_fd[1], &data, sizeof(data)) != sizeof(data)) {
        printf("posix_triggle_handler: fialed!!! handler_id=0x%08x param=0x%08x\n", data[0], data[1]);
        return -1;
    }
    return 0;
}

static void posix_debug_log(uint8_t *data, uint8_t data_len)
{
    return;
}

static void posix_hci_log(uint8_t *data, uint8_t data_len)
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

int32_t posix_loop_init(void)
{
	int32_t ret = 0;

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
    uint32_t data[2];
    int32_t ret;
    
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
