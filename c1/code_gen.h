#ifndef _CODE_GEN_H_
#define _CODE_GEN_H_

#include "parse.h"
#include "string_view.h"

typedef enum {
    ASSEMBLY_NODE_TYPE_ERROR,
    ASSEMBLY_NODE_TYPE_PROGRAM,
    ASSEMBLY_NODE_TYPE_FUNCTION,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV,
    ASSEMBLY_NODE_TYPE_INSTRUCTION_RET,
    ASSEMBLY_NODE_TYPE_OPERAND_INT,
    ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX,
}Assembly_Node_Type;

struct Assembly_Node_Operand {
    Assembly_Node_Type type;
    String_View identifier;
    int value;
};
typedef struct Assembly_Node_Operand Assembly_Node_Operand;


typedef struct Assembly_Node Assembly_Node;
struct Assembly_Node {
    Assembly_Node_Type type;
    union {
        struct {
            Assembly_Node *functions;
        }program;

        struct {
            String_View return_value;
            String_View name;
            Assembly_Node *instructions;
        }function;

        struct {
            Assembly_Node_Operand src ;
            Assembly_Node_Operand dest;
        }mov;


    };
};



Assembly_Node * create_code_gen(Parse_Node *parse_node) ;
void print_assembly_nodes(Assembly_Node *nodes);
void print_assembly_nodes_pad(Assembly_Node *nodes, int start_padding, int padding_increment);
#endif // _CODE_GEN_H_

