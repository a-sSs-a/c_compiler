#ifndef _STRING_H_
#define _STRING_H_

#define SV_FMT "%.*s"
#define SV_ARG(x) x.count,x.data

typedef struct {
    char *data;
    int count;
}String_View;


void        free_sv(String_View *sv) ;
String_View sv_create(char *raw) ;
String_View sv_clone(String_View sv) ;
String_View sv_chop_type(String_View *sv, int (*istype)(int c)) ;
String_View sv_chop_delim(String_View *sv, char c) ;
void        sv_chop_left(String_View *sv, int n) ;
void        chop_right(String_View *sv,int n) ;
void        sv_trim(String_View *sv) ;
String_View sv_read_file_raw(char *path);
String_View sv_read_file(String_View sv);
void        sv_print(String_View sv);
String_View sv_join(String_View s1, String_View s2);
String_View sv_join_raw (String_View s1, char *s2);
String_View sv_join_raw_sv(char *raw, String_View s1);
char*       sv_create_raw(String_View sv) ;
String_View sv_create_from_raw(char *raw) ;
int         sv_strcmp_raw(String_View sv , char *s);
String_View sv_create_from_int(int x);

#endif // _STRING_H_

