#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "att_common.h"

#define ATT_ATTRIBUTE_MAX_HANDLE  (256)
#define ATT_GROUP_TYPE_MAX_NUM  (8)

static att_attribute_t att_data_base[ATT_ATTRIBUTE_MAX_HANDLE + 1] = {0};
static uint16_t att_attribute_cur_max_handle = 0;
static uuid16_t att_attribute_group_type[ATT_GROUP_TYPE_MAX_NUM];
static uint16_t att_attribute_group_type_num = 0;

void att_db_attribute_group_type_add(uuid16_t group_type)
{
    uint8_t i = 0;

    for(; i < att_attribute_group_type_num; i++) {
        if(att_attribute_group_type[i] == group_type) {
            return;
        }
    }
    if(att_attribute_group_type_num < ATT_GROUP_TYPE_MAX_NUM) {
        att_attribute_group_type[att_attribute_group_type_num] = group_type;
        att_attribute_group_type_num++;
    }
    else {
        DBG_EPRINTF("att_attribute_group_type_num=0x%x ATT_GROUP_TYPE_MAX_NUM=0x%x\r\n", att_attribute_group_type_num, ATT_GROUP_TYPE_MAX_NUM);
        DBG_ASSERT(false);
    }
}

uint8_t att_db_attribute_is_group_handle(uuid16_t group_handle)
{
    uint8_t i = 0;

    for(; i < att_attribute_group_type_num; i++) {
        if(att_attribute_group_type[i] == att_data_base[group_handle].type) {
            return true;
        }
    }
    return false;
}

uint16_t att_db_attribute_add(uuid16_t type, uint8_t permissions, attribute_value_access_t *access)
{
    uint16_t ret = 0;

    if((att_attribute_cur_max_handle < ATT_ATTRIBUTE_MAX_HANDLE)
        && !((access->access_mode == ATT_ACCESS_MODE_DIRECTLY) 
        && (access->u.directly.len > sizeof(access->u.directly.value)))) {
        att_attribute_cur_max_handle++;
        att_data_base[att_attribute_cur_max_handle].type = type;
        att_data_base[att_attribute_cur_max_handle].permissions = permissions;
        memcpy(&att_data_base[att_attribute_cur_max_handle].access, access, sizeof(att_data_base[att_attribute_cur_max_handle].access));
        return att_attribute_cur_max_handle;
    }
    DBG_EPRINTF("att_db_attribute_num=0x%x MAX_NUM_ATT_ATTRIBUTE=0x%x directly.len=0x%x sizeof(directly.value)=0x%x\r\n"
        , att_attribute_cur_max_handle, ATT_ATTRIBUTE_MAX_HANDLE, access->u.directly.len, sizeof(access->u.directly.value));
    DBG_ASSERT(false);
    return ret;
}

uint8_t att_db_attribute_value_read(uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value)
{
    uint8_t ret = false;
    if(att_handle && (att_handle <= att_attribute_cur_max_handle)) {
        attribute_value_access_t *access = NULL;
        att_access_cb_param_t access_cb_param = {0};

        access = &att_data_base[att_handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            if((offset < access->u.directly.len) && ((offset + len) <= access->u.directly.len)) {
                memcpy(value, access->u.directly.value + offset, len);
                ret = true;
            }
            else {
                DBG_WPRINTF("offset=0x%x len=0x%x directly.len=0x%x\n", offset, len, access->u.directly.len);
            }
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            if((offset < access->u.by_addr.len) && ((offset + len) <= access->u.by_addr.len)) {
                memcpy(value, access->u.by_addr.addr + offset, len);
                ret = true;
            }
            else {
                DBG_WPRINTF("offset=0x%x len=0x%x by_addr.len=0x%x\n", offset, len, access->u.by_addr.len);
            }
        }
        else {
            access_cb_param.read_value.offset = offset;
            access_cb_param.read_value.len = len;
            access_cb_param.read_value.value = value;
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_READ_VALUE, &access_cb_param, access->u.by_cb.original_param);
        }
    }
    return ret;
}

uint8_t att_db_attribute_value_write(uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value)
{
    uint8_t ret = false;

    if(att_handle && (att_handle <= att_attribute_cur_max_handle)) {
        attribute_value_access_t *access = NULL;
        att_access_cb_param_t access_cb_param = {0};

        access = &att_data_base[att_handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            if((offset < access->u.directly.len) && ((offset + len) <= access->u.directly.len)) {
                memcpy(access->u.directly.value + offset, value, len);
                ret = true;
            }
            else {
                DBG_WPRINTF("offset=0x%x len=0x%x directly.len=0x%x\n", offset, len, access->u.directly.len);
            }
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            if((offset < access->u.by_addr.len) && ((offset + len) <= access->u.by_addr.len)) {
                memcpy(access->u.by_addr.addr + offset, value, len);
                ret = true;
            }
            else {
                DBG_WPRINTF("offset=0x%x len=0x%x by_addr.len=0x%x\n", offset, len, access->u.by_addr.len);
            }
        }
        else {
            access_cb_param.write_value.offset = offset;
            access_cb_param.write_value.len = len;
            access_cb_param.write_value.value = value;
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_WRITE_VALUE, &access_cb_param, access->u.by_cb.original_param);
        }
    }
    return ret;
}

