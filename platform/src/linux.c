// Feature Test Macro Requirements for glibc (see feature_test_macros(7)):
// cfsetspeed(), cfmakeraw():
// Since glibc 2.19:
// _DEFAULT_SOURCE
// Glibc 2.19 and earlier:
// _BSD_SOURCE
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdbool.h>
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
#define ASYNC_FUNC_PARAM_MAX_NUM  (2)

typedef struct {
	async_func_t func;
    uint8_t param_num;
	void *params[ASYNC_FUNC_PARAM_MAX_NUM];
} async_cb_msg_t;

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
static int32_t s_btsnoop_fd = 0;
static struct timeval start_tv = {0};

typedef struct send_para_record_s {
    uint8_t need_to_send;
    uint8_t *data;
    uint16_t data_len;
    cb_fun_t sent_cb;
    void *cb_param;
} send_para_record_t;
static send_para_record_t send_para_record = {0};

typedef struct receive_para_record_s {
    uint8_t need_to_receive;
    uint16_t received_real_len;
    uint8_t *data;
    uint16_t data_len;
    cb_fun_t received_cb;
    void *cb_param;
} receive_para_record_t;
static receive_para_record_t receive_para_record = {0};

static uint8_t is_loop = 0;
// on macOS 12.1, CTS/RTS control flags are always read back as zero.
// To work around this, we cache our terios settings
struct termios hci_uart_termios;

static void linux_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb, void *cb_param)
{
    // printf("linux_transport_send %x %x %x %x data_len=%d\n", data[0], data[1], data[2], data[3], data_len);
    send_para_record.need_to_send = 1;
    send_para_record.data = data;
    send_para_record.data_len = data_len;
    send_para_record.sent_cb = sent_cb;
    send_para_record.cb_param = cb_param;
    return;
}

static void linux_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb, void *cb_param)
{
    receive_para_record.need_to_receive = 1;
    receive_para_record.received_real_len = 0;
    receive_para_record.data = data;
    receive_para_record.data_len = data_len;
    receive_para_record.received_cb = received_cb;
    receive_para_record.cb_param = cb_param;
    // printf("linux_transport_receive: data_len=%d\n", data_len);
    return;
}

static void linux_async_call_func(async_func_t func, uint8_t param_num, void **params)
{
    async_cb_msg_t msg = {0};

    if(func && (param_num <= ASYNC_FUNC_PARAM_MAX_NUM)) {
        msg.func = func;
        msg.param_num = param_num;
        if(param_num) {
            memcpy(msg.params, params, param_num * sizeof(params[0]));
        }
        // printf("linux_async_call_func: pipe_fd=%d func=0x%p param_num=%d param=0x%p\n", s_pipe_fd[1], msg.func, msg.param_num, param);
        if(write(s_pipe_fd[1], &msg, sizeof(msg)) != sizeof(msg)) {
            printf("linux_async_call_func: fialed!!! func=0x%p param_num=%d\n", msg.func, msg.param_num);
        }
    }
    else {
        printf("win_async_call_func error!!! func=0x%p param_num=%d params=0x%p\n", func, param_num, params);
    }
}

static void linux_add_timer(uint32_t timeout_ms, timeout_cb_t cb, void *param)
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
                // printf("linux_add_timer %d 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec);
                break;
            }
        }
    }
}

static void linux_debug_out(uint8_t *data, uint16_t data_len)
{
    // stdout
    write(1, data, data_len);
    return;
}

static void linux_btsnoop_out(uint8_t *data, uint16_t data_len)
{
    write(s_btsnoop_fd, data, data_len);
    return;
}

uint64_t linux_time_get(void)
{
    struct timeval tv = {0};

    gettimeofday(&tv, NULL);
    return (((tv.tv_sec - start_tv.tv_sec) * 1000000) + (tv.tv_usec - start_tv.tv_usec)) / 1000; // ms
}

static port_ui_t linux_port_ui =  {
    .transport_send = &linux_transport_send,
    .transport_receive = &linux_transport_receive,
    .async_call_func = &linux_async_call_func,
    .add_timer = &linux_add_timer,
    .debug_out = &linux_debug_out,
    .btsnoop_out = &linux_btsnoop_out,
    .time_get = &linux_time_get,
};


