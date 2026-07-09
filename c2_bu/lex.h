#ifndef _LEX_H_
#define _LEX_H_

#include "tdf.h"
#include "string.h"


typedef enum Token_Type Token_Type;
enum Token_Type {
    TOKEN_TYPE_ERROR,

    TOKEN_TYPE_DECREMENT,
    TOKEN_TYPE_BITWISE,
    TOKEN_TYPE_NEGATE,

    TOKEN_TYPE_NUMBER,
    TOKEN_TYPE_IDENTIFIER,
    TOKEN_TYPE_OPEN_BRACKET,
    TOKEN_TYPE_CLOSE_BRACKET,
    TOKEN_TYPE_OPEN_PAREN,
    TOKEN_TYPE_CLOSE_PAREN,
    TOKEN_TYPE_SEMICOLON,
};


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

