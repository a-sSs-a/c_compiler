#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "lex.h"
#include "dynamic_array.h"
#include "string.h"

void print_tokens(Token *tokens) {
    printf("\nTokens Print\n");
    int array_count = get_array_count(tokens);
    for (int i = 0; i < array_count ; ++i) {
        if (tokens[i].type == TOKEN_TYPE_IDENTIFIER) {
            printf("Identifier "SV_FMT "\n", SV_ARG(tokens[i].identifier));
        } else if (tokens[i].type == TOKEN_TYPE_NUMBER) {
            printf("Number "SV_FMT "\n", SV_ARG(tokens[i].identifier));
        } else if (tokens[i].type == TOKEN_TYPE_OPEN_PAREN) {
            printf("Open Paren (\n");
        } else if (tokens[i].type == TOKEN_TYPE_CLOSE_PAREN) {
            printf("Close Paren )\n");
        } else if (tokens[i].type == TOKEN_TYPE_OPEN_BRACKET) {
            printf("Open Bracket {\n");
        } else if (tokens[i].type == TOKEN_TYPE_CLOSE_BRACKET) {
            printf("Close Bracket }\n");
        } else if (tokens[i].type == TOKEN_TYPE_SEMICOLON) {
            printf("Semicolon ;\n");
        } else if (tokens[i].type == TOKEN_TYPE_DECREMENT) {
            printf("Decrement --\n");
        } else if (tokens[i].type == TOKEN_TYPE_NEGATE) {
            printf("Negate -\n");
        } else if (tokens[i].type == TOKEN_TYPE_BITWISE) {
            printf("Bitwise ~\n");
        }else {
            printf("Uknown print token\n");
            exit(-1);
        }
    }
}

static int peek_char(String_View *line, int index, char c) {
    if (index >= line->count)
        return 0;
    return (line->data[index] == c);
}


Token * lex_program(String_View path) 
{
    Token * tokens = 0;
    String_View program = sv_read_file(path);
    if (!program.data){
        printf("could not open "SV_FMT"\n",SV_ARG(program));
        exit(-1);
    }
    sv_print(program);
    int col = 0;
    int row = 0;

    for (int i = 0; i < program.count; ++i) {
        if (program.data[i] == ' ' ){
        }else if (program.data[i] == '\t') {
        } else if (program.data[i] == '\n') {
            row +=1;
            col = 0;
        } else if (isalpha(program.data[i])) {
            Token token  = {0};
            token.type = TOKEN_TYPE_IDENTIFIER;
            String_View identifier = {0};
            identifier.count  = 1;
            identifier.data = &program.data[i];

            for (; identifier.count + i < program.count; ++identifier.count) {
                if (!isalnum(program.data[i + identifier.count])) {
                    break;
                }
            }

            token.identifier = identifier;
            token.col = col;
            token.row = row;
            i   += token.identifier.count -1;
            col += token.identifier.count;
            array_append(&tokens, token);
        } else if (isdigit(program.data[i])) {
            Token token = {0};
            token.type = TOKEN_TYPE_NUMBER;
            String_View identifier = {0};
            identifier.count  = 1;
            identifier.data = &program.data[i];

            for (; identifier.count + i < program.count; ++identifier.count) {
                if (!isdigit(program.data[i + identifier.count])) {
                    if (isalpha(program.data[i + identifier.count])) {
                        printf("alnum cannot be next to number\n");
                        exit(-1);
                    }
                    break;
                }
            }
            token.identifier = identifier;
            token.col  = col;
            token.row = row;

            printf(SV_FMT, SV_ARG(identifier));
            i += token.identifier.count -1;
            col += token.identifier.count;
            token.constant = atoi(sv_create_raw(token.identifier));
            array_append(&tokens, token);
        }else if (program.data[i] == '/') {
            if (peek_char(&program, i + 1, '/')) {
                while (i < program.count && !peek_char(&program, i + 1, '\n')) {
                    i +=1;
                }
            }else if (peek_char(&program, i +1, '*')) {
                while(1) {
                    i+=1;
                    if (i == program.count) {
                        printf("/* comment unterminated\n");
                        exit(-1);
                    }
                    if (peek_char(&program, i, '*')) {
                        if (peek_char(&program, i + 1, '/')) {
                            break;
                        }
                    }

                }
            }
        }else if (program.data[i] == '~') {
            Token token = {0};
            token.type = TOKEN_TYPE_BITWISE;
            array_append(&tokens, token);
        }else if (program.data[i] == '-') {
            Token token = {0};
            if (peek_char(&program, i + 1, '-')) {
                token.type = TOKEN_TYPE_DECREMENT;
            }else {
                token.type = TOKEN_TYPE_NEGATE;
            }
            array_append(&tokens, token);
        }else if (program.data[i] == '(') {
            Token token = {0};
            token.type = TOKEN_TYPE_OPEN_PAREN;
            array_append(&tokens, token);
        }else if (program.data[i] == ')') {

            Token token = {0};
            token.type = TOKEN_TYPE_CLOSE_PAREN;
            array_append(&tokens, token);

        }else if (program.data[i] == '{') {
            Token token = {0};
            token.type = TOKEN_TYPE_OPEN_BRACKET;
            array_append(&tokens, token);
        }else if (program.data[i] == '}') {

            Token token = {0};
            token.type = TOKEN_TYPE_CLOSE_BRACKET;
            array_append(&tokens, token);
        }else if (program.data[i] == ';') {
            Token token = {0};
            token.type = TOKEN_TYPE_SEMICOLON;
            array_append(&tokens, token);
        }else  {
            printf("Unhandled unknown token\n");
            exit(-1);
        }


        col += 1;
    }

    return tokens;

}
