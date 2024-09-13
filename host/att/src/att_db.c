#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "att_internal.h"

void att_db_attribute_group_type_add(uint8_t att_context_handle, uuid16_t group_type)
{
    uint8_t i = 0;
    att_context_t *context = NULL;
    att_db_info_t *info = NULL;

    context = att_context_get(att_context_handle);
    info = &context->att_db_info;
    for(; i < info->group_type_num; i++) {
        if(info->group_type[i] == group_type) {
            return;
        }
    }
    if(info->group_type_num < ATT_GROUP_TYPE_MAX_NUM) {
        info->group_type[info->group_type_num] = group_type;
        info->group_type_num++;
    }
    else {
        DBG_EPRINTF("info->group_type_num=0x%x ATT_GROUP_TYPE_MAX_NUM=0x%x\r\n", info->group_type_num, ATT_GROUP_TYPE_MAX_NUM);
        DBG_ASSERT(false);
    }
}

uint8_t att_db_attribute_is_group_handle(att_db_info_t *info, uuid16_t group_handle)
{
    uint8_t i = 0;

    for(; i < info->group_type_num; i++) {
        if(info->group_type[i] == info->data_base[group_handle].type) {
            return true;
        }
    }
    return false;
}

uint16_t att_db_attribute_add(uint8_t att_context_handle, uuid16_t type, uint8_t permissions, uint16_t value_len, uint8_t *value, uint16_t max_variable_len, att_attribute_written_cb_t written_cb, void *cb_param)
{
    att_context_t *context = NULL;
    att_db_info_t *info = NULL;

    context = att_context_get(att_context_handle);
    info = &context->att_db_info;
    if(info->cur_max_handle < ATT_ATTRIBUTE_MAX_HANDLE) {
        info->cur_max_handle++;
        info->data_base[info->cur_max_handle].type = type;
        info->data_base[info->cur_max_handle].permissions = permissions;
        info->data_base[info->cur_max_handle].value_len = value_len;
        info->data_base[info->cur_max_handle].value = value;
        info->data_base[info->cur_max_handle].max_variable_len = max_variable_len;
        info->data_base[info->cur_max_handle].written_cb = written_cb;
        info->data_base[info->cur_max_handle].cb_param = cb_param;
        return info->cur_max_handle;
    }
    DBG_EPRINTF("attribute_num=0x%x MAX_NUM_ATT_ATTRIBUTE=0x%x\r\n", info->cur_max_handle, ATT_ATTRIBUTE_MAX_HANDLE);
    DBG_ASSERT(false);
    return 0;
}

uint8_t att_db_attribute_value_info_get(uint8_t att_context_handle, uint16_t Attribute_Handle, uint16_t *value_len, uint8_t **value_ptr)
{
    att_context_t *context = NULL;
    att_db_info_t *info = NULL;

    context = att_context_get(att_context_handle);
    info = &context->att_db_info;
    if(context && Attribute_Handle && (Attribute_Handle <= info->cur_max_handle)) {
        if(value_len){
            *value_len = info->data_base[Attribute_Handle].value_len;
        }
        if(value_ptr) {
            *value_ptr = info->data_base[Attribute_Handle].value;
        }
        return true;
    }
    else {
        DBG_WPRINTF("att_context_handle=0x%x context=0x%x Attribute_Handle=0x%x att_db_attribute_num=0x%x\n", att_context_handle, context, Attribute_Handle, info->cur_max_handle);
    }
    return false;
}

void att_db_attribute_value_update(uint8_t att_context_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len)
{
    att_context_t *context = NULL;
    att_db_info_t *info = NULL;

    context = att_context_get(att_context_handle);
    info = &context->att_db_info;
    if(context && Attribute_Handle && (Attribute_Handle <= info->cur_max_handle) && value) {
        info->data_base[Attribute_Handle].value_len = value_len;
        info->data_base[Attribute_Handle].value = value;
        if(info->data_base[Attribute_Handle].written_cb) {
            info->data_base[Attribute_Handle].written_cb(Attribute_Handle, info->data_base[Attribute_Handle].cb_param);
        }
    }
    else {
        DBG_WPRINTF("att_context_handle=0x%x context=0x%x Attribute_Handle=0x%x att_db_attribute_num=0x%x value=0x%x\n", att_context_handle, context, Attribute_Handle, info->cur_max_handle, value);
    }
}

#if 0
void att_db_attribute_value_written(uint8_t att_context_handle, uint16_t Attribute_Handle)
{
    att_context_t *context = NULL;
    att_db_info_t *info = NULL;

    context = att_context_get(att_context_handle);
    info = &context->att_db_info;
    if(Attribute_Handle && (Attribute_Handle <= info->cur_max_handle) && (info->data_base[Attribute_Handle].written_cb)) {
        info->data_base[Attribute_Handle].written_cb(Attribute_Handle, info->data_base[Attribute_Handle].cb_param);
    }
    else {
        DBG_WPRINTF("att_context_handle=0x%x Attribute_Handle=0x%x att_db_attribute_num=0x%x written_cb=0x%x\n", att_context_handle, Attribute_Handle, info->cur_max_handle, info->data_base[att_handle].written_cb);
    }
}
#endif

