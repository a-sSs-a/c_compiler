#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "string_view.h"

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



void sv_sv_chop_left(String_View *sv, int n)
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
    sv_sv_chop_left(sv, sv->count);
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
    sv_sv_chop_left(sv, sv->count);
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
    sv_sv_chop_left(sv, sv->count);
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
