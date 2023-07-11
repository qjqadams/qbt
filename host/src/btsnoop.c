#include "port_ui.h"
#include "btsnoop_packet.h"

#define BTSNOOP_OUTPUT_MODE (1)  //0: async output  1: sync output
#define BTSNOOP_BUFFER_SIZE (256)

static uint8_t btsnoop_buffer[2][DEBUG_BUFFER_SIZE] = 0;
static uint8_t buf_index = 0;

static btsnoop_header_t brsnoop_header = {
    .Identification_Pattern = ['b', 't', 's', 'n', 'o', 'o', 'p', '\0'];
    .Verdion_Number_Inv = 0x01000000;
    .Datalink_Type_Inv = HCI_UART_INV;  // 1002-HCI_UART
};

void btsnoop_init(void)
{
    port_btsnoop_out((uint8_t *)&brsnoop_header, sizeof(btsnoop_header_t));
}

void btsnoop_packet_recored_out(uint32_t Packet_Flag, uint8_t Data, uint32_t Data_Len)
{
    
}