#include <stdio.h>
#include <stdlib.h>
#include "code_gen.h"
#include "parse.h"
#include "string_view.h"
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
        printf("%d", operand->value);
    }else if (operand->type == ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX) {
        printf("eax");
    }else {assert(0 && "print operand invalid assembly_node");}
}

void print_assembly_nodes_pad(Assembly_Node *nodes, int start_padding, int padding_increment) 
{
    if (!nodes)
        return;
    for (int i =0; i < get_array_count(nodes); ++i) {
        print_char_n(' ', start_padding);
        if (nodes[i].type == ASSEMBLY_NODE_TYPE_FUNCTION) {
            printf("FN "SV_FMT"{\n", SV_ARG(nodes[i].function.name));
            print_assembly_nodes_pad(nodes[i].function.instructions, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
            printf("}\n");

        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_PROGRAM) {
            printf("Program {\n");
            print_assembly_nodes_pad(nodes[i].program.functions, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
            printf("}\n");

        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV) {
            printf("mov ");
            print_operand(&nodes[i].mov.src);
            printf(", ");
            print_operand(&nodes[i].mov.dest);
            printf("\n");
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_INSTRUCTION_RET) {
            printf("ret \n");
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_OPERAND_INT) {
            //printf("Operand Int %d{\n", nodes[i].operand_int);
        } else if (nodes[i].type == ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX) {
            //printf("Operand Reg eax {\n");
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


static void search_instruction(Assembly_Node **instructions, Parse_Node *parse_statements) 
{
    int parse_statements_count = get_array_count(parse_statements) ;
    for (int i = 0; i < parse_statements_count; ++i) {
        Parse_Node *statement = &parse_statements[i];
        if (statement->type == PARSE_TYPE_STATEMENT_RETURN) {
            Parse_Node *parse_expression = statement->statement.expression;
            if (parse_expression->expression.operand.type != PARSE_TYPE_OPERAND_INT) {

                printf("code gen return not operand int\n");
                exit(-1);
            }
            Assembly_Node mov = {0};
            mov.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_MOV;
            mov.mov.src.type = ASSEMBLY_NODE_TYPE_OPERAND_INT;
            mov.mov.src.value = parse_expression->expression.operand.int_value;;
            mov.mov.src.identifier = sv_join_raw_sv("$",parse_expression->expression.operand.identifier);
            mov.mov.dest.type = ASSEMBLY_NODE_TYPE_OPERAND_REG_EAX;
            mov.mov.dest.identifier = sv_create_from_raw("\%eax");
            array_append(instructions, mov);

            Assembly_Node ret = {0};
            ret.type = ASSEMBLY_NODE_TYPE_INSTRUCTION_RET;
            array_append(instructions, ret);
        }else {
            printf("code gen uknown parse statement type \n");
            exit(-1);
        }

    }
}

static void search_function(Assembly_Node **functions, Parse_Node *parse_function) 
{
    if (parse_function->type != PARSE_TYPE_FUNCTION) {
        printf("code gen expected parse type function\n");
        exit(-1);
    }
    //assert(get_array_count(parse_function->children) >= 3);
    //Parse_Node *parse_return         = &parse_function->children[0];
    //Parse_Node *parse_name           = &parse_function->children[1];
    //Parse_Node *parse_statement_root = &get_array_tail(parse_function->children);

    Assembly_Node function = {0};
    function.type = ASSEMBLY_NODE_TYPE_FUNCTION;
    function.function.name = sv_clone(parse_function->function.name);
    search_instruction(&function.function.instructions, parse_function->function.statements);
    array_append(functions, function);
}


Assembly_Node * create_code_gen(Parse_Node *parse_node) 
{
    Assembly_Node program = {0};
    program.type = ASSEMBLY_NODE_TYPE_PROGRAM;
    if (parse_node->type != PARSE_TYPE_PROGRAM) {
        printf("Code gen expected parse program type\n");
        exit(-1);
    }
    int parse_function_count = get_array_count(parse_node->program.functions);
    for (int i = 0; i < parse_function_count; ++i) {
        search_function(&program.program.functions, &parse_node->program.functions[i]);
    }

    Assembly_Node *rv = 0;
    array_append(&rv, program);
    return rv;
}
