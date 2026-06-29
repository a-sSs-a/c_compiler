#define ARRAY_CAPACITY_DEFAULT 8

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>


typedef struct {
    void *data;
    int count;
    int capacity;
}Array_Header;


void create_array(int ** array, int cap) {
    do {
        Array_Header header = {0};
        header.capacity = cap ;
        int array_size = header.capacity  * sizeof((*array)[0]);
        header.data = malloc(array_size + sizeof(Array_Header));
        memcpy(header.data, &header, sizeof(Array_Header));
        (*array) = (void*)((uint8_t*)header.data + sizeof(Array_Header));
    } while (0);
}


void array_append(int **array, int item) {
do {
    if ((*array) == 0) {
        create_array(array, ARRAY_CAPACITY_DEFAULT);
    }
    Array_Header *header = (void*)((uint8_t*)((*array))  - sizeof(Array_Header));
    if (header->count == header->capacity) {
        header->capacity *= 2;
        int new_size =  header->capacity * sizeof((*array)[0]) + sizeof(Array_Header);
        header->data = realloc(header->data, new_size);
        (*array) = (void*)((uint8_t*)header->data + sizeof(Array_Header));
        header = (void*)((uint8_t*)((*array))  - sizeof(Array_Header));
    }
    (*array)[header->count] = item;
    header->count += 1;
}while(0);
}


int main() {
    int x = 32;
    int y  = 7;
    int padding = x % y;
    x += padding;
    printf("%d\n", x % y);
    //4

    printf("%d\n", y % x);
    //7

}
