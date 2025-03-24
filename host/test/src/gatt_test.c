#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "att_ui.h"
#include "gatt_ui.h"
#include "gatt_ui.h"

static gap_peripheral_context_t gap_peripheral_context = {0};
static gap_handle_t peripheral_handle = NULL;
static gap_req_node_t gap_req_node = {0};
static gatt_connection_resource_t gatt_connection_resource = {0};

static void gap_req_cb(void *original_param, gap_req_result_t *result)
{
    if(result->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_ENTER status=0x%x\n", result->status);
    }
    else if(result->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_EXIT status=0x%x\n", result->status);
    }
}

// static void att_db_init(void)
// {
//     att_db_attribute_group_type_add(context->att_context_handle, UUID16_PRIMARY_SERVICE);
//     att_db_attribute_group_type_add(context->att_context_handle, UUID16_SECONDARY_SERVICE);
//     att_db_attribute_group_type_add(context->att_context_handle, UUID16_CHARACTERISTIC);

//     att_attribute_add(UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, sizeof(test_sevice_uuid), (uint8_t *)test_sevice_uuid, false, NULL, NULL);
//     att_attribute_add(UUID16_CHARACTERISTIC, ATT_PERMISSIONS_READABLE, , (uint8_t *)declaration_value, false, NULL, NULL);

// }

void gatt_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    peripheral_handle = gap_peripheral_add(&gap_peripheral_context);
    gap_peripheral_init(peripheral_handle);
    gap_req_node.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
    gap_req_node.param.peripheral_modes_enter.peripheral_handle = peripheral_handle;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.generation_mode = GAP_ADDRESS_GENERATION_MODE_PUBLIC;
    memcpy(gap_req_node.param.peripheral_modes_enter.Device_Name, "qjq", sizeof("qjq"));
    gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data = NULL;
    gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data_Len = 0;
    gap_req_node.cb = gap_req_cb;
    gap_req_node.original_param = NULL; 
    gap_req(&gap_req_node);
    l2cap_init();
    att_init();
    gatt_init();
    gatt_connection_resource_add(&gatt_connection_resource, peripheral_handle);
}