#include <libusb-1.0/libusb.h>
#include <pthread.h>
#include <semaphore.h>
#include <assert.h>

/* You may want to change the VENDOR_ID and PRODUCT_ID
 * depending on your device.
 */
#define VENDOR_ID      0x1915   
#define PRODUCT_ID     0x521f   

#define ACM_CTRL_DTR   0x01
#define ACM_CTRL_RTS   0x02

/* The Endpoint address are hard coded. You should use lsusb -v to find
 * the values corresponding to your device.
 */
#define EP_IN_ADDR     0x81
#define EP_OUT_ADDR    0x01

static libusb_context *usb_context = NULL;
static struct libusb_device_handle *devh = NULL;
static pthread_t poll_thread;
static struct libusb_transfer *usb_write_transfer = NULL;
static struct libusb_transfer *usb_read_transfer = NULL;
static int32_t usb_read_pipe_fd[2] = {0};
static uint8_t usb_read_buf[256] = {0};
// static uint8_t usb_write_buf[4] = {0x01, 0x03, 0x0C, 0x00};
// static uint8_t read_completed = false;
// static uint8_t write_completed = false;

static void *poll_thread_main(void *arg)    //轮询是否main——thread结束
{
    struct timeval tv = { 1, 0 };
	printf("poll thread running\n");
 
	while (true) {
        libusb_handle_events_timeout_completed(usb_context, &tv, NULL);    //处理任何待以处理的事件
	}
 
	printf("poll thread shutting down\n");
	return NULL;
}

static void usb_write_cb(struct libusb_transfer *transfer)
{
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        // printf("usb_write_cb: LIBUSB_TRANSFER_COMPLETED\n");
        if(send_para_record.sent_cb) {
            linux_async_call_func((async_func_t)send_para_record.sent_cb, 1, &send_para_record.cb_param);
        }
    }
    else {
        printf("transfer failed!!!\n");
    }
}

static void usb_read_cb(struct libusb_transfer *transfer)
{
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        // printf("usb_read_cb: actual_length=0x%x\n", transfer->actual_length);
        if(write(usb_read_pipe_fd[1], usb_read_buf, transfer->actual_length) != transfer->actual_length) {
            printf("usb_read_cb: write usb_read_pipe_fd[1] fialed!!! length=0x%x\n", transfer->actual_length);
        }
        libusb_fill_bulk_transfer(usb_read_transfer, devh, EP_IN_ADDR, usb_read_buf, sizeof(usb_read_buf), usb_read_cb, NULL, 0);
        assert(libusb_submit_transfer(usb_read_transfer) >= 0);
    }
    else {
        printf("transfer failed!!!\n");
    }
}

