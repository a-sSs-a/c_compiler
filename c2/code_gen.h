#ifndef _CODE_GEN_H_
#define _CODE_GEN_H_

#include "ir_gen.h"
#include "string.h"
#include "arena.h"

enum( Assembly_Node_Type) {
    ASSEMBLY_NODE_TYPE_ERROR,
    ASSEMBLY_NODE_TYPE_PROGRAM,
    ASSEMBLY_NODE_TYPE_FUNCTION,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_NEGATE,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_BITWISE,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_RET,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_ALLOCATE_STACK,

    ASSEMBLY_NODE_TYPE_OPERAND_INT,
    ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX,
    ASSEMBLY_NODE_TYPE_OPERAND_STACK,
    ASSEMBLY_NODE_TYPE_OPERAND_REG_AX,
    ASSEMBLY_NODE_TYPE_OPERAND_REG_R10 ,
};

struct(Assembly_Node_Operand) {
    Assembly_Node_Type type;
    String identifier;
    int int_value;
};


struct(Assembly_Node) {
    Assembly_Node_Type type;
    union {
        struct {
            Assembly_Node *functions;
        }program;

        struct {
            String return_value;
            String name;
            Assembly_Node *instructions;
        }function;

        struct {
            Assembly_Node_Operand src ;
            Assembly_Node_Operand dest;
        }mov;

        struct {
            Assembly_Node_Operand operand ;
        }unary;

        struct {
            Assembly_Node_Operand operand ;
        }stack;


    };
};



Assembly_Node * create_code_gen(Arena *arena, IR_Node *ir_node) ;
void print_assembly_nodes(Assembly_Node *nodes);
void print_assembly_nodes_pad(Assembly_Node *nodes, int start_padding, int padding_increment);
#endif // _CODE_GEN_H_