uint8_t att_db_attribute_value_info_read(uint16_t att_handle, uint16_t *value_len, uint8_t **value_ptr)
{
    uint8_t ret = false;
    uint16_t value_len_tmp = 0;
    uint8_t *value_ptr_tmp = NULL;

    if(att_handle && (att_handle <= att_attribute_cur_max_handle)) {
        attribute_value_access_t *access = NULL;
        att_access_cb_param_t access_cb_param = {0};

        access = &att_data_base[att_handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            value_len_tmp = access->u.directly.len;
            value_ptr_tmp = access->u.directly.value;
            ret = true;
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            value_len_tmp = access->u.by_addr.len;
            value_ptr_tmp = access->u.by_addr.addr;
            ret = true;
        }
        else {
            access_cb_param.read_value_info.value_len = &value_len_tmp;
            access_cb_param.read_value_info.value_ptr = &value_ptr_tmp;
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_READ_VALUE_INFO, &access_cb_param, access->u.by_cb.original_param);
        }
    }
    if(ret) {
        if(value_len) {
            *value_len = value_len_tmp;
        }
        if(value_ptr) {
            *value_ptr = value_ptr_tmp;
        }
    }
    else {
        DBG_WPRINTF("att_handle=0x%x att_db_attribute_num=0x%x\n", att_handle, att_attribute_cur_max_handle);
    }
    return ret;
}

uint8_t att_db_attribute_permissions_get(uint16_t att_handle)
{
    if(att_handle && (att_handle <= att_attribute_cur_max_handle)) {
        return att_data_base[att_handle].permissions;
    }
    DBG_EPRINTF("att_db_attribute_permissions_get: fialed!!!");
    return 0;
}

uuid16_t att_db_attribute_type_get(uint16_t att_handle)
{
    if(att_handle && (att_handle <= att_attribute_cur_max_handle)) {
        return att_data_base[att_handle].type;
    }
    DBG_EPRINTF("att_db_attribute_type_get: fialed!!!");
    return 0;
}

uint8_t att_db_attribute_group_end_get(uint16_t group_handle, uint16_t *group_end)
{
    uint8_t i = 0;
    uint16_t Ending_Handle = 0;
    uuid16_t group_type = 0;

    Ending_Handle = att_attribute_cur_max_handle;
    if(group_handle && (group_handle < Ending_Handle) && group_end) {
        group_type = att_data_base[group_handle].type;
        DBG_IPRINTF("group_handle=0x%x group_type=0x%x\r\n", group_handle, group_type);
        for(; i < att_attribute_group_type_num; i++) {
            if(att_attribute_group_type[i] == group_type) {
                uint16_t att_handle = group_handle + 1;

                for(; att_handle <= Ending_Handle; att_handle++) {
                    if(att_data_base[att_handle].type == group_type) {
                        group_end[0] = att_handle;
                        break;
                    }
                }
                DBG_IPRINTF("group_end=0x%x att_handle=0x%x Ending_Handle=0x%x\r\n", group_end[0], att_handle, Ending_Handle);
                if(att_handle > Ending_Handle) {
                    group_end[0] = Ending_Handle;
                }
                return true;
            }
        }
    }
    return false;
}

// find for only one corresponding group.
uint8_t att_db_attribute_find_by_group_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end)
{
    uint8_t i = 0;

    Ending_Handle = Ending_Handle > att_attribute_cur_max_handle ? att_attribute_cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && group_start && group_end) {
        for(; i < att_attribute_group_type_num; i++) {
            if(att_attribute_group_type[i] == Attribute_Group_Type) {
                // att_handle 
                uint16_t att_handle = Starting_Handle;

                DBG_IPRINTF("att_handle=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Group_Type=0x%x\n", att_handle, Starting_Handle, Ending_Handle, Attribute_Group_Type);
                for(; att_handle <= Ending_Handle; att_handle++) {
                    if(att_data_base[att_handle].type == Attribute_Group_Type) {
                        group_start[0] = att_handle;
                        DBG_IPRINTF("loop end: att_handle=0x%x\n", att_handle);
                        break;
                    }
                }
                // found a group
                DBG_IPRINTF("att_handle=0x%x Ending_Handle=0x%x\n", att_handle, Ending_Handle);
                if(att_handle == Ending_Handle) {
                    group_end[0] = Ending_Handle;
                    DBG_IPRINTF("found group, group_start=group_end=Ending_Handle=0x%x\n", Ending_Handle);
                    return true;
                }
                else if(att_handle < Ending_Handle){
                    group_end[0] = Ending_Handle;
                    att_handle++;
                    for(; att_handle <= Ending_Handle; att_handle++) {
                        if(att_data_base[att_handle].type == Attribute_Group_Type) {
                            group_end[0] = att_handle - 1;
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
uint8_t att_db_attribute_find_by_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > att_attribute_cur_max_handle ? att_attribute_cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && Attribute_Handle) {
        uint16_t att_handle = Starting_Handle;

        DBG_IPRINTF("att_handle=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Type=0x%x\n", att_handle, Starting_Handle, Ending_Handle, Attribute_Type);
        for(; att_handle <= Ending_Handle; att_handle++) {
            if(att_data_base[att_handle].type == Attribute_Type) {
                Attribute_Handle[0] = att_handle;
                DBG_IPRINTF("found attribute: att_handle=0x%x\n", att_handle);
                return true;
            }
        }
    }
    DBG_WPRINTF("att_db_attribute_find_by_type: fialed!!!\n");
    return false;
}

// find for only one.
uint8_t att_db_attribute_find(uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > att_attribute_cur_max_handle ? att_attribute_cur_max_handle : Ending_Handle;
    if(Starting_Handle && Ending_Handle && (Ending_Handle >= Starting_Handle) && Attribute_Handle) {
        if(Starting_Handle >= Ending_Handle) {
            Attribute_Handle[0] = Starting_Handle;
            return true;
        }
    }
    DBG_WPRINTF("att_db_attribute_find_by_type: fialed!!!\n");
    return false;
}
