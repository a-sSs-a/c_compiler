#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <ctype.h>
#include "string.h"

typedef struct {
    size_t capacity;
    size_t size;
    char *data;
}String;

#define STRING_DEFAULT_CAPACITY 16


int sv_strcmp_raw(String_View  sv, char *s)
{
    int slen = strlen(s);
    if (sv.count != slen)
        return 0;
    for (int i = 0; i < slen; ++i) {
        if (sv.data[i] != s[i])
            return 0;
    }
    return 1;
}

void sv_print(String_View sv)
{
    for (int i = 0; i < sv.count; ++i)
        putchar(sv.data[i]);
}

String_View sv_read_file(String_View sv)
{
    char *path = sv_create_raw(sv);
    String_View rv = sv_read_file_raw(path);
    free(path);
    return rv;
}

String_View sv_read_file_raw(char *path)
{
    String_View rv = {0};
    FILE *file = fopen(path, "rb");
    if (!file)
        return rv;

    fseek(file, 0, SEEK_END);
    int size = ftell(file);
    fseek(file, 0, SEEK_SET);
    rv.data = malloc(size);
    rv.count = size;
    fread(rv.data, 1, size, file);
    fclose(file);
    return rv;
}

void sv_free(String_View *sv) 
{
    if (sv->data)
        free(sv->data);
    sv->data = 0;
    sv->count =0;
}

String_View sv_create_from_int(int x)
{
    int buff_size = 32;
    char buff[32] ;
    snprintf(buff, buff_size, "%d", x);
    return sv_create_from_raw(buff);
}


String_View sv_create_from_raw(char *raw) 
{
    String_View rv = {0};
    rv.count =strlen(raw) ;
    rv.data = malloc(rv.count);
    memcpy(rv.data, raw, rv.count);
    return rv;
}

char* sv_create_raw(String_View sv) 
{
    char *rv = malloc(sv.count + 1);
    memcpy(rv, sv.data, sv.count);
    rv[sv.count] = 0;
    return rv;
}

String_View sv_clone(String_View sv) 
{
    String_View rv  = {0};
    rv.count = sv.count;
    rv.data = malloc(rv.count);
    memcpy(rv.data, sv.data, rv.count);
    return rv;
}



void sv_chop_left(String_View *sv, int n)
{
    if (n > sv->count) 
        n = sv->count;
    sv->count -= n;
    sv->data += n;
}

void sv_chop_right(String_View *sv, int n)
{

    if (n > sv->count) 
        n = sv->count;
    sv->count -= n;
}

String_View sv_chop_delim(String_View *sv, char c) 
{
    int rv_count = 0;
    for (int i = 0; i < sv->count; ++i) {
        if (sv->data[i] == c) {
            break;
        }
        ++rv_count;
    }

    if (rv_count < sv->count) {
        String_View rv = {.count = rv_count, .data= sv->data};
        sv->data = sv->data + rv_count + 1;
        sv->count -= rv_count + 1;
        return rv;
    }
    String_View rv = *sv;
    sv_chop_left(sv, sv->count);
    return rv;
}


String_View sv_chop_type(String_View *sv, int (*istype)(int c)) 
{
    int rv_count = 0;
    for (int i = 0; i < sv->count; ++i) {
        if (istype(sv->data[i] )) {
            break;
        }
        ++rv_count;
    }

    if (rv_count < sv->count) {
        String_View rv = {.count = rv_count, .data= sv->data};
        sv->data = sv->data + rv_count + 1;
        sv->count -= rv_count + 1;
        return rv;
    }
    String_View rv = *sv;
    sv_chop_left(sv, sv->count);
    return rv;

}

void sv_trim_left(String_View *sv) 
{
    for (int i = 0; i < sv->count; ++i) {
        if (!isspace(sv->data[i] )) {
            sv->data +=i;
            sv->count -= i;
            return;
        }
    }
    sv_chop_left(sv, sv->count);
}

void sv_trim_right(String_View *sv) 
{

    for (int i = sv->count -1; i >= 0; --i) {
        if (!isspace(sv->data[i] )) {
            sv->count -= sv->count - i + 1;
            return;
        }
    }
    sv_chop_right(sv, sv->count);
}

