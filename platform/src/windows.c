#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <windows.h>
#include<sys/time.h>
#include <assert.h>
#include <libusb-1.0/libusb.h>

#include "port.h"

#define MAX_NUM_TIMER  (16)
#define MAX_NUM_HANDLE  (2)
#define ASYNC_FUNC_PARAM_MAX_NUM  (2)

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

typedef struct {
	async_func_t func;
    uint8_t param_num;
	void *params[ASYNC_FUNC_PARAM_MAX_NUM];
} async_cb_msg_t;

typedef void (* object_event_handler_t)(void *param);

typedef struct loop_timer_s {
    struct timeval expired_time;
	void *param;
	timeout_cb_t cb;
    uint8_t is_valid;
} loop_timer_t;
loop_timer_t loop_timers[MAX_NUM_TIMER];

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

static HANDLE async_cb_event = NULL;
static HANDLE hci_readable_event = NULL;
static HANDLE btsnoop_handle = NULL;
static HANDLE stdout_handle = NULL;
static uint8_t is_loop = 0;
static struct timeval start_tv = {0};
static struct libusb_transfer *usb_write_transfer = NULL;
static struct libusb_transfer *usb_read_transfer = NULL;
static struct libusb_device_handle *devh = NULL;
static uint8_t usb_read_buf[256] = {0};
// usb fifo
uint8_t hci_receive_buffer[256];
uint16_t hci_receive_buffer_read_index = 0;
uint16_t hci_receive_buffer_write_index = 0;
// async cb fifo
uint8_t async_cb_buffer[256];
uint16_t async_cb_buffer_read_index = 0;
uint16_t async_cb_buffer_write_index = 0;

static void win_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb, void *cb_param)
{
    // printf("win_transport_send %x %x %x %x data_len=%d\n", data[0], data[1], data[2], data[3], data_len);
    send_para_record.need_to_send = 1;
    send_para_record.data = data;
    send_para_record.data_len = data_len;
    send_para_record.sent_cb = sent_cb;
    send_para_record.cb_param = cb_param;
    return;
}

static void win_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb, void *cb_param)
{
    receive_para_record.need_to_receive = 1;
    receive_para_record.received_real_len = 0;
    receive_para_record.data = data;
    receive_para_record.data_len = data_len;
    receive_para_record.received_cb = received_cb;
    receive_para_record.cb_param = cb_param;
    // printf("win_transport_receive: data_len=%d\n", data_len);
    return;
}

static void win_async_call_func(async_func_t func, uint8_t param_num, void **params)
{
    async_cb_msg_t msg = {0};

    if(func && (param_num <= ASYNC_FUNC_PARAM_MAX_NUM)) {
        msg.func = func;
        msg.param_num = param_num;
        if(param_num) {
            memcpy(msg.params, params, param_num * sizeof(params[0]));
        }
        // printf("win_async_call_func: sizeof(async_cb_buffer)=%d async_cb_buffer_write_index=%d async_cb_buffer_read_index=%d\n", sizeof(async_cb_buffer), async_cb_buffer_write_index, async_cb_buffer_read_index);
        if(((async_cb_buffer_write_index >= async_cb_buffer_read_index) && (sizeof(msg) > (sizeof(async_cb_buffer) - async_cb_buffer_write_index + async_cb_buffer_read_index))) 
            || ((async_cb_buffer_write_index < async_cb_buffer_read_index) && (sizeof(msg) > (async_cb_buffer_read_index - async_cb_buffer_write_index)))) {
            printf("async_cb_read_thread: fifo overflow!!! sizeof(async_cb_buffer)=%d async_cb_buffer_write_index=%d async_cb_buffer_read_index=%d\n"
                , (uint32_t)sizeof(async_cb_buffer), async_cb_buffer_write_index, async_cb_buffer_read_index);
        }

        if((sizeof(async_cb_buffer) - async_cb_buffer_write_index) >= sizeof(msg)) {
            memcpy(&async_cb_buffer[async_cb_buffer_write_index], &msg, sizeof(msg));
            async_cb_buffer_write_index += sizeof(msg);
        }
        else {
            memcpy(&async_cb_buffer[async_cb_buffer_write_index], &msg, (sizeof(async_cb_buffer) - async_cb_buffer_write_index));
            memcpy(&async_cb_buffer[0], (uint8_t *)&msg + (sizeof(async_cb_buffer) - async_cb_buffer_write_index), sizeof(msg) - (sizeof(async_cb_buffer) - async_cb_buffer_write_index));
            async_cb_buffer_write_index = sizeof(msg) - (sizeof(async_cb_buffer) - async_cb_buffer_write_index);
        }
        SetEvent(async_cb_event);
    }
    else {
        printf("win_async_call_func error!!! func=0x%p param_num=%d params=0x%p\n", func, param_num, params);
    }
}

