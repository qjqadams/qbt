#define DBG_LEVEL  (DBG_LEVEL_WARNING)
#include "debug_log.h"
#include "hci_internal.h"

hci_context_t hci_context = {0};

// =====================================================
// connection_resource相关函数
// =====================================================
hci_connection_resource_t *hci_connection_resource_get(uint16_t Connection_Handle)
{
    hci_connection_resource_t *resource = (hci_connection_resource_t *)hci_context.connection_resource_list;

    while(resource) {
        if(resource->Connection_Handle == Connection_Handle) {
            return resource;
        }
        resource = (hci_connection_resource_t *)resource->next;
    }
    DBG_WPRINTF("hci_connection_resource_get(0x%x) failed!!!\n", Connection_Handle);
    return NULL;
}

void hci_connection_resource_release(uint16_t Connection_Handle)
{
    hci_connection_resource_t *resource = (hci_connection_resource_t *)hci_context.connection_resource_list;

    while(resource) {
        if(resource->Connection_Handle == Connection_Handle) {
            resource->is_valid = false;
        }
        resource = (hci_connection_resource_t *)resource->next;
    }
}

hci_connection_resource_t *hci_connection_resource_alloc(void)
{
    hci_connection_resource_t *resource = (hci_connection_resource_t *)hci_context.connection_resource_list;

    while(resource) {
        if(!resource->is_valid) {
            resource->is_valid = true;
            return resource;
        }
        resource = (hci_connection_resource_t *)resource->next;
    }
    DBG_WPRINTF("hci_connection_resource_alloc failed!!!\n");
    return NULL;
}


// =====================================================
// 事件相关函数
// =====================================================
void hci_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = hci_context.handler_list;
    hci_evt_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (hci_evt_handler_node_t *)node_tmp;
        // DBG_IPRINTF("hci_call_events_handler\n");
        handler_node->handle(event_id, param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}


// =====================================================
// send_req相关函数
// =====================================================
void hci_cmd_send_completed(hci_event_packet_t *packet)
{
    hci_cmd_send_node_t *cmd_in_process = hci_context.cmd_in_process;

    remove_node_form_list(&hci_context.cmd_list, (node_t *)hci_context.cmd_in_process);
    hci_context.cmd_in_process = NULL;
    if(cmd_in_process->cb) {
        cmd_in_process->cb(packet, cmd_in_process->original_param);
    }
    hci_try_to_send_next_cmd();
}

static void hci_cmd_sent_cb(void *original_param)
{
    // cmd发送完成后需等待complete或status事件，此时还不算发送完成
    hci_context.send_ready = true;
    // hci_try_to_send_next_iso();
    hci_try_to_send_next_acl();
}

void hci_try_to_send_next_cmd(void)
{
    hci_cmd_send_node_t *node = NULL;

	if(!hci_context.cmd_in_process && hci_context.send_ready && hci_context.Num_HCI_Command_Packets) {
        node = (hci_cmd_send_node_t *)hci_context.cmd_list;
        if(node) {
            uint8_t length = 0;
            hci_context.cmd_in_process = node;
            hci_context.send_ready = false;
            memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, &node->header, sizeof(node->header));
            length += sizeof(node->header);
            if(node->Data0 && node->Data0_Len) {
                memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, node->Data0, node->Data0_Len);
                length += node->Data0_Len;
                if(node->Data1 && node->Data1_Len) {
                    memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, node->Data1, node->Data1_Len);
                    // length += node->Data1_Len;
                }
            }
            hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, hci_cmd_sent_cb, node->original_param);
        }
    }
}

static void hci_acl_sent_cb(void *original_param)
{
    hci_acl_send_node_t *acl_in_process = hci_context.acl_in_process;

    // acl数据发送完成后就调用回调，
    hci_context.send_ready = true;
    remove_node_form_list(&hci_context.acl_list, (node_t *)hci_context.acl_in_process);
    hci_context.acl_in_process = NULL;
    if(acl_in_process->cb) {
        acl_in_process->cb(acl_in_process->original_param);
    }
    // hci_try_to_send_next_iso();
    hci_try_to_send_next_acl();
    hci_try_to_send_next_cmd();
}

void hci_try_to_send_next_acl(void)
{
    hci_acl_send_node_t *node = NULL;
    hci_connection_resource_t *resource = NULL;

	if(!hci_context.acl_in_process && hci_context.send_ready) {
        node = (hci_acl_send_node_t *)hci_context.acl_list;
        while(node) {
            resource = hci_connection_resource_get(node->header.Handle);
            if(resource && resource->Num_Data_Packets_Can_Send) {
                uint8_t length = 0;
                hci_context.acl_in_process = node;
                hci_context.send_ready = false;
                memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, &node->header, sizeof(node->header));
                length += sizeof(node->header);
                if(node->Data0 && node->Data0_Len) {
                    memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, node->Data0, node->Data0_Len);
                    length += node->Data0_Len;
                    if(node->Data1 && node->Data1_Len) {
                        memcpy(hci_context.send_buffer + HCI_TRANSPORT_HEADER_LEN + length, node->Data1, node->Data1_Len);
                        // length += node->Data1_Len;
                    }
                }
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_ACL, hci_context.send_buffer, hci_acl_sent_cb, node->original_param);
                break;
            }
            node = (hci_acl_send_node_t *)node->next;
        }
    }
}