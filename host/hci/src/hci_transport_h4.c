#include <stddef.h>
#define DBG_LEVEL  (DBG_LEVEL_ASSERT)
#include "port_ui.h"
#include "debug_log.h"
#include "hci_h4_packet.h"
#include "hci_transport_common.h" 

#define HCI_RECEICE_BUFFER_SIZE (256)
#define HCI_SEND_BUFFER_SIZE (256)

static hci_transport_event_handle_t hci_transport_event_handle = NULL;
static hci_transport_acl_handle_t hci_transport_acl_handle = NULL;

typedef enum parse_state_e {
    RECEIVE_PACKET_TYPE,
    RECEIVE_EVENT_HEADER,
    RECEIVE_PLAYLOAD,
} parse_state_t;
static uint8_t parse_st = 0;  // parse_state_t
static uint8_t receive_data[HCI_RECEICE_BUFFER_SIZE] = {0};
static uint8_t send_data[HCI_SEND_BUFFER_SIZE] = {0};

static void hci_transport_h4_parse_data(void)
{
    uint16_t receive_len = 0;
    uint8_t *receive_addr = NULL;
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)receive_data;

    switch (parse_st) {
        case RECEIVE_PACKET_TYPE:
            if(h4_packet->packet_type == HCI_EVENT_PACKET) {
                receive_len = sizeof(h4_packet->hci_data.event_packet.header);
                receive_addr = (uint8_t *)&h4_packet->hci_data.event_packet.header;
                parse_st = RECEIVE_EVENT_HEADER;
            }
            else if(h4_packet->packet_type == HCI_ACL_PACKET) {

            }
            else if(h4_packet->packet_type == HCI_SCO_PACKET) {

            }
            else if(h4_packet->packet_type == HCI_ISO_PACKET) {

            }
            else {
                DBG_EPRINTF("hci_transport_h4_parse_data: error!!! unknow packet type!!!\n");
            }
            break;
        case RECEIVE_EVENT_HEADER:
            receive_len = h4_packet->hci_data.event_packet.header.Parameter_Total_Length;
            if(receive_len > (HCI_RECEICE_BUFFER_SIZE - sizeof(h4_packet->hci_data.event_packet.header))) {
                receive_len = sizeof(h4_packet->packet_type);
                receive_addr = (uint8_t *)h4_packet;
                parse_st = RECEIVE_PACKET_TYPE;
            }
            else {
                receive_addr = (uint8_t *)&h4_packet->hci_data.event_packet.Event_Parameter;
                parse_st = RECEIVE_PLAYLOAD;
            }
            break;
        case RECEIVE_PLAYLOAD:
            // call event handlers
            DBG_IPRINTF("hci_transport_event_handle=%x\n", hci_transport_event_handle);
            if(hci_transport_event_handle) {
                hci_transport_event_handle(&h4_packet->hci_data.event_packet);
            }
            receive_len = sizeof(h4_packet->packet_type);
            receive_addr = (uint8_t *)h4_packet;
            parse_st = RECEIVE_PACKET_TYPE;
            break;
        default:
            DBG_ASSERT(0);
            break;
    }

    if(receive_len) {
        DBG_IPRINTF("receive_pos=%x receive_len=%x\n", (void *)receive_addr - (void *)h4_packet, receive_len);
        port_transport_receive(receive_addr, receive_len, hci_transport_h4_parse_data);
    }
    else {
        DBG_EPRINTF("hci_transport_h4_parse_data: error!!! receive_len==0\n");
    }
}


static uint8_t *hci_transport_h4_send_buffer_get(void)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)send_data;

    return (uint8_t *)&h4_packet->hci_data;
}

uint16_t hci_transport_h4_send_buffer_len_get(void)
{
    return HCI_SEND_BUFFER_SIZE - sizeof(((hci_h4_packet_t *)0)->packet_type);
}

static void hci_transport_h4_cmd_send(hci_cmd_packet_t *cmd_packet, uint16_t cmd_len, hci_transport_cmd_sent_cb_t sent_cb)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)send_data;

    if(cmd_packet == &h4_packet->hci_data.cmd_packet) {
        h4_packet->packet_type = HCI_CMD_PACKET;
        DBG_IPRINTF("hci_transport_h4_cmd_send %x %x %x %x len=%x\n", send_data[0], send_data[1], send_data[2], send_data[3], cmd_len);
        port_transport_send((uint8_t *)h4_packet, cmd_len + sizeof(h4_packet->packet_type), sent_cb);
    }
    else {
        DBG_WPRINTF("hci_transport_h4_send_buffer_get: cmd_packet addr error!!!\n");
    }
}

static void hci_transport_h4_init(hci_transport_event_handle_t event_handle, hci_transport_acl_handle_t acl_handle)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)receive_data;

    hci_transport_event_handle = event_handle;
    hci_transport_acl_handle = acl_handle;
    parse_st = RECEIVE_PACKET_TYPE;
    port_transport_receive((uint8_t *)h4_packet, sizeof(h4_packet->packet_type), hci_transport_h4_parse_data);
    DBG_IPRINTF("hci_transport_h4_init\n");
}


hci_transport_t hci_transport_h4 = {
    .send_buffer_get = hci_transport_h4_send_buffer_get,
    .send_buffer_len_get = hci_transport_h4_send_buffer_len_get,
    .cmd_send = hci_transport_h4_cmd_send,
    .init = hci_transport_h4_init,
};