void win_add_timer(uint32_t timeout_ms, timeout_cb_t cb, void *param)
{
    uint8_t i = 0;

    for(; i < MAX_NUM_TIMER; i++) {
        if(!loop_timers[i].is_valid) {
            
            if(gettimeofday(&loop_timers[i].expired_time, NULL) == -1) {
                printf("gettimeofday error!!!\n");
            }
            else {
				loop_timers[i].expired_time.tv_usec += timeout_ms * 1000;
                loop_timers[i].cb = cb;
                loop_timers[i].param = param;
                loop_timers[i].is_valid = 1;
                // printf("win_add_timer %d 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec);
                break;
            }
        }
    }
}

static void win_debug_out(uint8_t *data, uint16_t data_len)
{
    DWORD dwBytesWritten;

    WriteFile(stdout_handle, data, data_len, &dwBytesWritten, NULL);
    return;
}

static void win_btsnoop_out(uint8_t *data, uint16_t data_len)
{
    DWORD dwBytesWritten;

    WriteFile(btsnoop_handle, data, data_len, &dwBytesWritten, NULL);
    return;
}

uint64_t win_time_get(void)
{
    struct timeval tv = {0};

    gettimeofday(&tv, NULL);
    return (((tv.tv_sec - start_tv.tv_sec) * 1000000) + (tv.tv_usec - start_tv.tv_usec)) / 1000; // ms
}

static port_ui_t win_port_ui =  {
    .transport_send = &win_transport_send,
    .transport_receive = &win_transport_receive,
    .async_call_func = &win_async_call_func,
    .add_timer = &win_add_timer,
    .debug_out = &win_debug_out,
    .btsnoop_out = &win_btsnoop_out,
    .time_get = &win_time_get,
};

unsigned libusb_handle_events_loop(void *lpParam)
{
    struct timeval tv = { 1, 0 };

	printf("poll thread running\n");
	while (true) {
        libusb_handle_events_timeout_completed(NULL, &tv, NULL); //处理任何待以处理的事件
	}
	printf("poll thread shutting down\n");

    return 0;
}

static void usb_write_cb(struct libusb_transfer *transfer)
{
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        // printf("usb_write_cb: LIBUSB_TRANSFER_COMPLETED\n");
        if(send_para_record.sent_cb) {
            win_async_call_func((async_func_t)send_para_record.sent_cb, 1, &send_para_record.cb_param);
        }
    }
    else {
        printf("transfer failed!!!\n");
    }
}

