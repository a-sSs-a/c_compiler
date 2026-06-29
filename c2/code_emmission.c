#include <stdio.h>
#include <stdlib.h>
#include "dynamic_array.h"
#include "code_gen.h"


void emmit_instructions(String_View *output , Assembly_Node *node)
{
    int instruction_count = get_array_count(node);
    for (int i = 0; i < instruction_count; ++i) {
        Assembly_Node *instruction = &node[i];
        if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV) {
            *output = sv_join_raw(*output, "    movl ");
            *output = sv_join(*output, instruction->mov.src.identifier);
            *output = sv_join_raw(*output, " , ");
            *output = sv_join(*output, instruction->mov.dest.identifier);
            *output = sv_join_raw(*output, "\n");
        }else if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_RET) {
            *output = sv_join_raw(*output, "    ret\n");
        } else{
            printf("unknown emission print\n");
            exit(-1);
        }
    }
}

void emmit_function(String_View *output, Assembly_Node *node)
{
    if (node->type != ASSEMBLY_NODE_TYPE_FUNCTION) {
        printf("code emiission expected function\n");
        exit(-1);
    }
    *output = sv_join_raw(*output, "    .global ");
    *output = sv_join(*output, node->function.name);
    *output = sv_join_raw(*output, "\n");
    *output = sv_join(*output, node->function.name);
    *output = sv_join_raw(*output, ":\n");
    emmit_instructions(output, node->function.instructions);
    *output = sv_join_raw(*output, ".section .note.GNU-stack,\"\",@progbits\n");
}



String_View emmit_program(Assembly_Node *node)
{
    if (node->type != ASSEMBLY_NODE_TYPE_PROGRAM) {
        printf("emmit error expected assembly node program\n");
        exit(-1);
    }
    String_View output = {0};
    int function_count = get_array_count(node->program.functions);
    for (int i = 0; i < function_count; ++i) {
        Assembly_Node *function = &node->program.functions[i];
        emmit_function(&output, function);
    }
    return output;
}

void emmit_code(Assembly_Node *node, String_View path)
{
    String_View output =  emmit_program(node);
    printf("\nCode emission\n");
    printf("\n"SV_FMT, SV_ARG(output));
    FILE *file = fopen(sv_create_raw(path), "wb");
    fwrite(output.data, 1, output.count, file);
    fclose(file);
}
