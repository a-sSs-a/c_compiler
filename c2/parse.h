#ifndef _PARSE_H_
#define _PARSE_H_

#include "string.h"
#include "lex.h"
#include "arena.h"

enum(Parse_Type) {
    PARSE_TYPE_ERROR,
    PARSE_TYPE_PROGRAM,
    PARSE_TYPE_FUNCTION,

    PARSE_TYPE_STATEMENT_RETURN,
    PARSE_TYPE_EXPRESSION_OPERAND,
    PARSE_TYPE_EXPRESSION_UNOP_NEGATE,
    PARSE_TYPE_EXPRESSION_UNOP_BITWISE,

    PARSE_TYPE_OPERAND_INT,
};




struct(Parse_Node) {
    Parse_Type type;
    union {
        struct {
            Parse_Node *functions;
        }program;

        struct {
            String name;
            String return_value_name;
            Parse_Node *statements;
        }function;

        struct {
            Parse_Node *expression;
        }statement;

        struct {
            union {
                struct {
                    Parse_Node *left;
                    Parse_Node *right;
                };
                Parse_Node *next;
            };
            struct {
                Parse_Type type;
                String identifier;
                union {
                    int int_value;
                };
            }operand;
        }expression;

    };
};

Parse_Node *parse_tokens(Arena *arena, Token *tokens) ;
void print_parse_nodes(Parse_Node *nodes);
#endif // _PARSE_H_