static void usb_read_cb(struct libusb_transfer *transfer)
{
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        // printf("usb_read_cb start: sizeof(hci_receive_buffer)=%d hci_receive_buffer_write_index=%d hci_receive_buffer_read_index=%d actual_length=%d\n"
        //     , (uint32_t)sizeof(hci_receive_buffer), hci_receive_buffer_write_index, hci_receive_buffer_read_index, transfer->actual_length);
        if(((hci_receive_buffer_write_index >= hci_receive_buffer_read_index) && (transfer->actual_length > (sizeof(hci_receive_buffer) - hci_receive_buffer_write_index + hci_receive_buffer_read_index))) 
            || ((hci_receive_buffer_write_index < hci_receive_buffer_read_index) && (transfer->actual_length > (hci_receive_buffer_read_index - hci_receive_buffer_write_index)))) {
            printf("usb_read_cb: fifo overflow!!! sizeof(hci_receive_buffer)=%d hci_receive_buffer_write_index=%d hci_receive_buffer_read_index=%d\n"
                , (uint32_t)sizeof(hci_receive_buffer), hci_receive_buffer_write_index, hci_receive_buffer_read_index);
        }

        if((sizeof(hci_receive_buffer) - hci_receive_buffer_write_index) >= transfer->actual_length) {
            memcpy(&hci_receive_buffer[hci_receive_buffer_write_index], usb_read_buf, transfer->actual_length);
            hci_receive_buffer_write_index += transfer->actual_length;
        }
        else {
            memcpy(&hci_receive_buffer[hci_receive_buffer_write_index], usb_read_buf, (sizeof(hci_receive_buffer) - hci_receive_buffer_write_index));
            memcpy(&hci_receive_buffer[0], (uint8_t *)usb_read_buf + (sizeof(hci_receive_buffer) - hci_receive_buffer_write_index), transfer->actual_length - (sizeof(hci_receive_buffer) - hci_receive_buffer_write_index));
            hci_receive_buffer_write_index = transfer->actual_length - (sizeof(hci_receive_buffer) - hci_receive_buffer_write_index);
        }
        // printf("usb_read_cb end: sizeof(hci_receive_buffer)=%d hci_receive_buffer_write_index=%d hci_receive_buffer_read_index=%d\n"
        //     , (uint32_t)sizeof(hci_receive_buffer), hci_receive_buffer_write_index, hci_receive_buffer_read_index);
        SetEvent(hci_readable_event);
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
    // int32_t usb_fd;
    HANDLE hThread;

    // 读参数，第一个参数应为USB设备的文件描述符
    // assert(sscanf(str, "%d", &usb_fd) == 1);
    // 初始化libusb
    assert(!libusb_init(NULL));
    printf("libusb_init\n");
    /* Enable debug output, to be sure to use the usb_context */
    // libusb_set_debug(NULL, LIBUSB_LOG_LEVEL_DEBUG);
    // 获取特定平台的底层设备句柄
    devh = libusb_open_device_with_vid_pid(NULL, VENDOR_ID, PRODUCT_ID);
    printf("libusb_open_device_with_vid_pid: devh=0x%x\n", (uint32_t)(uintptr_t)devh);

    device = libusb_get_device(devh);
    printf("libusb_open_device_with_vid_pid: device=0x%x\n", (uint32_t)(uintptr_t)device);
    // 获取给定设备的描述信息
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
        assert(libusb_claim_interface(devh, if_num) >= 0);
        assert(libusb_set_interface_alt_setting(devh, if_num, 0) >= 0);
    }
    assert(libusb_clear_halt(devh, EP_OUT_ADDR) >= 0);
    assert(libusb_clear_halt(devh, EP_IN_ADDR) >= 0);
    libusb_free_config_descriptor(usb_cfg_desc);
    libusb_reset_device(devh);

    /* Start configuring the device:
     * - set line state
     */
    assert(libusb_control_transfer(devh, 0x21, 0x22, ACM_CTRL_DTR | ACM_CTRL_RTS, 0, NULL, 0, 0) >= 0);

    /* - set line encoding: here 9600 8N1
     * 9600 = 0x2580 ~> 0x80, 0x25 in little endian
     * 115200 = 0x01C2 ~> 0xC2, 0x01 in little endian
     */
    unsigned char encoding[] = { 0x80, 0x25, 0x00, 0x00, 0x00, 0x00, 0x08 };
    assert(libusb_control_transfer(devh, 0x21, 0x20, 0, 0, encoding, sizeof(encoding), 0) >= 0);

    //创建线程，4秒后hObject[1]事件对象变成有信号
    hci_readable_event = CreateEvent(NULL, TRUE, FALSE, NULL);
    // 启动poll_thread处理USB事件
    hThread = (HANDLE) CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)libusb_handle_events_loop, NULL, 0,NULL);
    CloseHandle(hThread); //后续不会对该线程进行操作，直接关掉句柄
    // start read usb
    usb_write_transfer = libusb_alloc_transfer(0);
    usb_read_transfer = libusb_alloc_transfer(0);
    libusb_fill_bulk_transfer(usb_read_transfer, devh, EP_IN_ADDR, usb_read_buf, sizeof(usb_read_buf), usb_read_cb, NULL, 0);
    assert(libusb_submit_transfer(usb_read_transfer) >= 0);
    // printf("libusb_submit_transfer: %s\n", libusb_error_name(ret));

    return 0;
}

