#ifndef _LIST_UI_H
#define _LIST_UI_H

#include <stdint.h>
#include "list_common.h"

uint8_t add_node_to_tail(node_t **list, node_t *node);
uint8_t add_node_to_head(node_t **list, node_t *node);
uint8_t remove_node_form_list(node_t **list, node_t *node);
node_t *pop_node_form_head(node_t **list);
node_t *get_list_head(node_t **list);
node_t *get_next_node(node_t *node);

#endif //_LIST_UI_H