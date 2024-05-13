// Feature Test Macro Requirements for glibc (see feature_test_macros(7)):
// cfsetspeed(), cfmakeraw():
// Since glibc 2.19:
// _DEFAULT_SOURCE
// Glibc 2.19 and earlier:
// _BSD_SOURCE
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <sys/errno.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "port.h"

#define TIMER_MAX_NUM  (16)
#define DATA_SEND_MAX_SIZE  (512)
#define PLATFORM_IS_TERMUX  (1)

typedef struct {
	void *param;
	async_func_t func;
} pipe_msg_t;

typedef struct loop_timer_s {
    struct timeval expired_time;
	void *param;
	timeout_cb_t cb;
    uint8_t is_valid;
} loop_timer_t;
loop_timer_t loop_timers[TIMER_MAX_NUM];

static int32_t s_highest_fd = -1;
static fd_set s_descriptors_read = {0};
static fd_set s_descriptors_write = {0};
static int32_t s_pipe_fd[2] = {0};
static int32_t s_uart_fd = 0;
static int32_t s_btsnoop_fd = 0;
static struct timeval start_tv = {0};

typedef struct send_para_record_s {
    uint8_t need_to_send;
    uint8_t *data;
    uint16_t data_len;
    cb_fun_t sent_cb;
} send_para_record_t;
static send_para_record_t send_para_record = {0};

typedef struct receive_para_record_s {
    uint8_t need_to_receive;
    uint16_t received_real_len;
    uint8_t *data;
    uint16_t data_len;
    cb_fun_t received_cb;
} receive_para_record_t;
static receive_para_record_t receive_para_record = {0};

static uint8_t is_loop = 0;
// on macOS 12.1, CTS/RTS control flags are always read back as zero.
// To work around this, we cache our terios settings
struct termios hci_uart_termios;

static void posix_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb)
{
    // printf("posix_transport_send %x %x %x %x data_len=%d\n", data[0], data[1], data[2], data[3], data_len);
    send_para_record.need_to_send = 1;
    send_para_record.data = data;
    send_para_record.data_len = data_len;
    send_para_record.sent_cb = sent_cb;
    return;
}

