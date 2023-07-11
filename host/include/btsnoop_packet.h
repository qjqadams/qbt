#ifndef _BTSNOOP_PACKET_H
#define _BTSNOOP_PACKET_H


#if 0

// header
Identification_Pattern  //8byte
Verdion_Number  //4byte
Datalink_Type  //4byte



// hci cmd是协议栈发送数据给蓝牙芯片，所以bit 0=0,bit1=1也就是0x02
// hci event是协议栈从蓝牙芯片接收数据，所以bit 0=1,bit1=1也就是0x03
// hci acl out是协议栈发送数据给蓝牙芯片，所以bit 0=0,bit1=0也就是0x00
// hci acl in是协议栈从蓝牙芯片接收数据，所以bit 0=1,bit1=0也就是0x01
// hci sco out是协议栈发送数据给蓝牙芯片，所以bit 0=0,bit1=0也就是0x00
// hci sco in是协议栈从蓝牙芯片接收数据，所以bit 0=1,bit1=0也就是0x01
// packet recored
Original_Length  // 4byte
Included_Length  // =Original_Length
Packet_Flags
Cumulative_Drops  // 计算丢包功能，此部分我们设置为0
Timestamp_Microseconds  // 毫秒，此部分是是从公元0年1月1号午夜开始算起，
packet_data  // 就是transport数据了，此部分我们是H4，所以就是H4数据
#endif

#define UN_ENCAPSULATED_HCI_INV  (0xE9030000)  // H1 1001
#define HCI_UART_INV  (0xEA030000)  // H4 1002
#define HCI_BSCP_INV  (0xEB030000)  // 1003
#define HCI_SERIAL_INV  (0xEC030000)  // H5 1004
// Unassigned  // 1005-4294967295

typedef struct btsnoop_header_s {
    uint8_t Identification_Pattern[8];
    uint32_t Verdion_Number_Inv;
    uint32_t Datalink_Type_Inv;
} __attribute__((packed)) brsnoop_header_t;

#define PACKET_DIRECTION_FLAG_SENT  (0)
#define PACKET_DIRECTION_FLAG_RECEIVED  (1)
#define PACKET_COMMAND_FLAG_DATA  (0 << 1)
#define PACKET_COMMAND_FLAG_CMD_EVENT  (1 << 1)

typedef struct btsnoop_recored_s {
    uint32_t Original_Length_Inv;
    uint32_t Included_Length_Inv;
    uint32_t Packet_Flags_Inv;
    uint32_t Cumulative_Drops_Inv;
    uint64_t Timestamp_Microseconds_Inv;
    uint8_t Data[1];
} btsnoop_recored_t;

#endif  // _BTSNOOP_PACKET_H