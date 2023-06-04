#include <stddef.h>
#include "list_common.h"

int add_node_to_tail(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;
    if(list && node && (node_tmp != node)) {
        if(!node_tmp) {
            *list = node;
            return 0;
        }
        while(node_tmp->next) {
            node_tmp = node_tmp->next;
            if(node_tmp == node) {
                return -1;
            }
        }
        node_tmp->next = node;
        node->next = NULL;
        return 0;
    }
    return -1;
}


int remove_node_form_list(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;

    if(list && node_tmp && node) {
        if(node_tmp == node) {
            *list = NULL;
            return 0;
        }
        while(node_tmp->next) {
            node_tmp = node_tmp->next;
            if(node_tmp == node) {
                node_tmp->next = NULL;
                return 0;
            }
        }
    }
    return -1;
}