static void posix_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb)
{
    receive_para_record.need_to_receive = 1;
    receive_para_record.received_real_len = 0;
    receive_para_record.data = data;
    receive_para_record.data_len = data_len;
    receive_para_record.received_cb = received_cb;
    // printf("posix_transport_receive: data_len=%d\n", data_len);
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

void posix_add_timer(uint32_t timeout_ms, timeout_cb_t cb, void *param)
{
    uint8_t i = 0;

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

static void posix_debug_out(uint8_t *data, uint16_t data_len)
{
    // stdout
    write(1, data, data_len);
    return;
}

static void posix_btsnoop_out(uint8_t *data, uint16_t data_len)
{
    write(s_btsnoop_fd, data, data_len);
    return;
}

uint64_t posix_time_get(void)
{
    struct timeval tv = {0};

    gettimeofday(&tv, NULL);
    return (((tv.tv_sec - start_tv.tv_sec) * 1000000) + (tv.tv_usec - start_tv.tv_usec)) / 1000; // ms
}

static port_ui_t posix_port_ui =  {
    .transport_send = &posix_transport_send,
    .transport_receive = &posix_transport_receive,
    .async_call_func = &posix_async_call_func,
    .add_timer = &posix_add_timer,
    .debug_out = &posix_debug_out,
    .btsnoop_out = &posix_btsnoop_out,
    .time_get = &posix_time_get,
};

#if !PLATFORM_IS_TERMUX

static uint8_t hci_uart_open(void){

    const char * device_name = "/dev/ttyACM0";
    // const uint32_t baudrate  = uart_config->baudrate;
    // const int32_t flowcontrol    = uart_config->flowcontrol;
    // const int32_t parity         = uart_config->parity;

    int32_t flags = O_RDWR | O_NOCTTY | O_NONBLOCK;
    int32_t fd = open(device_name, flags);
    printf("hci_uart_open: fd=%x\n", fd);
    if (fd == -1)  {
        printf("Unable to open port %s\n", device_name);
        return -1;
    }

    if (tcgetattr(fd, &hci_uart_termios) < 0) {
        printf("Couldn't get term attributes\n");
        return -1;
    }
    cfmakeraw(&hci_uart_termios);   // make raw

    // turn on READ & ignore ctrl lines
    hci_uart_termios.c_cflag |= CREAD | CLOCAL;
    hci_uart_termios.c_cflag &= ~CSIZE;

    // data bit: 8
    hci_uart_termios.c_cflag |= CS8;
    // no parity
    hci_uart_termios.c_cflag &= ~PARENB;
    // stop bit: 1
    hci_uart_termios.c_cflag &=  ~CSTOPB;
    // set baudrate 2000000
    cfsetospeed(&hci_uart_termios, B115200);
    cfsetispeed(&hci_uart_termios, B115200);
    // see: http://unixwiz.net/techtips/termios-vmin-vtime.html
    hci_uart_termios.c_cc[VMIN]  = 1;
    hci_uart_termios.c_cc[VTIME] = 0;

    hci_uart_termios.c_iflag &= ~(IXON | IXOFF | IXANY); // turn off s/w flow ctrl
    
    // no flowcontrol
    hci_uart_termios.c_cflag &= ~CRTSCTS;


    if(tcsetattr(fd, TCSANOW, &hci_uart_termios) < 0) {
        printf("Couldn't set term attributes\n");
        return -1;
    }

    // pts dongle needs to enable DTR
    // ioctl(fd, TIOCMGET, &flags);
    // flags |= TIOCM_DTR; // high dtr
    // flags &= ~TIOCM_RTS; // low rts
    // ioctl(fd, TIOCMSET, &flags);

    // store fd in data source
    s_uart_fd = fd;

    // wait a bit - at least cheap FTDI232 clones might send the first byte out incorrectly
    usleep(100000);

    return 0;
} 

#else

#define SERVER_PORT 8080

static uint8_t hci_uart_open(void){

    int fd_socket = 0;
    int ret;
    struct sockaddr_in sock_server_addr;

    fd_socket = socket(AF_INET, SOCK_STREAM, 0);
    if(fd_socket == -1)
    {
        printf("built socket err.\n");
        return fd_socket;
    }

	printf("2222\n");
    sock_server_addr.sin_family = AF_INET;
    sock_server_addr.sin_port = htons(SERVER_PORT);
    if (inet_aton("10.158.25.69", &sock_server_addr.sin_addr) == 0)
    {
        printf("invalid server_ip\n");
		return -1;
    }
	printf("3333\n");
    memset(sock_server_addr.sin_zero, 0, 8);
    ret = connect(fd_socket, (struct sockaddr *)&sock_server_addr, sizeof(struct sockaddr));
    if (ret == -1)
    {
        printf("connect error!\n");
		return -1;
    }
    // store fd in data source
    s_uart_fd = fd_socket;

    // wait a bit - at least cheap FTDI232 clones might send the first byte out incorrectly
    usleep(100000);
	printf("4444\n");
    // char send_buffer[4] = {'\0'};
    // int send_len;
    // while (1)
    // {
    //     if (fgets(send_buffer, sizeof(send_buffer) - 1, stdin))
    //     {
	// 		send_buffer[0] = 0x1;
	// 		send_buffer[1] = 0x03;
	// 		send_buffer[2] = 0x0c;
	// 		send_buffer[3] = 0x0;
			
    //         send_len = write(fd_socket, send_buffer, 4);
    //         if (send_len <= 0)
    //         {
    //             close(fd_socket);
    //             return -1;
    //         }
    //         else
    //         {
    //             printf("Sent %d bytes.\n", send_len);
    //         }
    //     }
    // }

    return 0;
} 

#endif

int32_t posix_loop_init(void)
{
	int32_t ret = 0;

    // record start time
    gettimeofday(&start_tv, NULL);
    
	// create pipe
    ret = pipe(s_pipe_fd);
    if (ret != 0){
        printf("pipe() failed!!!\n");
        return ret;
    }
	// open uart
    hci_uart_open();
    // open btsnoop file
    s_btsnoop_fd = open("./btsnoop.cfa", O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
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
    int32_t ret = 0;
    uint8_t i = 0;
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
        s_highest_fd = s_pipe_fd[0];
        if(send_para_record.need_to_send) {
            FD_SET(s_uart_fd, &s_descriptors_write);
            s_highest_fd = s_highest_fd < s_uart_fd ? s_uart_fd : s_highest_fd;
        }
        if(receive_para_record.need_to_receive) {
            FD_SET(s_uart_fd, &s_descriptors_read);
            s_highest_fd = s_highest_fd < s_uart_fd ? s_uart_fd : s_highest_fd;
        }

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
            if(FD_ISSET(s_uart_fd, &s_descriptors_read)) {
                receive_para_record.received_real_len += read(s_uart_fd, receive_para_record.data + receive_para_record.received_real_len, receive_para_record.data_len - receive_para_record.received_real_len);
                // printf("read s_uart_fd %d %d\n", receive_para_record.received_real_len, receive_para_record.data_len);
                if(receive_para_record.received_real_len < receive_para_record.data_len) {
                    printf("posix_loop_execute: read s_uart_fd len=%d\n", receive_para_record.received_real_len);
                }
                else {
                    receive_para_record.received_real_len = 0;
                    receive_para_record.need_to_receive = 0; //It has to be put before received_cb(), because received_cb() might also receive data.
                    if(receive_para_record.received_cb) {
                        receive_para_record.received_cb();
                    }
                }
            }
            if (FD_ISSET(s_uart_fd, &s_descriptors_write)) {
                // printf("write s_uart_fd\n");
                send_para_record.need_to_send = 0; //It has to be put before sent_cb(), because sent_cb() might also receive data.
                if(write(s_uart_fd, send_para_record.data, send_para_record.data_len) != send_para_record.data_len) {
                    printf("posix_loop_execute: write s_uart_fd error\n");
                }
                else {
                    if(send_para_record.sent_cb) {
                        send_para_record.sent_cb();
                    }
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