static void async_cb_event_handler(void *param)
{
    async_cb_msg_t msg = {0};

    // printf("async_cb_event_handler: sizeof(async_cb_buffer)=%d async_cb_buffer_write_index=%d async_cb_buffer_read_index=%d\n", sizeof(async_cb_buffer), async_cb_buffer_write_index, async_cb_buffer_read_index);
    // call async cb
    if((async_cb_buffer_write_index > async_cb_buffer_read_index) && (sizeof(msg) <= (async_cb_buffer_write_index - async_cb_buffer_read_index))) {
        memcpy(&msg, &async_cb_buffer[async_cb_buffer_read_index], sizeof(msg));
        async_cb_buffer_read_index += sizeof(msg);
        msg.func(msg.params);
    }
    else if((async_cb_buffer_write_index < async_cb_buffer_read_index) && (sizeof(msg) <= (sizeof(async_cb_buffer) - async_cb_buffer_read_index + async_cb_buffer_write_index))) {
        memcpy(&msg, &async_cb_buffer[async_cb_buffer_read_index], sizeof(async_cb_buffer) - async_cb_buffer_read_index);
        memcpy((uint8_t *)&msg + (sizeof(async_cb_buffer) - async_cb_buffer_read_index), &async_cb_buffer[0], sizeof(msg) - (sizeof(async_cb_buffer) - async_cb_buffer_read_index));
        async_cb_buffer_read_index = sizeof(msg) - (sizeof(async_cb_buffer) - async_cb_buffer_read_index);
        msg.func(msg.params);
    }
    else {
        ResetEvent(async_cb_event);
    }
}

