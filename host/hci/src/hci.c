#include <stddef.h>
#define DBG_INFO_ENABLE (1)
#include "port_ui.h"
#include "debug_log.h"
#include "list_ui.h"
#include "hci_packet.h"
#include "hci_common.h"

#define HCI_RECEICE_BUFFER_SIZE (256)
#define HCI_SEND_BUFFER_SIZE (256)

typedef enum packet_type_e {
    ACL_PACKET = 0x2,
    SCO_PACKET = 0x3,
    EVENT_PACKET = 0x4,
    ISO_PACKET = 0x5,
} packet_type_t;

typedef enum parse_state_e {
    RECEIVE_PACKET_TYPE,
    RECEIVE_EVENT_HEADER,
    RECEIVE_PLAYLOAD,
} parse_state_t;

typedef struct hci_context_s {
    transport_type_t transport_type;
    parse_state_t parse_st;
    node_t *event_hander_list;
    char receive_data[HCI_RECEICE_BUFFER_SIZE];
    char send_data[HCI_SEND_BUFFER_SIZE];
} hci_context_t;
hci_context_t hci_context = {0};

static void call_event_handler(void)
{
    node_t *node_tmp = hci_context.event_hander_list;
    hci_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (hci_handler_node_t *)node_tmp;
        handler_node->handle(&hci_context.receive_data[HCI_H4_PACKET_TYPE_SIZE]);
        node_tmp = node_tmp->next;
    }
}

static void hci_parse_h4_data(void)
{
    unsigned short receive_len = 0;
    unsigned short receive_pos = 0;

    switch (hci_context.parse_st) {
        case RECEIVE_PACKET_TYPE:
            if(hci_context.receive_data[0] == EVENT_PACKET) {
                receive_len = HCI_EVENT_HEADER_SIZE;
                receive_pos = HCI_H4_PACKET_TYPE_SIZE;
                hci_context.parse_st = RECEIVE_EVENT_HEADER;
            }
            else if(hci_context.receive_data[0] == ACL_PACKET) {

            }
            else if(hci_context.receive_data[0] == SCO_PACKET) {

            }
            else if(hci_context.receive_data[0] == ISO_PACKET) {

            }
            else {
                DBG_EPRINTF("hci_parse_h4_data: error!!! unknow packet type!!!\n");
            }
            break;
        case RECEIVE_EVENT_HEADER:
            receive_len = hci_context.receive_data[HCI_H4_PACKET_TYPE_SIZE + HCI_EVENT_PARAM_LEN_INDEX];
            if(receive_len > (HCI_RECEICE_BUFFER_SIZE - HCI_H4_PACKET_TYPE_SIZE - HCI_EVENT_HEADER_SIZE)) {
                receive_len = HCI_H4_PACKET_TYPE_SIZE;
                receive_pos = 0;
                hci_context.parse_st = RECEIVE_PACKET_TYPE;
            }
            else {
                receive_pos = HCI_H4_PACKET_TYPE_SIZE + HCI_EVENT_PLAYLOAD_INDEX;
                hci_context.parse_st = RECEIVE_PLAYLOAD;
            }
            break;
        case RECEIVE_PLAYLOAD:
                // call event handlers
                call_event_handler();
                receive_len = HCI_H4_PACKET_TYPE_SIZE;
                receive_pos = 0;
                hci_context.parse_st = RECEIVE_PACKET_TYPE;
            break;
        default:
            DBG_ASSERT(0);
            break;
    }

    if(receive_len) {
        DBG_IPRINTF("receive_pos=%x receive_len=%x\n", receive_pos, receive_len);
        port_transport_receive(&hci_context.receive_data[receive_pos], receive_len, hci_parse_h4_data);
    }
    else {
        DBG_EPRINTF("hci_parse_h4_data: error!!! receive_len==0\n");
    }
}

int hci_event_handler_register(hci_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&hci_context.event_hander_list, (node_t *)handler_node)) {
        return 0;
    }
    return -1;
}

void *hci_send_bufer_get(void)
{
    if(hci_context.transport_type == TRANSPORT_H4) {
        return &hci_context.receive_data[HCI_H4_PACKET_TYPE_SIZE];
    }
    else {
        DBG_EPRINTF("hci_send_bufer_get: error!!! transport_type=0x%x is not supported.", hci_context.transport_type);
        return NULL;
    }
}

unsigned short hci_send_buffer_len_get(void)
{
    if(hci_context.transport_type == TRANSPORT_H4) {
        return HCI_SEND_BUFFER_SIZE - HCI_H4_PACKET_TYPE_SIZE;
    }
    else {
        DBG_EPRINTF("hci_send_buffer_len_get: error!!! transport_type=0x%x is not supported.", hci_context.transport_type);
        return 0;
    }
}

void hci_init(transport_type_t transport_type)
{
    hci_context.transport_type = transport_type;
    hci_context.parse_st = RECEIVE_PACKET_TYPE;
    if(hci_context.transport_type == TRANSPORT_H4) {
        port_transport_receive(&hci_context.receive_data[0], HCI_H4_PACKET_TYPE_SIZE, hci_parse_h4_data);
    }
    else {
        DBG_EPRINTF("hci_init: error!!! transport_type=0x%x is not supported.", hci_context.transport_type);
    }
}