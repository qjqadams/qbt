#include <stddef.h>
#include "list.h"


typedef void (*hci_notification_cb_t)(void *param);

typedef struct hci_handler_node_s {
    struct node_s *next;
    hci_notification_cb_t cb;
    void *param;
} hci_cmd_notification_node_t;




static node_t *cmd_cb_list = NULL;



uint8_t hci_cmd_can_send_notification_add(hci_cmd_notification_node_t *notification_node)
{
    if(!add_node_to_tail(&cmd_cb_list, (node_t *)notification_node)) {
        return 0;
    }
    return 1;
}


uint8_t *hci_cmd_buffer_get(void)
{
    
}