static void hci_readable_event_handler(void *param)
{
    uint16_t valid_len = 0;

    // printf("hci_readable_event_handler start: sizeof(hci_receive_buffer)=%d hci_receive_buffer_write_index=%d hci_receive_buffer_read_index=%d date_len=%d received_real_len=%d\n"
    //     , (uint32_t)sizeof(hci_receive_buffer), hci_receive_buffer_write_index, hci_receive_buffer_read_index, receive_para_record.data_len, receive_para_record.received_real_len);
    if(hci_receive_buffer_write_index > hci_receive_buffer_read_index) {
        valid_len = hci_receive_buffer_write_index - hci_receive_buffer_read_index;
        if(valid_len >= (receive_para_record.data_len - receive_para_record.received_real_len)) {
            memcpy(receive_para_record.data + receive_para_record.received_real_len, &hci_receive_buffer[hci_receive_buffer_read_index], receive_para_record.data_len - receive_para_record.received_real_len);
            hci_receive_buffer_read_index += receive_para_record.data_len - receive_para_record.received_real_len;
            receive_para_record.received_real_len += receive_para_record.data_len - receive_para_record.received_real_len;
        }
        else {
            memcpy(receive_para_record.data + receive_para_record.received_real_len, &hci_receive_buffer[hci_receive_buffer_read_index], valid_len);
            hci_receive_buffer_read_index += valid_len;
            receive_para_record.received_real_len += valid_len;
        }
    }
    else if(hci_receive_buffer_write_index < hci_receive_buffer_read_index) {
        valid_len = sizeof(hci_receive_buffer) - hci_receive_buffer_read_index + hci_receive_buffer_write_index;
        if(valid_len >= (receive_para_record.data_len - receive_para_record.received_real_len)) {
            if((receive_para_record.data_len - receive_para_record.received_real_len) >= (sizeof(hci_receive_buffer) - hci_receive_buffer_read_index)) {
                memcpy(receive_para_record.data + receive_para_record.received_real_len, &hci_receive_buffer[hci_receive_buffer_read_index], sizeof(hci_receive_buffer) - hci_receive_buffer_read_index);
                memcpy(receive_para_record.data + receive_para_record.received_real_len + sizeof(hci_receive_buffer) - hci_receive_buffer_read_index, &hci_receive_buffer[0], (receive_para_record.data_len - receive_para_record.received_real_len) - (sizeof(hci_receive_buffer) - hci_receive_buffer_read_index));
                hci_receive_buffer_read_index = (receive_para_record.data_len - receive_para_record.received_real_len) - (sizeof(hci_receive_buffer) - hci_receive_buffer_read_index);
                receive_para_record.received_real_len += receive_para_record.data_len - receive_para_record.received_real_len;
            }
            else {
                memcpy(receive_para_record.data + receive_para_record.received_real_len, &hci_receive_buffer[hci_receive_buffer_read_index], receive_para_record.data_len - receive_para_record.received_real_len);
                hci_receive_buffer_read_index += receive_para_record.data_len - receive_para_record.received_real_len;
                receive_para_record.received_real_len += receive_para_record.data_len - receive_para_record.received_real_len;
            }
        }
        else {
            memcpy(receive_para_record.data + receive_para_record.received_real_len, &hci_receive_buffer[hci_receive_buffer_read_index], sizeof(hci_receive_buffer) - hci_receive_buffer_read_index);
            memcpy(receive_para_record.data + receive_para_record.received_real_len + sizeof(hci_receive_buffer) - hci_receive_buffer_read_index, &hci_receive_buffer[0], valid_len - (sizeof(hci_receive_buffer) - hci_receive_buffer_read_index));
            hci_receive_buffer_read_index = valid_len - (sizeof(hci_receive_buffer) - hci_receive_buffer_read_index);
            receive_para_record.received_real_len += valid_len;
        }
    }
    else {
        ResetEvent(hci_readable_event);
    }
    // printf("hci_readable_event_handler end: sizeof(hci_receive_buffer)=%d hci_receive_buffer_write_index=%d hci_receive_buffer_read_index=%d date_len=%d received_real_len=%d\n"
    //     , (uint32_t)sizeof(hci_receive_buffer), hci_receive_buffer_write_index, hci_receive_buffer_read_index, receive_para_record.data_len, receive_para_record.received_real_len);

    if(receive_para_record.received_real_len == receive_para_record.data_len) {
        receive_para_record.received_real_len = 0;
        receive_para_record.need_to_receive = 0; //It has to be put before received_cb(), because received_cb() might also receive data.
        if(receive_para_record.received_cb) {
            receive_para_record.received_cb(receive_para_record.cb_param);
        }
    }
}

