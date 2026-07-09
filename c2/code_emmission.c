#include <stdio.h>
#include <stdlib.h>
#include "dynamic_array.h"
#include "code_gen.h"


void emmit_instructions(Arena *arena, String *output , Assembly_Node *node)
{
    int instruction_count = get_array_count(node);
    str_append_cstr(arena, output, "    pushq %rbp\n");
    str_append_cstr(arena, output, "    movq %rsp, %rbp\n");
    for (int i = 0; i < instruction_count; ++i) {
        Assembly_Node *instruction = &node[i];
        if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV) {
            str_append_cstr(arena, output, "    movl ");
            str_append_str(arena, output, instruction->mov.src.identifier);
            str_append_cstr(arena, output, " , ");
            str_append_str(arena, output, instruction->mov.dest.identifier);
            str_append_cstr(arena, output, "\n");
        }else if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_NEGATE) {
            str_append_cstr(arena, output, "    negl ");
            str_append_str(arena, output, instruction->unary.operand.identifier);
            str_append_cstr(arena, output, "\n");

        }else if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_BITWISE) {
            str_append_cstr(arena, output, "    notl ");
            str_append_str(arena, output, instruction->unary.operand.identifier);
            str_append_cstr(arena, output, "\n");
        }else if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_ALLOCATE_STACK) {
            str_append_cstr(arena, output, "    subq $");
            str_append_int(arena,  output,  instruction->stack.operand.int_value );
            str_append_cstr(arena, output, " , %rsp\n");
        }else if (instruction->type == ASSEMBLY_NODE_TYPE_INSTRUCTION_RET) {
            str_append_cstr(arena, output, "    movq %rbp, %rsp\n");
            str_append_cstr(arena, output, "    popq %rbp\n");
            str_append_cstr(arena, output, "    ret\n");
        } else{
            printf("unknown emission print\n");
            exit(-1);
        }
    }
}

void emmit_function(Arena *arena, String *output, Assembly_Node *node)
{
    if (node->type != ASSEMBLY_NODE_TYPE_FUNCTION) {
        printf("code emiission expected function\n");
        exit(-1);
    }
    str_append_cstr(arena, output, "    .global ");
    str_append_str(arena, output, node->function.name);
    str_append_cstr(arena, output, "\n");
    str_append_str(arena, output, node->function.name);
    str_append_cstr(arena, output, ":\n");
    emmit_instructions(arena, output, node->function.instructions);
     str_append_cstr(arena, output, ".section .note.GNU-stack,\"\",@progbits\n");
}



String emmit_program(Arena *arena, Assembly_Node *node)
{
    if (node->type != ASSEMBLY_NODE_TYPE_PROGRAM) {
        printf("emmit error expected assembly node program\n");
        exit(-1);
    }
    String output = {0};
    int function_count = get_array_count(node->program.functions);
    for (int i = 0; i < function_count; ++i) {
        Assembly_Node *function = &node->program.functions[i];
        emmit_function(arena , &output, function);
    }
    return output;
}

void emmit_code(Arena *arena, Assembly_Node *node, String path)
{
    String output =  emmit_program(arena, node);
    printf("\nCode emission\n");
    str_print(output);

    char *cstr_path = str_convert_to_cstr(arena, path);
    FILE *file = fopen(cstr_path, "wb");
    fwrite(output.data, 1, output.size, file);
    fclose(file);
}