String_View sv_join(String_View s1, String_View s2)
{
    int rv_size = s1.count + s2.count;
    String_View rv = {.count = rv_size, .data = malloc(rv_size)};
    memcpy(rv.data, s1.data  , s1.count);
    memcpy(&rv.data[s1.count], s2.data, s2.count);
    return rv;
}

String_View sv_join_raw_sv(char *raw, String_View s1)
{
    int raw_count = strlen(raw);
    int rv_size = s1.count + raw_count;
    String_View rv = {.count = rv_size, .data = malloc(rv_size)};
    memcpy(rv.data, raw, raw_count);
    memcpy(&rv.data[raw_count], s1.data  , s1.count);
    return rv;
}

String_View sv_join_raw (String_View s1, char *raw)
{
    int raw_count = strlen(raw);
    int rv_size = s1.count + raw_count;
    String_View rv = {.count = rv_size, .data = malloc(rv_size)};
    memcpy(rv.data, s1.data  , s1.count);
    memcpy(&rv.data[s1.count], raw, raw_count);
    return rv;
}

void sv_trim(String_View *sv) 
{
    sv_trim_left(sv);
    sv_trim_right(sv);
}


void str_resize_capacity(String *s1, size_t cap)
{
    s1->data = realloc(s1->data, cap);
    assert(s1->data);
    memset(s1->data + s1->size, 0, cap - s1->size);
    s1->capacity = cap;
}

void str_append_str(String *s1, String *s2)
{
    int total_size = s1->size + s2->size;
    if (total_size > s1->capacity) {
        size_t cap = total_size * 2;
        str_resize_capacity(s1, cap);
    }
    memcpy(s1->data + s1->size,  s2->data, s2->size);
}

String str_join_cstr(String *s1, char *s2)
{
    int s2_size = strlen(s2);
    int size_total = s1->size + s2_size;

    int cap = STRING_DEFAULT_CAPACITY;
    if (size_total > STRING_DEFAULT_CAPACITY) {
        cap = size_total * 2;
    }
    String rv  = {
        .capacity = cap,
        .size = size_total,
        .data = malloc(cap),
    };

    memcpy(rv.data, s1->data, s1->size);
    memcpy(rv.data + s1->size, s2, s2_size);
    memset(rv.data + rv.size, 0, cap - rv.size);
    return rv;
}

String str_join_cstr_str(char *s1, String *s2) 
{
    int s1_size = strlen(s1);
    int size_total = s1_size + s2->size;

    int cap = STRING_DEFAULT_CAPACITY;
    if (size_total > STRING_DEFAULT_CAPACITY) {
        cap = size_total * 2;
    }
    String rv  = {
        .capacity = cap,
        .size = size_total,
        .data = malloc(cap),
    };

    memcpy(rv.data, s1, s1_size);
    memcpy(rv.data + s1_size, s2->data, s2->size);
    memset(rv.data + rv.size, 0, cap - rv.size);
    return rv;
}

String str_join_str(String *s1, String *s2) 
{
    int size_total = s1->size + s2->size;

    int cap = STRING_DEFAULT_CAPACITY;
    if (size_total > STRING_DEFAULT_CAPACITY) {
        cap = size_total * 2;
    }
    String rv  = {
        .capacity = cap,
        .size = size_total,
        .data = malloc(cap),
    };

    memcpy(rv.data, s1->data, s1->size);
    memcpy(rv.data + s1->size, s2->data, s2->size);
    memset(rv.data + rv.size, 0, cap - rv.size);
    return rv;
}

String str_create_from_cstr_size(char *s, int size) 
{
    int s_len = strlen(s);
    int cap = STRING_DEFAULT_CAPACITY;
    if (s_len > STRING_DEFAULT_CAPACITY) {
        cap = s_len * 2;
    }
    String rv = {.capacity = cap,
                 .size = 0,
                 .data = malloc(cap)};
    memset(rv.data, 0, cap);
    return rv;
}

String str_create_from_cstr(char *s) 
{
    int s_len = strlen(s);
    int cap = STRING_DEFAULT_CAPACITY;
    if (s_len > STRING_DEFAULT_CAPACITY) {
        cap = s_len * 2;
    }
    String rv = {.capacity = cap,
                 .size = 0,
                 .data = malloc(cap)};
    memset(rv.data, 0, cap);
    return rv;
}

