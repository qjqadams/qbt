#ifndef _BTSNOOP_H
#define _BTSNOOP_H

// Datalink_Type
#define UN_ENCAPSULATED_HCI  (1001)  // H1 1001
#define HCI_UART  (1002)  // H4 1002
#define HCI_BSCP  (1003)  // 1003
#define HCI_SERIAL  (1004)  // H5 1004
// Unassigned  // 1005-4294967295

// Packet_Flag
#define PACKET_DIRECTION_FLAG_SENT  (0)
#define PACKET_DIRECTION_FLAG_RECEIVED  (1)
#define PACKET_COMMAND_FLAG_DATA  (0 << 1)
#define PACKET_COMMAND_FLAG_CMD_EVENT  (1 << 1)

void btsnoop_init(uint32_t Datalink_Type);
void btsnoop_recored_out(uint32_t Packet_Flag, uint8_t *Data, uint32_t Data_Len);

#endif // _BTSNOOP_H