int platform_loop_init(char *str)
{
    // record start time
    gettimeofday(&start_tv, NULL);
    
	// create async_cb_event
    async_cb_event = CreateEvent(NULL, TRUE, FALSE, NULL);

	// open uart
    hci_uart_open();
    // open btsnoop file
    btsnoop_handle = CreateFile("./btsnoop.cfa", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    // get stdout handle
    stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
	// start loop
	is_loop = 1;
    // register port_ui
    if(port_ui_register(&win_port_ui)) {
        printf("port_ui_register failed!!!\n");
    }
    return 0;
}

int platform_loop_execute(void)
{
    // BOOL ret = false;
    DWORD  handle_cnt = 0;
    long deleta_time = 0;
    struct timeval tv = {0};
    uint8_t no_timer = true;
    long fastest_expired_time = 0;  // ms
    HANDLE pHandles[MAX_NUM_HANDLE] = {NULL, NULL};
    object_event_handler_t handlers[MAX_NUM_HANDLE] = {NULL, NULL};
    uint16_t i = 0;

    //等待事件对象有信号、线程返回
	DWORD dwRet = 0;
	int nIndex = 0;  //nIndex相当于数组pHandles的下标
	while (is_loop)
	{
        // get next timeout
        gettimeofday(&tv, NULL);
        // Set the waiting time to the earliest expiration time
        no_timer = true;
        fastest_expired_time = 0;
        for(i = 0; i < MAX_NUM_TIMER; i++) {
            if(loop_timers[i].is_valid) {
                no_timer = false;
                deleta_time = ((loop_timers[i].expired_time.tv_sec - tv.tv_sec) * 1000000) + (loop_timers[i].expired_time.tv_usec - tv.tv_usec); // us
                deleta_time = deleta_time / 1000;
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
        // printf("fastest_expired_time=%ld deleta_time=%ld\n", fastest_expired_time, deleta_time);
        
        handle_cnt = 0;
        pHandles[handle_cnt] = async_cb_event;
        handlers[handle_cnt] = async_cb_event_handler;
        handle_cnt++;
        if(send_para_record.need_to_send) {
            send_para_record.need_to_send = 0;
            libusb_fill_bulk_transfer(usb_write_transfer, devh, EP_OUT_ADDR, send_para_record.data, send_para_record.data_len, usb_write_cb, NULL, 0);
            assert(libusb_submit_transfer(usb_write_transfer) >= 0);
            // printf("need_to_send\n");
        }
        if(receive_para_record.need_to_receive) {
            pHandles[handle_cnt] = hci_readable_event;
            handlers[handle_cnt] = hci_readable_event_handler;
            handle_cnt++;
            // printf("need_to_receive\n");
        }

        if(no_timer) {
            dwRet = WaitForMultipleObjects(handle_cnt, pHandles, FALSE, INFINITE);
        }
        else {
            dwRet = WaitForMultipleObjects(handle_cnt, pHandles, FALSE, fastest_expired_time);
        }
        // printf("WaitForMultipleObjects finished: ret=%lx\n", dwRet);
		switch (dwRet)
		{
		case WAIT_TIMEOUT:
            // printf("win_loop_execute: WAIT_TIMEOUT\n");
			break;
		case WAIT_FAILED:
            // printf("win_loop_execute: WAIT_FAILED\n");
			return 1;
		default:
		{
			nIndex = dwRet - WAIT_OBJECT_0;
            handlers[nIndex++](NULL); //调用某个事件处理函数，然后将下标值nIndex进行++
			//继续按照数组的方向向下检测
			while (nIndex < handle_cnt) //handle_cnt事件对象总数
			{
				//继续检测数组中除了第一个已经返回的线程，剩下线程的返回情况，参数1:handle_cnt-nIndex即为剩下的数量
				//参数2：为剩下线程中的首地址
				dwRet = WaitForMultipleObjects(handle_cnt - nIndex, &pHandles[nIndex], FALSE, 0);
				switch (dwRet)
				{
				case WAIT_TIMEOUT:
					nIndex = handle_cnt; //退出检测,因为没有被触发的对象了，相当于已经从头到尾进行过一遍检测以及处理
					break;
				case WAIT_FAILED:
					return 1;
				default:
				{
					//因为nIndex是相对于整个数组的下标，所以要进行这样的赋值，然后继续沿数组方向进行检测
					nIndex = nIndex + dwRet - WAIT_OBJECT_0;
                    handlers[nIndex++](NULL); //调用某个事件处理函数，然后将下标值nIndex进行++
				}
				break;
				}
			}
		}
		break;
		}

        // process timers
        gettimeofday(&tv, NULL);
        // printf("cur_time %ld %ld\n", tv.tv_sec, tv.tv_usec);

        for(i = 0; i < MAX_NUM_TIMER; i++) {
            if(loop_timers[i].is_valid){
                // printf("timeout %d  %ld %ld\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec);
                deleta_time = ((loop_timers[i].expired_time.tv_sec - tv.tv_sec) * 1000000) + (loop_timers[i].expired_time.tv_usec - tv.tv_usec); // us
                deleta_time = deleta_time / 1000;  // ms
                if(deleta_time <= 0) {
                    loop_timers[i].is_valid = false;
                    // printf("timeout %d 0x%lx 0x%lx 0x%lx 0x%lx\n", i, loop_timers[i].expired_time.tv_sec, loop_timers[i].expired_time.tv_usec, tv.tv_sec, tv.tv_usec);
                    loop_timers[i].cb(loop_timers[i].param);
                }
            }
        }
	}

    for (int i = 0; i < MAX_NUM_HANDLE; i++)
    {
        CloseHandle(pHandles[i]);
    }

    return 0;
}