static uint8_t hci_uart_open(void)
{
    libusb_device *device;
    struct libusb_device_descriptor desc;
	struct libusb_config_descriptor *usb_cfg_desc;

    // 初始化libusb (不要放进 assert, 否则 -DNDEBUG 时该调用会消失)
    if (libusb_init(NULL) != 0) {
        fprintf(stderr, "libusb_init failed\n");
        return 1;
    }
    printf("libusb_init\n");

    /* Enable debug output, to be sure to use the usb_context */
    // libusb_set_debug(usb_context, LIBUSB_LOG_LEVEL_DEBUG);
    // 获取特定平台的底层设备句柄

    devh = libusb_open_device_with_vid_pid(NULL, VENDOR_ID, PRODUCT_ID);

    // devh = libusb_open_device_with_vid_pid(NULL, VENDOR_ID, PRODUCT_ID);
    // printf("libusb_open_device_with_vid_pid: devh=0x%x\n", (uint32_t)(uintptr_t)devh);

    device = libusb_get_device(devh);
    printf("libusb_open_device_with_vid_pid: device=0x%x\n", (uint32_t)(uintptr_t)device);

    assert(!libusb_get_device_descriptor(device, &desc));
    // 查找端点
	printf("|--[Vid:0x%04x, Pid:0x%04x]-[Class:0x%02x, SubClass:0x%02x]-[bus:%d, device:%d, port:%d]-[cfg_desc_num:%d]\n",
        desc.idVendor, desc.idProduct, desc.bDeviceClass, desc.bDeviceSubClass,
	    libusb_get_bus_number(device), libusb_get_device_address(device), libusb_get_port_number(device), desc.bNumConfigurations);
	for(int i=0; i < desc.bNumConfigurations; i++) {
		assert(libusb_get_config_descriptor(device, i, &usb_cfg_desc) <= 0);
		printf("|  |--cfg_desc:%02d-[cfg_value:0x%01x]-[infc_desc_num:%02d]\n", i, usb_cfg_desc->bConfigurationValue, usb_cfg_desc->bNumInterfaces);
		for(int j=0; j<usb_cfg_desc->bNumInterfaces; j++) {
			for(int n = 0;n < usb_cfg_desc->interface[j].num_altsetting; n++) {
                printf("|  |  |--intfc_desc: %02d:%02d-[Class:0x%02x, SubClass:0x%02x]-[ep_desc_num:%02d]\n",
                    j, n, usb_cfg_desc->interface[j].altsetting[n].bInterfaceClass, usb_cfg_desc->interface[j].altsetting[n].bInterfaceSubClass,
                    usb_cfg_desc->interface[j].altsetting[n].bNumEndpoints);
                 for(int m = 0;m < usb_cfg_desc->interface[j].altsetting[n].bNumEndpoints; m++)
                 {
                    printf("|  |  |  |--ep_desc:%02d-[Add:0x%02x]-[Attr:0x%02x]-[MaxPkgLen:%02d]\n",
                        m, usb_cfg_desc->interface[j].altsetting[n].endpoint[m].bEndpointAddress,
                        usb_cfg_desc->interface[j].altsetting[n].endpoint[m].bmAttributes,
                        usb_cfg_desc->interface[j].altsetting[n].endpoint[m].wMaxPacketSize);
                 }
            }
		}
	}

    /* As we are dealing with a CDC-ACM device, it's highly probable that
     * Linux already attached the cdc-acm driver to this device.
     * We need to detach the drivers from all the USB interfaces. The CDC-ACM
     * Class defines two interfaces: the Control interface and the
     * Data interface.
     */
    for (int if_num = 0; if_num < 2; if_num++) {
        if (libusb_kernel_driver_active(devh, if_num)) {
            libusb_detach_kernel_driver(devh, if_num);
        }
        assert(libusb_claim_interface(devh, if_num) >= 0);
    }
    assert(libusb_clear_halt(devh, EP_OUT_ADDR) >= 0);
    assert(libusb_clear_halt(devh, EP_IN_ADDR) >= 0);
    /* 注意: 这里不能调用 libusb_release_interface()。
     * libusb_reset_device() 内部会先释放已 claim 的接口、复位设备，
     * 然后按 handle->claimed_interfaces 自动重新 claim 回来。
     * 若提前 release，reset 之后就没有任何接口处于 claimed 状态，
     * 后续 libusb_submit_transfer() 的 bulk 传输会全部失败。 */
    libusb_free_config_descriptor(usb_cfg_desc);
    int reset_ret = libusb_reset_device(devh);
    if (reset_ret < 0) {
        fprintf(stderr, "libusb_reset_device failed: %s\n", libusb_error_name(reset_ret));
        libusb_close(devh);
        devh = NULL;
        return 1;
    }

    /* Start configuring the device:
     * - set line state
     */
    assert(libusb_control_transfer(devh, 0x21, 0x22, ACM_CTRL_DTR | ACM_CTRL_RTS, 0, NULL, 0, 0) >= 0);

    /* - set line encoding: here 9600 8N1
     * 9600 = 0x2580 ~> 0x80, 0x25 in little endian
     * 115200 = 0x01C2 ~> 0xC2, 0x01 in little endian
     * 1000000 = 0x0F4240 ~> 0xC2, 0x01 in little endian
     */
    unsigned char encoding[] = { 0x40, 0x42, 0x0F, 0x00, 0x00, 0x00, 0x08 };
    assert(libusb_control_transfer(devh, 0x21, 0x20, 0, 0, encoding, sizeof(encoding), 0) >= 0);

    // 创建usb read pipe
    assert(!pipe(usb_read_pipe_fd));
    // 启动poll_thread处理USB事件
    assert(!pthread_create(&poll_thread, NULL, poll_thread_main, NULL));
    // start read usb
    usb_write_transfer = libusb_alloc_transfer(0);
    usb_read_transfer = libusb_alloc_transfer(0);
    libusb_fill_bulk_transfer(usb_read_transfer, devh, EP_IN_ADDR, usb_read_buf, sizeof(usb_read_buf), usb_read_cb, NULL, 0);
    assert(libusb_submit_transfer(usb_read_transfer) >= 0);

    return 0;
}

