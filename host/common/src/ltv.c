#include <string.h>
#include "ltv_common.h"


// L = sizeof(Data Type) + sizeof(Data)
uint8_t ltv_complete_local_name_build(uint8_t *in, uint8_t *name, uint8_t name_len)
{
    shortened_local_name_format_t *shortened_local_name = NULL;

    in[0] = name_len + sizeof(in[1]);
    in[1] = COMON_DATA_TYPE_COMPLETE_LOCAL_NAME;
    shortened_local_name = (shortened_local_name_format_t *)&in[2];
    memcpy(shortened_local_name, name, name_len);
    return 1/*sizeof(L)*/ + in[0];
}

uint8_t ltv_flags_build(uint8_t *in, uint8_t Flags)
{
    in[0] = sizeof(flags_format_t) + sizeof(in[1]);
    in[1] = COMON_DATA_TYPE_FLAGS;
    in[2] = Flags;
    return 1/*sizeof(L)*/ + in[0];
}

uint8_t *ltv_find(uint8_t *in, uint8_t len, uint8_t data_type)
{
    uint8_t i = 0;

    for(i=0; i<len;) {
        if(in[i+1] == data_type) {
            return &in[i];
        }
        i += 1/*sizeof(L)*/ + in[i];
    }
    return NULL;
}