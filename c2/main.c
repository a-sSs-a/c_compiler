#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>

#include "ir_gen.h"
#include "parse.h"
#include "lex.h"
#include "code_gen.h"
#include "code_emmission.h"

#include "arena.h"
#include "string.h"
#include "tdf.h"




int main(int argc, char**argv) 
{
    arena_init();
    Arena *arena = arena_alloc();

    String input_name;
    if (argc == 1) {
        input_name = str_create_from_cstr(arena, "input.c");
    } else {
        input_name = str_create_from_cstr(arena, argv[1]);
    }

    String input_dir = {0};
    String_View input_filename = {0};
    for (String_View sv_iter= sv_from_str(input_name); sv_iter.count > 0;) {
        input_filename = sv_chop_delim(&sv_iter, '/');
        if (sv_iter.count) {
            str_append_sv(arena, &input_dir, input_filename);
            str_append_cstr(arena,&input_dir, "/");
        }
    }
    String_View input_filename_head  = sv_chop_delim(&input_filename, '.');
    String output_name = {0};
    str_append_sv(arena, &output_name, input_filename_head);
    str_append_cstr(arena, &output_name, ".s");
    String full_output_path  = str_join_str_str(arena, input_dir, output_name);
    str_print(full_output_path);

    Token *tokens = lex_program(arena, input_name);
    print_tokens(tokens);
    Parse_Node *parse_nodes = parse_tokens(arena, tokens);
    print_parse_nodes(parse_nodes);
    IR_Node *ir_nodes = create_ir_nodes(arena, parse_nodes);
    print_ir_nodes(ir_nodes);
    Assembly_Node *assembly_nodes = create_code_gen(arena, ir_nodes);
    printf("\nCode gen\n");
    print_assembly_nodes(assembly_nodes);


    emmit_code(arena, assembly_nodes, full_output_path);
    arena_deinit();
    arena_release(arena);
    return (0);
}
