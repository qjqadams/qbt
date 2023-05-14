#define _PIXOS_LOOP_H
#define _PIXOS_LOOP_H

typedef void (* callback_t)(void *param)

typedef struct loop_node_s {
	struct loop_node_s *next;
	callback_t func;
} loop_node_t;

uint8_t add_loop_node()

#endif //_PIXOS_LOOP_H