int32_t platform_loop_init(char *str)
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
    if(port_ui_register(&linux_port_ui)) {
        printf("port_ui_register failed!!!\n");
    }
    return 0;
}

void platform_loop_execute(void)
{
    struct timeval tv = {0};
    long fastest_expired_time = 0; // us
    uint8_t no_timer = true;
    long deleta_time = 0;
    int32_t ret = 0;
    uint8_t i = 0;
    async_cb_msg_t msg = {0};
    
    while (is_loop) {
        // get next timeout
        gettimeofday(&tv, NULL);
        // Set the waiting time to the earliest expiration time
        no_timer = true;
        fastest_expired_time = 0;
        for(i = 0; i < TIMER_MAX_NUM; i++) {
            if(loop_timers[i].is_valid) {
                no_timer = false;
                deleta_time = ((loop_timers[i].expired_time.tv_sec - tv.tv_sec) * 1000000) + (loop_timers[i].expired_time.tv_usec - tv.tv_usec); // us
                if(deleta_time <= 0) {
                    // set timeout to 0
                    fastest_expired_time = 0;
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
            send_para_record.need_to_send = 0;
            libusb_fill_bulk_transfer(usb_write_transfer, devh, EP_OUT_ADDR, send_para_record.data, send_para_record.data_len, usb_write_cb, NULL, 0);
            ret = libusb_submit_transfer(usb_write_transfer);
            if(ret < 0) {
                printf("libusb_submit_transfer error: %s\n", libusb_error_name(ret));
                assert(ret >= 0);
            }
        }
        if(receive_para_record.need_to_receive) {
            FD_SET(usb_read_pipe_fd[0], &s_descriptors_read);
            s_highest_fd = s_highest_fd < usb_read_pipe_fd[0] ? usb_read_pipe_fd[0] : s_highest_fd;
        }
        if(no_timer) {
            ret = select(s_highest_fd+1 , &s_descriptors_read, &s_descriptors_write, NULL, NULL);
        }
        else {
            tv.tv_sec = fastest_expired_time / 1000000;
            tv.tv_usec = fastest_expired_time % 1000000;
            // printf("select: 0x%lx 0x%lx\n", tv.tv_sec, tv.tv_usec);
            ret = select(s_highest_fd+1 , &s_descriptors_read, &s_descriptors_write, NULL, &tv);
        }
        if (ret < 0){
            printf("linux_loop_execute: select errno %u\n", errno);
        }
        else if(ret == 0) {
            // printf("linux_loop_execute: timeout\n");
            fastest_expired_time = 0;
        }
        else {
			// pipe fd
            if (FD_ISSET(s_pipe_fd[0], &s_descriptors_read)) {
            	// TODO: call handler
                // printf("read:\n");
                if(read(s_pipe_fd[0], &msg, sizeof(msg)) != sizeof(msg)) {
                    printf("linux_loop_execute: read error\n");
                }
                else {
                    msg.func(msg.params);
                }
			}
            if(FD_ISSET(usb_read_pipe_fd[0], &s_descriptors_read)) {
                receive_para_record.received_real_len += read(usb_read_pipe_fd[0], receive_para_record.data + receive_para_record.received_real_len, receive_para_record.data_len - receive_para_record.received_real_len);
                // printf("read usb_read_pipe_fd[0] %d %d\n", receive_para_record.received_real_len, receive_para_record.data_len);
                if(receive_para_record.received_real_len < receive_para_record.data_len) {
                    printf("linux_loop_execute: read usb_read_pipe_fd[0] len=%d\n", receive_para_record.received_real_len);
                }
                else {
                    receive_para_record.received_real_len = 0;
                    receive_para_record.need_to_receive = 0; //It has to be put before received_cb(), because received_cb() might also receive data.
                    if(receive_para_record.received_cb) {
                        receive_para_record.received_cb(receive_para_record.cb_param);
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
