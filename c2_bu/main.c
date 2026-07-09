#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>

#include "arena.h"
#include "ir_gen.h"
#include "parse.h"
#include "lex.h"
#include "code_gen.h"
#include "code_emmission.h"

#include "string.h"
#include "tdf.h"



struct(Foo) 
{
    u8 c[4096];
};

int main(int argc, char**argv) 
{

    String_View input_name;
    if (argc == 1) {
        input_name = sv_create_from_raw("input.c");
    } else {
        input_name = sv_create_from_raw(argv[1]);
    }

    String_View input_dir= {0};
    String_View input_filename= {0};
    for (String_View sv_iter= input_name; sv_iter.count > 0;) {
        input_filename = sv_chop_delim(&sv_iter, '/');
        if (sv_iter.count) {
            String_View slash       = sv_create_from_raw("/");
            String_View head_slash  = sv_join(input_filename, slash);
            input_dir               = sv_join(input_dir, head_slash);
        }
    }
    String_View input_filename_head  = sv_chop_delim(&input_filename, '.');
    String_View output_name          = sv_join_raw(input_filename_head, ".s");
    String_View full_output_path     = sv_join(input_dir, output_name);
    printf(SV_FMT"\n", SV_ARG(full_output_path));

    Token *tokens = lex_program(input_name);
    print_tokens(tokens);
    Parse_Node *parse_nodes = parse_tokens(tokens);
    print_parse_nodes(parse_nodes);
    IR_Node *ir_nodes = create_ir_nodes(parse_nodes);
    print_ir_nodes(ir_nodes);
    Assembly_Node *assembly_nodes = create_code_gen(ir_nodes);
    printf("\nCode gen\n");
    print_assembly_nodes(assembly_nodes);


    emmit_code(assembly_nodes, full_output_path);
    return (0);
}
