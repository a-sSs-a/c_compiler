gcc -g -Wall -Wno-unused-variable -fsanitize=address main.c arena.c ir_gen.c parse.c  lex.c code_gen.c code_emmission.c string.c  -o a  && ./a
echo "b"
