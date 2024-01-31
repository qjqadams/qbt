#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "port_ui.h"
#include "gatt_ui.h"
#include "sm_ui.h"

#define GAP_EVENT(event_id)    ((0<<16) | event_id)

static gap_events_handler_node_t handler_node = {0};
static hci_events_handler_node_t hci_events_handler_node = {0};
static uint8_t gap_role_handle = 0;

void l2cap_test_async_cb(void *param)
{
    uint32_t event = (uint32_t)(uintptr_t)param;
    switch(event) {
    case GAP_EVENT(GAP_EVT_OPENED):
        DBG_IPRINTF("handle GAP_EVT_OPENED\n");
        if(gap_role_create(GAP_PERIPHERAL_ROLE, &gap_role_handle)) {
            gap_peripheral_modes_t peripheral_modes = {0};

            peripheral_modes.discovery_mode = GAP_LIMITED_DISCOVERABLE_MODE;
            peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
            peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
            gap_peripheral_modes_enter(gap_role_handle, &peripheral_modes, (uint8_t *)"qjq_test", 0, NULL);
        }
        else {
            DBG_WPRINTF("gap_role_create failed!!!\n", event);
        }
        break;
    default:
        DBG_WPRINTF("gap_test_async_cb: unkonw event_id!!!\n", event);
        break;
    }
}

static void gap_events_handle(uint16_t event_id, void *param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        port_async_call_func(l2cap_test_async_cb, (void *)(uintptr_t)GAP_EVENT(event_id));
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
    }
}

static void hci_events_handle(uint16_t event_id, void *param)
{
    // DBG_IPRINTF("event_id=0x%x\n", event_id);
    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_event_packet_t *event_packet = param;

        if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            gap_peripheral_modes_t peripheral_modes = {0};

            DBG_IPRINTF("HCI_DISCONNECTION_COMPLETE_EVENT_CODE\n");
            peripheral_modes.discovery_mode = GAP_LIMITED_DISCOVERABLE_MODE;
            peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
            peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
            gap_peripheral_modes_enter(gap_role_handle, &peripheral_modes, (uint8_t *)"qjq_test", 0, NULL);
        }
    }
}

void l2cap_test(void)
{
    sm_init_param_t sm_init_param = {0};

    hci_init(TRANSPORT_H4);
    gap_init();
    handler_node.handle = gap_events_handle;
    gap_events_handler_register(&handler_node);
    hci_events_handler_node.handle = hci_events_handle;
    hci_events_handler_register(&hci_events_handler_node);
    l2cap_init();
    gatt_init();
    memcpy(sm_init_param.IR, "qwertyuiop123456", sizeof(sm_init_param.IR));
    memcpy(sm_init_param.ER, "qwertyuiop654321", sizeof(sm_init_param.ER));
    sm_init_param.IO_Capability = SM_IO_CAPABILITY_DISPLAY_YES_NO;
    sm_init_param.AuthReq = SM_AUTHREQ_FLAG_BONDING | SM_AUTHREQ_FLAG_MITM | SM_AUTHREQ_FLAG_SC | SM_AUTHREQ_FLAG_CT2;  // SC
    // sm_init_param.AuthReq = SM_AUTHREQ_FLAG_BONDING | SM_AUTHREQ_FLAG_MITM | SM_AUTHREQ_FLAG_CT2;  // Legacy
    sm_init_param.Maximum_Encryption_Key_Size = 16;
    sm_init_param.Initiator_Key_Distribution = SM_KEY_DISTRIBUTION_FLAG_ENCKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY | SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_LINKKEY;
    sm_init_param.Responder_Key_Distribution = SM_KEY_DISTRIBUTION_FLAG_ENCKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY | SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_LINKKEY;
    sm_init(&sm_init_param);
    DBG_IPRINTF("l2cap_test finished!!!\n");
}