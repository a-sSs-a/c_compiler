#include <stdio.h>

#include "lex.h"
#include "parse.h"
#include "dynamic_array.h"
#include "string.h"


void print_char_n(char c, int n) 
{
    for (int i =0 ; i < n; ++i) 
        putchar(c);
}


void print_parse_nodes_2(Parse_Node *node, int start_padding, int padding_increment) 
{
    if (!node)
        return;
    int node_count = get_array_count(node);
    if (node->type == PARSE_TYPE_ERROR) {
        printf("parse error type\n");
        exit(-1);
    }else if (node->type == PARSE_TYPE_PROGRAM) {
        printf("Program {\n");
        int function_count = get_array_count(node->program.functions);
        for (int i = 0; i < function_count; ++i) {
            print_parse_nodes_2(&node->program.functions[i], start_padding + padding_increment, padding_increment);
        }
        printf("}\n");
    }else if (node->type == PARSE_TYPE_FUNCTION) {
        print_char_n(' ', start_padding);
        //printf("FN rv:" SV_FMT " name:"SV_FMT" {\n", SV_ARG(node->function.return_value_name), SV_ARG(node->function.name));
        printf("FN rv: ");
        str_print(node->function.return_value_name);
        printf(" name:");
        str_print(node->function.name);
        printf("{\n");
        int statement_count = get_array_count(node->function.statements);
        for (int i = 0; i  < statement_count; ++i) {
            print_parse_nodes_2(&node->function.statements[i], start_padding + padding_increment, padding_increment);
        }
        print_char_n(' ', start_padding);
        printf("}\n");
    }else if (node->type == PARSE_TYPE_STATEMENT_RETURN)      {
        print_char_n(' ', start_padding);
        printf("Statement: Return \n");
        print_parse_nodes_2(node->statement.expression, start_padding + padding_increment, padding_increment);
    }else if (node->type == PARSE_TYPE_EXPRESSION_OPERAND) {
        print_char_n(' ', start_padding);
        printf("Expression Operand: ");
        if (node->expression.operand.type == PARSE_TYPE_OPERAND_INT) 
            printf("Int %d \n", node->expression.operand.int_value);
        else {
            printf("unknown parse operand print\n");
            exit(-1);
        }

    }else if (node->type == PARSE_TYPE_EXPRESSION_UNOP_NEGATE) {
        print_char_n(' ', start_padding);
        printf("Unop Negate -(\n");
        print_parse_nodes_2(node->expression.next, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
        printf(" )\n ");
    }else if (node->type == PARSE_TYPE_EXPRESSION_UNOP_BITWISE) {
        print_char_n(' ', start_padding);
        printf("Unop Bitwise ~(\n ");
        print_parse_nodes_2(node->expression.next, start_padding + padding_increment, padding_increment);
        print_char_n(' ', start_padding);
        printf(" )\n ");
    }else {
        printf("unknown parse  print\n");
        exit(-1);
    }

}


void print_parse_nodes(Parse_Node *nodes)
{
    printf("\nParse Nodes\n");
    int padding_increment = 4;
    int start_padding = 0;
    print_parse_nodes_2(nodes, start_padding, padding_increment);
}

int peek_token(Token *tokens, int token_index, Token_Type type) 
{
    if (get_array_count(tokens) <= token_index)
        return 0;
    return (tokens[token_index].type == type);
}


void parse_expression(Parse_Node **expression_root, Token *tokens, int *token_index) 
{
    if (peek_token(tokens, *token_index, TOKEN_TYPE_NUMBER)) {
        Parse_Node expression = {0};
        expression.type = PARSE_TYPE_EXPRESSION_OPERAND;
        expression.expression.operand.type = PARSE_TYPE_OPERAND_INT;
        expression.expression.operand.int_value = tokens[*token_index].constant;
        expression.expression.operand.identifier = tokens[*token_index].identifier;
        array_append(expression_root, expression);
        (*token_index)++;

    }else if (peek_token(tokens, *token_index, TOKEN_TYPE_NEGATE)) {

        Parse_Node expression = {0};
        expression.type = PARSE_TYPE_EXPRESSION_UNOP_NEGATE;
        (*token_index)++;
        parse_expression(&(expression.expression.next), tokens, token_index);
        array_append(expression_root, expression);
    }else if (peek_token(tokens, *token_index, TOKEN_TYPE_BITWISE)) {
        Parse_Node expression = {0};
        expression.type = PARSE_TYPE_EXPRESSION_UNOP_BITWISE;
        (*token_index)++;
        parse_expression(&(expression.expression.next), tokens, token_index);
        array_append(expression_root, expression);
    }else if (peek_token(tokens, *token_index, TOKEN_TYPE_OPEN_PAREN)) {
        (*token_index)++;
        parse_expression(expression_root, tokens, token_index);
        if (!peek_token(tokens, *token_index, TOKEN_TYPE_CLOSE_PAREN)) {
            printf("expected exp number type\n");
            exit(-1);
        }
        (*token_index)++;
    }else {
        printf("expected exp number type\n");
        exit(-1);
    }
}


void parse_statement(Parse_Node **statements, Token *tokens, int *token_index) 
{
    if (!peek_token(tokens, *token_index, TOKEN_TYPE_IDENTIFIER)) {
        printf("expected statement return type\n");
        exit(-1);
    }
    if (!str_strcmp_cstr(tokens[*token_index].identifier, "return")) {
        printf("statement non return\n");
        exit(-1);
    }

    Parse_Node return_statement = {0};
    return_statement.type = PARSE_TYPE_STATEMENT_RETURN;
    (*token_index)++;

    parse_expression(&return_statement.statement.expression, tokens, token_index);

    if (!peek_token(tokens, *token_index, TOKEN_TYPE_SEMICOLON)) {
        printf("expected statement end ; type\n");
        exit(-1);
    }
    (*token_index)++;
    array_append(statements, return_statement);

    return ;
}

void parse_function(Arena *arena, Parse_Node **functions, Token *tokens, int *token_index) 
{
    if (!peek_token(tokens, *token_index, TOKEN_TYPE_IDENTIFIER)) {
        printf("expected function return type\n");
        exit(-1);
    }
    Parse_Node function  = {0};
    function.type = PARSE_TYPE_FUNCTION;
    function.function.return_value_name = str_clone(arena, tokens[*token_index].identifier);
    ++(*token_index);

    if (!peek_token(tokens, *token_index, TOKEN_TYPE_IDENTIFIER)) {
        printf( "expected function return type\n");
        exit(-1);
    }
    function.function.name = str_clone(arena, tokens[*token_index].identifier);
    ++(*token_index);

    if (!peek_token(tokens, *token_index, TOKEN_TYPE_OPEN_PAREN)) {
        printf("expected function ( \n");
        exit(-1);
    }
    ++(*token_index);

    if (peek_token(tokens, *token_index, TOKEN_TYPE_IDENTIFIER)) {
        if (!str_strcmp_cstr(tokens[*token_index].identifier, "void")) {
            printf("Function arg non void\n");
            exit(-1);
        }
        ++(*token_index);
    }


    if (!peek_token(tokens, *token_index, TOKEN_TYPE_CLOSE_PAREN)) {
        printf("expected function ( \n");
        exit(-1);
    }
    ++(*token_index);

    if (!peek_token(tokens, *token_index, TOKEN_TYPE_OPEN_BRACKET)) {
        printf("expected function ( \n");
        exit(-1);
    }
    ++(*token_index);

    parse_statement(&function.function.statements, tokens, token_index);

    if (!peek_token(tokens, *token_index, TOKEN_TYPE_CLOSE_BRACKET)) {
        printf("expected function } \n");
        exit(-1);
    }
    ++(*token_index);
    array_append(functions, function);

    return ;
}

Parse_Node * parse_program(Arena *arena, Token *tokens) 
{
    Parse_Node program = {0};
    program.type = PARSE_TYPE_PROGRAM;
    int token_index = 0;
    parse_function(arena, &program.program.functions, tokens, &token_index);
    int total_tokens = get_array_count(tokens);
    if (total_tokens != token_index) {
        printf("Not all tokens parsed\n");
        exit(-1);
    }

    Parse_Node *rv =0;
    array_append(&rv, program);
    return rv;
}

Parse_Node *parse_tokens(Arena *arena, Token *tokens) 
{
    return parse_program(arena, tokens);
}
