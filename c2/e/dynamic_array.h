#ifndef _DYNAMIC_ARRAY_H_
#define _DYNAMIC_ARRAY_H_

#define ARRAY_CAPACITY_DEFAULT 8

#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>


typedef struct {
    void *data;
    int count;
    int capacity;
}Array_Header;

#define get_array_header_padding(array) ( ((sizeof(Array_Header) % sizeof((array)[0])) == 0) ? (0) : (sizeof(array[0]) - (sizeof(Array_Header) % sizeof(array[0]))))
#define get_array_count(array) ((Array_Header*)((uint8_t*)((array))  - (sizeof(Array_Header) +( get_array_header_padding((array))))))->count\

#define create_array(array, cap)\
    do {\
        Array_Header header = {0};\
        header.capacity = cap ;\
        int item_size =  sizeof((*array)[0]);\
        int header_space = sizeof(Array_Header);\
        int header_modulo_item = header_space % item_size;\
        if (header_modulo_item) header_space += (item_size - header_modulo_item);\
        int array_size = header.capacity * item_size;\
        header.data = malloc(array_size + header_space);\
        if (!header.data) assert(1 && "create array malloc fail");\
        memset(header.data, 0, array_size + header_space);\
        memcpy(header.data, &header, header_space);\
        (*array) = (void*)((uint8_t*)header.data + header_space);\
    } while (0);


#define array_append(array, item)\
    do {\
        if ((*array) == 0) {\
            create_array(array, ARRAY_CAPACITY_DEFAULT);\
        }\
        int item_size = sizeof((*array)[0]);\
        int header_space = sizeof(Array_Header);\
        int header_modulo_item = header_space % item_size;\
        if (header_modulo_item) header_space += (item_size - header_modulo_item);\
        Array_Header *header = (void*)((uint8_t*)((*array))  - header_space);\
        if (header->count == header->capacity) {\
            header->capacity *= 2;\
            int new_size =  header->capacity * sizeof((*array)[0]) + header_space;\
            header->data = realloc(header->data, new_size);\
            if (!header->data) assert(1 && "array realloc fail\n");\
            (*array) = (void*)((uint8_t*)header->data + header_space);\
            header = (void*)((uint8_t*)((*array))  - header_space);\
        }\
        (*array)[header->count] = item;\
        header->count += 1;\
    }while(0);


#endif // _DYNAMIC_ARRAY_H_
