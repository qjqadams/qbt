#include <stddef.h>
#define DBG_LEVEL  (DBG_LEVEL_WARNING)
#include "port_ui.h"
#include "debug_log.h"
#include "hci_h4_packet.h"
#include "hci_transport_common.h" 
#include "btsnoop_ui.h"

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
static void *transport_h4_sent_param = NULL;
static hci_transport_sent_cb_t transport_h4_sent_cb = NULL;
static uint8_t receive_data[HCI_RECEICE_BUFFER_SIZE] = {0};
static uint8_t send_data[HCI_SEND_BUFFER_SIZE] = {0};

static void hci_transport_h4_parse_data(void)
{
    uint16_t receive_len = 0;
    uint8_t *receive_addr = NULL;
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)receive_data;

    DBG_IPRINTF("hci_transport_h4_parse_data: parse_st=0x%x\n", parse_st);
    switch (parse_st) {
        case RECEIVE_PACKET_TYPE:
            DBG_IPRINTF("packet_type=0x%x\n", h4_packet->packet_type);
            if(h4_packet->packet_type == HCI_H4_EVENT_PACKET) {
                receive_len = sizeof(h4_packet->hci_data.event_packet.header);
                receive_addr = (uint8_t *)&h4_packet->hci_data.event_packet.header;
            }
            else if(h4_packet->packet_type == HCI_H4_ACL_PACKET) {
                receive_len = sizeof(h4_packet->hci_data.acl_packet.header);
                receive_addr = (uint8_t *)&h4_packet->hci_data.acl_packet.header;
            }
            // else if(h4_packet->packet_type == HCI_H4_SCO_PACKET) {

            // }
            // else if(h4_packet->packet_type == HCI_H4_ISO_PACKET) {

            // }
            else {
                DBG_EPRINTF("hci_transport_h4_parse_data: error!!! unknow packet type!!!\n");
            }
            parse_st = RECEIVE_EVENT_HEADER;
            break;
        case RECEIVE_EVENT_HEADER: {
            uint8_t header_len = 0;

            if(h4_packet->packet_type == HCI_H4_EVENT_PACKET) {
                receive_len = h4_packet->hci_data.event_packet.header.Parameter_Total_Length;
                header_len = sizeof(h4_packet->hci_data.event_packet.header);
                receive_addr = (uint8_t *)&h4_packet->hci_data.event_packet.Event_Parameter;
            }
            else if(h4_packet->packet_type == HCI_H4_ACL_PACKET) {
                receive_len = h4_packet->hci_data.acl_packet.header.Data_Total_Length;
                header_len = sizeof(h4_packet->hci_data.acl_packet.header);
                receive_addr = (uint8_t *)&h4_packet->hci_data.acl_packet.Data;
            }
            else {
                DBG_EPRINTF("hci_transport_h4_parse_data: unknow packet type=0x%x\n", h4_packet->packet_type);
            }
            if((receive_len + header_len) > HCI_RECEICE_BUFFER_SIZE) {
                DBG_EPRINTF("hci_transport_h4_parse_data: The packet length=0x%x is greater than HCI_RECEICE_BUFFER_SIZE=0x%x!!!\n", receive_len + header_len, HCI_RECEICE_BUFFER_SIZE);
            }
            else {
                parse_st = RECEIVE_PLAYLOAD;
            }
            break;
        }
        case RECEIVE_PLAYLOAD:
            // TODO: Determine packet type
            // call event handlers
            if(h4_packet->packet_type == HCI_H4_EVENT_PACKET) {
                btsnoop_recored_out(PACKET_DIRECTION_FLAG_RECEIVED | PACKET_COMMAND_FLAG_CMD_EVENT, (uint8_t *)h4_packet
                    , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.event_packet.header) + h4_packet->hci_data.event_packet.header.Parameter_Total_Length);
                DBG_IPRINTF("hci_transport_event_handle=%x\n", hci_transport_event_handle);
                if(hci_transport_event_handle) {
                    hci_transport_event_handle(&h4_packet->hci_data.event_packet);
                }
            }
            else if(h4_packet->packet_type == HCI_H4_ACL_PACKET) {
                btsnoop_recored_out(PACKET_DIRECTION_FLAG_RECEIVED | PACKET_COMMAND_FLAG_DATA, (uint8_t *)h4_packet
                    , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.acl_packet.header) + h4_packet->hci_data.acl_packet.header.Data_Total_Length);
                DBG_IPRINTF("hci_transport_acl_handle=%x\n", hci_transport_acl_handle);
                if(hci_transport_acl_handle) {
                    hci_transport_acl_handle(&h4_packet->hci_data.acl_packet);
                }
            }
            else {
                DBG_EPRINTF("hci_transport_h4_parse_data: unknow packet type=0x%x\n", h4_packet->packet_type);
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

static void hci_transport_h4_transport_sent_cb(void)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)send_data;

    if(h4_packet->packet_type == HCI_H4_CMD_PACKET) {
        btsnoop_recored_out(PACKET_DIRECTION_FLAG_SENT | PACKET_COMMAND_FLAG_CMD_EVENT, (uint8_t *)h4_packet
            , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.cmd_packet.header) + h4_packet->hci_data.cmd_packet.header.Parameter_Total_Length);
    }
    else if(h4_packet->packet_type == HCI_H4_ACL_PACKET) {
        btsnoop_recored_out(PACKET_DIRECTION_FLAG_SENT | PACKET_COMMAND_FLAG_DATA, (uint8_t *)h4_packet
            , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.acl_packet.header) + h4_packet->hci_data.acl_packet.header.Data_Total_Length);
    }
    if(transport_h4_sent_cb) {
        transport_h4_sent_cb(transport_h4_sent_param);
    }
}

