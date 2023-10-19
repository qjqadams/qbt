#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "att_common.h"

#define MAX_NUM_ATT_ATTRIBUTE  (256)

static att_attribute_t att_data_base[MAX_NUM_ATT_ATTRIBUTE] = {0};
static uint16_t att_db_attribute_num = 0;

uint16_t att_db_attribute_add(uuid16_t type, uint8_t permissions, attribute_value_access_t *access)
{
    uint16_t ret = 0;

    if((att_db_attribute_num < MAX_NUM_ATT_ATTRIBUTE)
        || ((access->access_mode == ATT_ACCESS_MODE_DIRECTLY) 
        && (access->u.directly.len > sizeof(access->u.directly.value)))) {
        att_data_base[att_db_attribute_num].type = type;
        att_data_base[att_db_attribute_num].permissions = permissions;
        memcpy(&att_data_base[att_db_attribute_num].access, access, sizeof(att_data_base[att_db_attribute_num].access));
        ret = ++att_db_attribute_num;
        return ret;
    }
    DBG_ASSERT(ret);
    return ret;
}

uint16_t att_db_attribute_value_read(uint16_t handle, uint16_t offset, uint16_t len, uint8_t *value)
{
    uint16_t ret = 0;
    if(handle && (handle <= att_db_attribute_num)) {
        attribute_value_access_t *access = NULL;

        handle--;
        access = &att_data_base[handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            if(offset < access->u.directly.len) {
                ret = (offset + len) > access->u.directly.len ? (access->u.directly.len - offset) : len;
                memcpy(value, access->u.directly.value + offset, ret);
            }
            else {
                DBG_WPRINTF("offset=0x%x < access->u.directly.len=0x%x\n", offset, access->u.directly.len);
            }
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            if(offset < access->u.by_addr.len) {
                ret = (offset + len) > access->u.by_addr.len ? (access->u.by_addr.len - offset) : len;
                memcpy(value, access->u.by_addr.addr + offset, ret);
            }
            else {
                DBG_WPRINTF("offset=0x%x < access->u.by_addr.len=0x%x\n", offset, access->u.by_addr.len);
            }
        }
        else {
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_READ_VALUE, offset, len, value, access->u.by_cb.param);
        }
    }
    if(!ret) {
        DBG_WPRINTF("ret=0x%x handle=0x%x att_db_attribute_num=0x%x\n", ret, handle, att_db_attribute_num);
    }
    return ret;
}

uint16_t att_db_attribute_value_write(uint16_t handle, uint16_t offset, uint16_t len, uint8_t *value)
{
    uint16_t ret = 0;

    if(handle && (handle <= att_db_attribute_num)) {
        attribute_value_access_t *access = NULL;

        handle--;
        access = &att_data_base[handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            if(offset < access->u.directly.len) {
                ret = (offset + len) > access->u.directly.len ? (access->u.directly.len - offset) : len;
                memcpy(access->u.directly.value + offset, value, ret);
            }
            else {
                DBG_WPRINTF("offset=0x%x < access->u.directly.len=0x%x\n", offset, access->u.directly.len);
            }
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            if(offset < access->u.by_addr.len) {
                ret = (offset + len) > access->u.by_addr.len ? (access->u.by_addr.len - offset) : len;
                memcpy(access->u.by_addr.addr + offset, value, ret);
            }
            else {
                DBG_WPRINTF("offset=0x%x < access->u.by_addr.len=0x%x\n", offset, access->u.by_addr.len);
            }
        }
        else {
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_WRITE_VALUE, offset, len, value, access->u.by_cb.param);
        }
    }
    if(!ret) {
        DBG_WPRINTF("ret=0x%x handle=0x%x att_db_attribute_num=0x%x\n", ret, handle, att_db_attribute_num);
    }
    return ret;
}