uint8_t att_db_attribute_permissions_get(att_db_info_t *info, uint16_t Attribute_Handle)
{
    if(Attribute_Handle && (Attribute_Handle <= info->cur_max_handle)) {
        return info->data_base[Attribute_Handle].permissions;
    }
    DBG_EPRINTF("att_db_attribute_permissions_get: fialed!!!");
    return 0;
}

uuid16_t att_db_attribute_type_get(att_db_info_t *info, uint16_t Attribute_Handle)
{
    if(Attribute_Handle && (Attribute_Handle <= info->cur_max_handle)) {
        return info->data_base[Attribute_Handle].type;
    }
    DBG_EPRINTF("att_db_attribute_type_get: fialed!!!");
    return 0;
}

uint8_t att_db_attribute_group_end_get(att_db_info_t *info, uint16_t group_handle, uint16_t *group_end)
{
    uint8_t i = 0;
    uint16_t Ending_Handle = 0;
    uuid16_t group_type = 0;

    Ending_Handle = info->cur_max_handle;
    if(group_handle && (group_handle < Ending_Handle) && group_end) {
        group_type = info->data_base[group_handle].type;
        DBG_IPRINTF("group_handle=0x%x group_type=0x%x\r\n", group_handle, group_type);
        for(; i < info->group_type_num; i++) {
            if(info->group_type[i] == group_type) {
                uint16_t handle_tmp = group_handle + 1;

                for(; handle_tmp <= Ending_Handle; handle_tmp++) {
                    if(info->data_base[handle_tmp].type == group_type) {
                        group_end[0] = handle_tmp;
                        break;
                    }
                }
                DBG_IPRINTF("group_end=0x%x handle_tmp=0x%x Ending_Handle=0x%x\r\n", group_end[0], handle_tmp, Ending_Handle);
                if(handle_tmp > Ending_Handle) {
                    group_end[0] = Ending_Handle;
                }
                return true;
            }
        }
    }
    return false;
}

// find for only one corresponding group.
uint8_t att_db_attribute_find_by_group_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end)
{
    uint8_t i = 0;

    Ending_Handle = Ending_Handle > info->cur_max_handle ? info->cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && group_start && group_end) {
        for(; i < info->group_type_num; i++) {
            if(info->group_type[i] == Attribute_Group_Type) {
                // Attribute_Handle 
                uint16_t handle_tmp = Starting_Handle;

                DBG_IPRINTF("handle_tmp=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Group_Type=0x%x\n", handle_tmp, Starting_Handle, Ending_Handle, Attribute_Group_Type);
                for(; handle_tmp <= Ending_Handle; handle_tmp++) {
                    if(info->data_base[handle_tmp].type == Attribute_Group_Type) {
                        group_start[0] = handle_tmp;
                        DBG_IPRINTF("loop end: handle_tmp=0x%x\n", handle_tmp);
                        break;
                    }
                }
                // found a group
                DBG_IPRINTF("handle_tmp=0x%x Ending_Handle=0x%x\n", handle_tmp, Ending_Handle);
                if(handle_tmp == Ending_Handle) {
                    group_end[0] = Ending_Handle;
                    DBG_IPRINTF("found group, group_start=group_end=Ending_Handle=0x%x\n", Ending_Handle);
                    return true;
                }
                else if(handle_tmp < Ending_Handle){
                    group_end[0] = Ending_Handle;
                    handle_tmp++;
                    for(; handle_tmp <= Ending_Handle; handle_tmp++) {
                        if(info->data_base[handle_tmp].type == Attribute_Group_Type) {
                            group_end[0] = handle_tmp - 1;
                        }
                    }
                    DBG_IPRINTF("found group, group_start=0x%x group_end=0x%x\n", group_start[0], group_end[0]);
                    return true;
                }
            }
        }
    }
    DBG_WPRINTF("att_db_attribute_find_by_group_type: fialed!!!\n");
    return false;
}

// find for only one corresponding attribute type.
uint8_t att_db_attribute_find_by_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > info->cur_max_handle ? info->cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && Attribute_Handle) {
        uint16_t handle_tmp = Starting_Handle;

        DBG_IPRINTF("handle_tmp=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Type=0x%x\n", handle_tmp, Starting_Handle, Ending_Handle, Attribute_Type);
        for(; handle_tmp <= Ending_Handle; handle_tmp++) {
            if(info->data_base[handle_tmp].type == Attribute_Type) {
                Attribute_Handle[0] = handle_tmp;
                DBG_IPRINTF("found attribute: handle_tmp=0x%x\n", handle_tmp);
                return true;
            }
        }
    }
    DBG_WPRINTF("att_db_attribute_find_by_type: fialed!!!\n");
    return false;
}

// find for only one.
uint8_t att_db_attribute_find(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > info->cur_max_handle ? info->cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && Attribute_Handle) {
        if(Starting_Handle >= Ending_Handle) {
            Attribute_Handle[0] = Starting_Handle;
            return true;
        }
    }
    DBG_WPRINTF("att_db_attribute_find_by_type: fialed!!!\n");
    return false;
}

att_attribute_t *att_db_attribute_get(att_db_info_t *info, uint16_t Attribute_Handle)
{
    if(Attribute_Handle && (Attribute_Handle <= info->cur_max_handle)) {
        return &info->data_base[Attribute_Handle];
    }
    DBG_WPRINTF("att_db_attribute_get: fialed!!! Attribute_Handle=0x%x\n", Attribute_Handle);
    return NULL;
}
