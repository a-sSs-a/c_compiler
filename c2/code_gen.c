#include <stdio.h>
#include <stdlib.h>

#include "code_gen.h"
#include "ir_gen.h"
#include "parse.h"

#include "arena.h"
#include "string.h"
#include "dynamic_array.h"


static void print_char_n(char c, int n) 
{
    for (int i = 0; i < n; ++i) {
        putchar(c);
    }
}

void print_operand(Assembly_Node_Operand *operand) 
{
    if (operand->type == ASSEMBLY_NODE_TYPE_OPERAND_INT) {
        printf("%d", operand->int_value);
    }else if (operand->type == ASSEMBLY_NODE_TYPE_OPERAND_STACK) {
        printf("stack ");
        str_print(operand->identifier);
    }else if (operand->type == ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX) {
        printf("eax");
    }else if (operand->type == ASSEMBLY_NODE_TYPE_OPERAND_REG_R10) {
        printf("r10");
    }else {assert(0 && "print operand invalid assembly_node");}
}

void print_assembly_nodes_pad(Assembly_Node *nodes, int start_padding, int padding_increment) 
{
    if (!nodes)
        return;
    for (int i =0; i < get_array_count(nodes); ++i) {
        print_char_n(' ', start_padding);
        if (nodes[i].type == ASSEMBLY_NODE_TYPE_FUNCTION) {
            printf("Function ");
            str_print(nodes[i].function.name);
            printf(" {\n");
            print_assembly_nodes_pad(nodes[i].function.instructions, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
            printf("}\n");

        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_PROGRAM) {
            printf("Program {\n");
            print_assembly_nodes_pad(nodes[i].program.functions, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
            printf("}\n");

        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_ALLOCATE_STACK) {
            printf("alloc stack(");
            print_operand(&nodes[i].stack.operand);
            printf(")\n");
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV) {
            printf("mov (");
            print_operand(&nodes[i].mov.src);
            printf(", ");
            print_operand(&nodes[i].mov.dest);
            printf(")\n");

        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_BITWISE) {
            printf("unary bitwise ~ (");
            print_operand(&nodes[i].unary.operand);
            printf(")\n");
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_NEGATE) {
            printf("unary negate -(");
            print_operand(&nodes[i].unary.operand);
            printf(")\n");
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_RET) {
            printf("ret \n");
        } else {
            printf("code gen uknown print\n");
            exit(-1);
        }
    }
}

void print_assembly_nodes(Assembly_Node *nodes)
{
    int start_padding = 0;
    int padding_increment = 4;
    print_assembly_nodes_pad(nodes, start_padding, padding_increment);
}

Assembly_Node_Operand process_ir_operand(Arena *arena,IR_Node_Operand *operand)
{
    Assembly_Node_Operand rv = {0};
    if (operand->type == IR_NODE_OPERAND_INT) {
        rv.type = ASSEMBLY_NODE_TYPE_OPERAND_INT;
        rv.int_value =  operand->int_value;
        rv.identifier = str_join_cstr_str(arena, "$", str_create_from_int(arena, rv.int_value));
    }else if (operand->type == IR_NODE_OPERAND_VAR) {
        rv.type = ASSEMBLY_NODE_TYPE_OPERAND_STACK;
        rv.int_value = (operand->int_value + 1) * -4;
        rv.identifier = str_join_str_cstr(arena, str_create_from_int(arena, rv.int_value), "(%rbp)");
    }else {
        assert(0 && "ir operand unknown in code gen");
    }
    return rv;

}

static void process_mov(Arena *arena, Assembly_Node **instructions, Assembly_Node mov)
{
    if (mov.mov.dest.type == ASSEMBLY_NODE_TYPE_OPERAND_STACK &&
            mov.mov.src.type == ASSEMBLY_NODE_TYPE_OPERAND_STACK) {
        Assembly_Node mov_1 = {0};
        mov_1.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV;
        mov_1.mov.src = mov.mov.src;
        mov_1.mov.dest.type = ASSEMBLY_NODE_TYPE_OPERAND_REG_R10;
        mov_1.mov.dest.identifier = str_create_from_cstr(arena, "%r10d");
        Assembly_Node mov_2 = {0};
        mov_2.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV;
        mov_2.mov.src.type = ASSEMBLY_NODE_TYPE_OPERAND_REG_R10;
        mov_2.mov.src.identifier = str_create_from_cstr(arena, "%r10d");
        mov_2.mov.dest = mov.mov.dest;
        array_append(instructions, mov_1);
        array_append(instructions, mov_2);

    }else {
            array_append(instructions, mov);
    }
}

static void search_instruction(Arena *arena, Assembly_Node **instructions, IR_Node *ir_instructions) 
{
    int ir_instruction_count = get_array_count(ir_instructions) ;
    for (int i = 0; i < ir_instruction_count; ++i) {
        IR_Node *instruction = &ir_instructions[i];
        if (instruction->type == IR_NODE_INSTRUCTION_RETURN ){
            IR_Node_Operand *operand = &instruction->instruction.return_operand;

            Assembly_Node mov = {0};
            mov.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV;
            mov.mov.src = process_ir_operand(arena, operand);

            mov.mov.dest.type = ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX;
            mov.mov.dest.identifier = str_create_from_cstr(arena, "\%eax");
            array_append(instructions, mov);

            Assembly_Node ret = {0};
            ret.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_RET;
            array_append(instructions, ret);

        }else if (instruction->type == IR_NODE_INSTRUCTION_UNARY_NEGATE 
                || instruction->type == IR_NODE_INSTRUCTION_UNARY_BITWISE) {
            IR_Node_Operand *ir_src  = &instruction->instruction.unary.src;
            IR_Node_Operand *ir_dest = &instruction->instruction.unary.dest;
            Assembly_Node mov = {0};
            mov.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV;
            mov.mov.src = process_ir_operand(arena, ir_src);
            mov.mov.dest = process_ir_operand(arena, ir_dest);
            Assembly_Node unary = {0};
            if (instruction->type == IR_NODE_INSTRUCTION_UNARY_NEGATE )
                unary.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_NEGATE;
            else if (instruction->type == IR_NODE_INSTRUCTION_UNARY_BITWISE )
                unary.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_UNARY_BITWISE;
            unary.unary.operand = mov.mov.dest;
            process_mov(arena, instructions, mov);
            array_append(instructions, unary);
        }else{
            printf("code gen uknown ir statement type \n");
            exit(-1);
        }

    }
}

static void search_function(Arena *arena, Assembly_Node **functions, IR_Node *ir_function) 
{
    if (ir_function->type != IR_NODE_FUNCTION) {
        printf("code gen expected ir type function\n");
        exit(-1);
    }

    Assembly_Node function = {0};
    function.type = ASSEMBLY_NODE_TYPE_FUNCTION;
    function.function.name = str_clone(arena, ir_function->function.name);
    Assembly_Node stack = {0};
    stack.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_ALLOCATE_STACK;
    stack.stack.operand.type = ASSEMBLY_NODE_TYPE_OPERAND_INT;
    stack.stack.operand.int_value = ir_function->function.stack_size * 4;
    stack.stack.operand.identifier = str_create_from_int(arena, stack.stack.operand.int_value);
    array_append(&function.function.instructions, stack);
    search_instruction(arena, &function.function.instructions, ir_function->function.instructions);
    array_append(functions, function);
}


Assembly_Node * create_code_gen(Arena *arena, IR_Node *ir_node) 
{
    Assembly_Node program = {0};
    program.type = ASSEMBLY_NODE_TYPE_PROGRAM;
    if (ir_node->type != IR_NODE_PROGRAM) {
        printf("Code gen expected ir program type\n");
        exit(-1);
    }
    int ir_function_count = get_array_count(ir_node->program.functions);
    for (int i = 0; i < ir_function_count; ++i) {
        search_function(arena, &program.program.functions, &ir_node->program.functions[i]);
    }

    Assembly_Node *rv = 0;
    array_append(&rv, program);
    return rv;
}
