#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "list_common.h"

uint8_t add_node_to_tail(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;
    if(list && node && (node_tmp != node)) {
        if(!node_tmp) {
            *list = node;
            node->next = NULL;
            return true;
        }
        while(node_tmp->next) {
            if(node_tmp->next == node) {
                DBG_EPRINTF("node=0x%x already exists\n", node);
                return false;
            }
            node_tmp = node_tmp->next;
        }
        node_tmp->next = node;
        node->next = NULL;
        return true;
    }
    DBG_EPRINTF("list=0x%x node=0x%x list[0]=0x%x\n", list, node, list[0]);
    return false;
}

uint8_t add_node_to_head(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;
    if(list && node && (node_tmp != node)) {
        if(!node_tmp) {
            *list = node;
            node->next = NULL;
        }
        else {
            // TODO: Check whether the node exists in the list.
            *list = node;
            node->next = node_tmp;
        }
        return true;
    }
    DBG_EPRINTF("list=0x%x node=0x%x list[0]=0x%x\n", list, node, list[0]);
    return false;
}

uint8_t remove_node_form_list(node_t **list, node_t *node)
{
    node_t *node_tmp = *list;

    if(list && node_tmp && node) {
        if(node_tmp == node) {
            *list = node->next;
            return true;
        }
        while(node_tmp->next) {
            if(node_tmp->next == node) {
                node_tmp->next = node->next;
                return true;
            }
            node_tmp = node_tmp->next;
        }
    }
    DBG_EPRINTF("list=0x%x node=0x%x list[0]=0x%x\n", list, node, list[0]);
    return false;
}

node_t *pop_node_form_head(node_t **list)
{
    node_t *node_tmp = *list;

    if(list && node_tmp) {
        *list = node_tmp->next;
        return node_tmp;
    }
    DBG_WPRINTF("list=0x%x list[0]=0x%x\n", list, list[0]);
    return NULL;
}

node_t *get_list_head(node_t **list)
{
    if(list) {
        return *list;
    }
    DBG_EPRINTF("list=0x%x\n", list);
    return NULL;
}

node_t *get_next_node(node_t *node)
{
    if(node) {
        return node->next;
    }
    DBG_EPRINTF("node=0x%x\n", node);
    return NULL;
}