static uint16_t hci_transport_h4_receive_buffer_len_get(void)
{
    return HCI_RECEICE_BUFFER_SIZE;
}

static void hci_transport_h4_packet_send(hci_transport_packet_type_t packet_type, uint8_t *packet, hci_transport_sent_cb_t sent_cb, void *param)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)send_data;

    if(packet == (uint8_t *)&h4_packet->hci_data) {
        transport_h4_sent_param = param;
        transport_h4_sent_cb = sent_cb;
        if(packet_type == HCI_TRANSPORT_PACKET_CMD) {
            DBG_IPRINTF("send CMD %x %x %x %x len=%x\n", send_data[0], send_data[1], send_data[2], send_data[3]
                , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.cmd_packet.header) + h4_packet->hci_data.cmd_packet.header.Parameter_Total_Length);
            h4_packet->packet_type = HCI_H4_CMD_PACKET;
            port_transport_send((uint8_t *)h4_packet
                , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.cmd_packet.header) + h4_packet->hci_data.cmd_packet.header.Parameter_Total_Length
                , hci_transport_h4_transport_sent_cb);
        }
        else if(packet_type == HCI_TRANSPORT_PACKET_ACL) {
            DBG_IPRINTF("send ACL %x %x %x %x len=%x\n", send_data[0], send_data[1], send_data[2], send_data[3]
                , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.acl_packet.header) + h4_packet->hci_data.acl_packet.header.Data_Total_Length);
            h4_packet->packet_type = HCI_H4_ACL_PACKET;
            port_transport_send((uint8_t *)h4_packet
                , sizeof(h4_packet->packet_type) + sizeof(h4_packet->hci_data.acl_packet.header) + h4_packet->hci_data.acl_packet.header.Data_Total_Length
                , hci_transport_h4_transport_sent_cb);
        }
        else {
            DBG_EPRINTF("hci_transport_h4_packet_send: unknow packet_type=0x%x\n", packet_type);
        }
    }
    else {
        DBG_EPRINTF("hci_transport_h4_packet_send: cmd_packet addr error!!!\n");
    }
}

static void hci_transport_h4_init(hci_transport_event_handle_t event_handle, hci_transport_acl_handle_t acl_handle)
{
    hci_h4_packet_t *h4_packet = (hci_h4_packet_t *)receive_data;

    // init btsnoop
    btsnoop_init(HCI_UART);
    // set handle 
    hci_transport_event_handle = event_handle;
    hci_transport_acl_handle = acl_handle;
    // start
    parse_st = RECEIVE_PACKET_TYPE;
    port_transport_receive((uint8_t *)h4_packet, sizeof(h4_packet->packet_type), hci_transport_h4_parse_data);
    DBG_IPRINTF("hci_transport_h4_init\n");
}


hci_transport_t hci_transport_h4 = {
    .send_buffer_get = hci_transport_h4_send_buffer_get,
    .send_buffer_len_get = hci_transport_h4_send_buffer_len_get,
    .receive_buffer_len_get = hci_transport_h4_receive_buffer_len_get,
    .packet_send = hci_transport_h4_packet_send,
    .init = hci_transport_h4_init,
};