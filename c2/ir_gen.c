#include <stdio.h>
#include "parse.h"
#include "ir_gen.h"
#include "string.h"
#include "dynamic_array.h"



char * var_name       = "var.";
int    var_name_index = 0;

void print_n_char(int x, char c)
{
    for (int i = 0; i < x; ++i) 
        putchar(c);
}

void print_ir_operand(IR_Node_Operand *operand) 
{
    if (operand->type == IR_NODE_OPERAND_INT) {
        printf("Int:%d ",operand->int_value);
    } else if (operand->type == IR_NODE_OPERAND_VAR) {
        printf("Var: ");
        str_print(operand->identifier);
    }else {
        assert(0 &&"unknown print operand");
    }
}

void print_ir_nodes_pad(IR_Node *node, int start_pad, int pad_increment)
{
    if (node->type == IR_NODE_PROGRAM) {
        print_n_char(start_pad, ' ');
        printf("ir Program {\n");
        int function_count = get_array_count(node->program.functions);
        for (int i = 0; i < function_count; ++i) {
            print_ir_nodes_pad(&node->program.functions[i], start_pad + pad_increment, pad_increment);
        }
        printf("}\n");
    } else if (node->type == IR_NODE_FUNCTION){
        print_n_char(start_pad, ' ');
        //printf(SV_FMT" "SV_FMT"{\n", SV_ARG(node->function.return_value_name),SV_ARG(node->function.name));
        str_print(node->function.return_value_name);
        printf(" ");
        str_print(node->function.name);
        printf("{\n");
        int instruction_count = get_array_count(node->function.instructions);
        for (int i = 0; i < instruction_count; ++i) {
            print_ir_nodes_pad(&node->function.instructions[i], start_pad + pad_increment, pad_increment);
        }
        print_n_char(start_pad, ' ');
        printf("}\n");
    } else if (node->type == IR_NODE_INSTRUCTION_RETURN) {
        print_n_char(start_pad, ' ');
        printf("Return(");
        print_ir_operand(&node->instruction.return_operand);
        printf(")\n");
    } else if (node->type == IR_NODE_INSTRUCTION_UNARY_NEGATE) {
        print_n_char(start_pad, ' ');
        printf("Unary negate - (");
        print_ir_operand(&node->instruction.unary.src);
        printf(",");
        print_ir_operand(&node->instruction.unary.dest);
        printf(")\n");
    } else if (node->type == IR_NODE_INSTRUCTION_UNARY_BITWISE) {
        print_n_char(start_pad, ' ');
        printf("Unary bitwise ~ (");
        print_ir_operand(&node->instruction.unary.src);
        printf(",");
        print_ir_operand(&node->instruction.unary.dest);
        printf(")\n");
    } else if (node->type == IR_NODE_OPERAND_INT) {
    } else if (node->type == IR_NODE_OPERAND_VAR) {
    }else {
    assert(0 && "unknown ir node print");
    }

}

void print_ir_nodes(IR_Node *node)
{
    int padding_increment = 4;
    int start_pad = 0;
    print_ir_nodes_pad(node, start_pad, padding_increment);
}

IR_Node_Operand create_ir_instructions(Arena *arena, IR_Node **ir_instructions, Parse_Node *parse_expression)
{
    IR_Node ir_node ={0};
    if (parse_expression->type == PARSE_TYPE_EXPRESSION_UNOP_NEGATE 
            || parse_expression->type == PARSE_TYPE_EXPRESSION_UNOP_BITWISE) {

        if (parse_expression->type == PARSE_TYPE_EXPRESSION_UNOP_NEGATE )
            ir_node.type = IR_NODE_INSTRUCTION_UNARY_NEGATE;
        else if (parse_expression->type == PARSE_TYPE_EXPRESSION_UNOP_BITWISE) 
            ir_node.type = IR_NODE_INSTRUCTION_UNARY_BITWISE;
        IR_Node_Operand src = create_ir_instructions(arena, ir_instructions, parse_expression->expression.next);
        IR_Node_Operand dest = {0};
        dest.type =IR_NODE_OPERAND_VAR; 
        dest.int_value = var_name_index;
        dest.identifier = str_create_from_cstr(arena, var_name);
        str_append_int(arena, &dest.identifier, var_name_index);
        var_name_index += 1;
        ir_node.instruction.unary.src = src;
        ir_node.instruction.unary.dest = dest;
        array_append(ir_instructions, ir_node);
        return dest;
    }else if (parse_expression->type == PARSE_TYPE_EXPRESSION_OPERAND) {
        IR_Node_Operand operand = {0};
        if (parse_expression->expression.operand.type == PARSE_TYPE_OPERAND_INT) {
            operand.type = IR_NODE_OPERAND_INT;
            operand.int_value = parse_expression->expression.operand.int_value;
            operand.identifier = str_create_from_int(arena, operand.int_value);
            return operand;
        }else {
        assert(0 && "ir operand fail");
        }

    }else {
        assert(0 && "ir instruction fail");
    }


}

void create_ir_functions(Arena *arena, IR_Node **ir_functions, Parse_Node *parse_function)
{
    IR_Node ir_function  = {0};
    ir_function.type = IR_NODE_FUNCTION;
    ir_function.function.name = str_clone(arena, parse_function->function.name);
    ir_function.function.return_value_name = str_clone(arena, parse_function->function.return_value_name);
    ir_function.function.name = str_clone(arena, parse_function->function.name);

    Parse_Node *parse_statement = parse_function->function.statements;
    assert (parse_statement->type == PARSE_TYPE_STATEMENT_RETURN);
    Parse_Node *parse_expression = parse_statement->statement.expression;
    IR_Node return_instruction = {0};
    return_instruction.type = IR_NODE_INSTRUCTION_RETURN;
    IR_Node_Operand return_operand = create_ir_instructions(arena, &ir_function.function.instructions, parse_expression);
    return_instruction.instruction.return_operand = return_operand;

    array_append(&ir_function.function.instructions, return_instruction);

    array_append(ir_functions, ir_function);
}

IR_Node * create_ir_nodes(Arena *arena, Parse_Node *parse_program)
{
    IR_Node ir_program = {0};
    ir_program.type = IR_NODE_PROGRAM;
    assert(parse_program->type == PARSE_TYPE_PROGRAM);
    for (int i = 0; i < get_array_count(parse_program->program.functions); ++i) {
        create_ir_functions(arena, &ir_program.program.functions, &parse_program->program.functions[i]);
        ir_program.program.functions[i].function.stack_size = var_name_index;
        var_name_index = 0;
    }
    IR_Node *rv = 0;
    array_append(&rv, ir_program);
    return rv;
}