uint16_t att_db_attribute_value_len_read(uint16_t handle)
{
    uint16_t ret = 0;

    if(handle && (handle <= att_db_attribute_num)) {
        attribute_value_access_t *access = NULL;

        handle--;
        access = &att_data_base[handle].access;
        if(access->access_mode == ATT_ACCESS_MODE_DIRECTLY) {
            ret = access->u.directly.len;
        }
        else if(access->access_mode == ATT_ACCESS_MODE_BY_ADDR) {
            ret = access->u.by_addr.len;
        }
        else {
            ret = access->u.by_cb.cb(ATT_ACCESS_TYPE_READ_VALUE_LEN, 0, 0, NULL, access->u.by_cb.param);
        }
    }
    if(!ret) {
        DBG_WPRINTF("ret=0x%x handle=0x%x att_db_attribute_num=0x%x\n", ret, handle, att_db_attribute_num);
    }
    return ret;
}


uint8_t att_db_attribute_permissions_get(uint16_t handle)
{
    if(handle && (handle <= att_db_attribute_num)) {
        handle--;
        return att_data_base[handle].permissions;
    }
    DBG_EPRINTF("att_db_attribute_permissions_get: fialed!!!");
    return 0;
}

uuid16_t att_db_attribute_type_get(uint16_t handle)
{
    if(handle && (handle <= att_db_attribute_num)) {
        handle--;
        return att_data_base[handle].type;
    }
    DBG_EPRINTF("att_db_attribute_type_get: fialed!!!");
    return 0;
}

// find for only one corresponding group.
uint8_t att_db_attribute_find_by_group_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end)
{
    Ending_Handle = Ending_Handle > att_db_attribute_num ? att_db_attribute_num : Ending_Handle;
    if(Starting_Handle && Ending_Handle && Attribute_Group_Type && group_start && group_end) {
        // handle 
        uint16_t idx = Starting_Handle - 1;

        DBG_IPRINTF("idx=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Group_Type=0x%x\n", idx, Starting_Handle, Ending_Handle, Attribute_Group_Type);
        for(; idx < Ending_Handle; idx++) {
            if(att_data_base[idx].type == Attribute_Group_Type) {
                group_start[0] = ++idx;
                DBG_IPRINTF("loop end: idx=0x%x\n", idx);
                break;
            }
        }
        if(idx != Ending_Handle) {
            // found a group
            DBG_IPRINTF("found a group, group_start=0x%x idx=0x%x\n", group_start[0], idx);
            for(; idx < Ending_Handle; idx++) {
                if(att_data_base[idx].type == Attribute_Group_Type) {
                    group_end[0] = idx;
                    break;
                }
            }
            if(idx == Ending_Handle) {
                group_end[0] = idx;
            }
            DBG_IPRINTF("found group end, group_end=0x%x idx=0x%x\n", group_end[0], idx);
            return true;
        }
        else {
            return false;
        }
    }
    DBG_EPRINTF("att_db_attribute_find_by_group_type: fialed!!!");
    return false;
}

// find for only one corresponding attribute type.
uint8_t att_db_attribute_find_by_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > att_db_attribute_num ? att_db_attribute_num : Ending_Handle;
    if(Starting_Handle && Ending_Handle && Attribute_Type && Attribute_Handle) {
        uint16_t idx = Starting_Handle - 1;

        DBG_IPRINTF("idx=0x%x Starting_Handle=0x%x Ending_Handle=0x%x Attribute_Type=0x%x\n", idx, Starting_Handle, Ending_Handle, Attribute_Type);
        for(; idx < Ending_Handle; idx++) {
            if(att_data_base[idx].type == Attribute_Type) {
                Attribute_Handle[0] = ++idx;
                DBG_IPRINTF("found attribute: idx=0x%x\n", idx);
                return true;
            }
        }
        DBG_IPRINTF("not found attribute\n");
        return false;
    }
    DBG_EPRINTF("att_db_attribute_find_by_type: fialed!!!");
    return false;
}

// find for only one.
uint8_t att_db_attribute_find(uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle)
{
    Ending_Handle = Ending_Handle > att_db_attribute_num ? att_db_attribute_num : Ending_Handle;
    if(Starting_Handle && Ending_Handle && Attribute_Handle) {
        if(Starting_Handle >= Ending_Handle) {
            Attribute_Handle[0] = Starting_Handle;
            return true;
        }
        else {
            DBG_IPRINTF("not found attribute\n");
            return false;
        }
    }
    DBG_EPRINTF("att_db_attribute_find_by_type: fialed!!!");
    return false;
}
