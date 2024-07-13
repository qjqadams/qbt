#define DBG_LEVEL  (DBG_LEVEL_WARNING)
#include "debug_log.h"
#include "port_ui.h"
#include "btsnoop_format.h"
#include "byte_order_ui.h"

#define BTSNOOP_OUTPUT_MODE  (1)  //0: async output  1: sync output
#define BTSNOOP_BUFFER_SIZE  (256)
#define BTSNOOP_JANUARY_1_1970  ((uint64_t)0X00DCDDB30F2F8000)

// static uint8_t btsnoop_buffer[2][BTSNOOP_BUFFER_SIZE] = {0};
// static uint8_t buf_index = 0;

static brsnoop_file_header_t file_header = {
    .Identification_Pattern = {'b', 't', 's', 'n', 'o', 'o', 'p', '\0'},
    .Verdion_Number_Be = UIN32_BYTE_ORDER_CONVERT(0x00000001),
    // .Datalink_Type_Be = UIN32_BYTE_ORDER_CONVERT(HCI_UART),  // 1002-HCI_UART
};

static btsnoop_recored_header_t recored_header = {0};

void btsnoop_init(uint32_t Datalink_Type)
{
    DBG_IPRINTF("btsnoop_init: start\n");
    file_header.Datalink_Type_Be = UIN32_BYTE_ORDER_CONVERT(Datalink_Type);
    port_btsnoop_out((uint8_t *)&file_header, sizeof(brsnoop_file_header_t));
}

void btsnoop_recored_out(uint32_t Packet_Flag, uint8_t *Data, uint32_t Data_Len)
{
    uint64_t Timestamp_ms = 0;

    DBG_IPRINTF("btsnoop_recored_out: Packet_Flag=%x Data=%x Data_Len=%x\n", Packet_Flag, Data, Data_Len);
    recored_header.Original_Length_Be = UIN32_BYTE_ORDER_CONVERT(Data_Len);
    recored_header.Included_Length_Be = UIN32_BYTE_ORDER_CONVERT(Data_Len);
    recored_header.Packet_Flags_Be = UIN32_BYTE_ORDER_CONVERT(Packet_Flag);
    recored_header.Cumulative_Drops_Be = 0;
    Timestamp_ms = port_time_get()*1000 + BTSNOOP_JANUARY_1_1970;
    recored_header.Timestamp_Microseconds_Be = UIN64_BYTE_ORDER_CONVERT(Timestamp_ms);
    port_btsnoop_out((uint8_t *)&recored_header, sizeof(recored_header));
    port_btsnoop_out((uint8_t *)Data, Data_Len);
}