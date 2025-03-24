#ifndef _UUID_UI_H
#define _UUID_UI_H

typedef uint16_t uuid16_t; 
typedef uint8_t uuid128_t[16]; 

typedef enum uuid_type_e {
    UUID_TYPE_16BIT,
    UUID_TYPE_128BIT,
} uuid_type_t;

typedef union uuid_u {
    uuid16_t uuid16;
    uuid128_t uuid128_t;
} uuid_t;

#endif  // _UUID_UI_H