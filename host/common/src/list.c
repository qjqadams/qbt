#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "list_common.h"

uint8_t add_node_to_tail(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;
    if(list && node && (node_tmp != node)) {
        if(!node_tmp) {
            *list = node;
            return true;
        }
        while(node_tmp->next) {
            node_tmp = node_tmp->next;
            if(node_tmp == node) {
                return false;
            }
        }
        node_tmp->next = node;
        node->next = NULL;
        return true;
    }
    return false;
}


uint8_t remove_node_form_list(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;

    if(list && node_tmp && node) {
        if(node_tmp == node) {
            *list = NULL;
            return true;
        }
        while(node_tmp->next) {
            node_tmp = node_tmp->next;
            if(node_tmp == node) {
                node_tmp->next = NULL;
                return true;
            }
        }
    }
    return false;
}

node_t *pop_node_form_head(node_t **list)
{
    node_t *node_tmp = *list;

    if(list && node_tmp) {
        *list = node_tmp->next;
        return node_tmp;
    }
    return NULL;
}

node_t *get_list_head(node_t **list)
{
    if(list) {
        return *list;
    }
    return NULL;
}

node_t *get_next_node(node_t *node)
{
    if(node) {
        return node->next;
    }
    return NULL;
}