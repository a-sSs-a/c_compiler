#ifndef _IR_GEN_H_
#define _IR_GEN_H_
#include "tdf.h"
#include "parse.h"
#include "string.h"
#include "arena.h"


enum(IR_Node_Type) {
    IR_NODE_PROGRAM,
    IR_NODE_FUNCTION,

    IR_NODE_INSTRUCTION_RETURN,
    IR_NODE_INSTRUCTION_UNARY_NEGATE,
    IR_NODE_INSTRUCTION_UNARY_BITWISE,

    IR_NODE_OPERAND_INT,
    IR_NODE_OPERAND_VAR,
};

struct(IR_Node_Operand) {
    IR_Node_Type type;
    String identifier;
    int int_value;
};

struct(IR_Node) {
    IR_Node_Type type;

    union {
        struct {
            IR_Node *functions;
        }program;
        struct {
            String name;
            String return_value_name;
            IR_Node *instructions;
            int stack_size;
        }function;

        struct {
            union {
                struct {
                    IR_Node_Operand src;
                    IR_Node_Operand dest;
                }unary;
                IR_Node_Operand return_operand;
            };
            

        }instruction;
    };
};

IR_Node * create_ir_nodes(Arena *arena, Parse_Node *parse_program);
void print_ir_nodes(IR_Node *node);

#endif // _IR_GEN_H_

