#ifndef _LEX_H_
#define _LEX_H_

#include "string_view.h"


typedef enum {
    TOKEN_TYPE_ERROR,
    TOKEN_TYPE_NUMBER,
    TOKEN_TYPE_IDENTIFIER,
    TOKEN_TYPE_OPEN_BRACKET,
    TOKEN_TYPE_CLOSE_BRACKET,
    TOKEN_TYPE_OPEN_PAREN,
    TOKEN_TYPE_CLOSE_PAREN,
    TOKEN_TYPE_SEMICOLON,
}Token_Type;


typedef struct {
    int col;
    int row;
    Token_Type type;
    String_View identifier;
    String_View line;
    int constant;
}Token;

Token * lex_program(String_View path);
void print_tokens(Token *tokens) ;


#endif // _LEX_H_

