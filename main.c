#include <stdio.h>
#include <stdlib.h>

#include "state_machine.h"
#include "scanner.h"
#include "parser.h"

extern Token *g_current_token;

FILE *g_source_file = NULL;
int g_scanner_verbose = 0;
int g_parser_verbose = 0;

int main(int argc, char *argv[]) {
    int i;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            switch (argv[i][1]) {
                case 'l':
                case 'L':
                    g_scanner_verbose = 1;
                break;

                case 'p':
                case 'P':
                    g_parser_verbose = 1;
                break;

                default:
                    fprintf(stderr, "Flag nao reconhecida: -%c.\n", argv[i][1]);
                    exit(1);
                break;
            }
        } 
        else {
            if (g_source_file != NULL) {
                fprintf(stderr, "Parametros incorretos. Uso:\n%s <fileName> [-l]\n", argv[0]);
                exit(1);
            }

            g_source_file = fopen(argv[i], "r");
            if (g_source_file == NULL) {
                fprintf(stderr, "Ocorreu um erro na abertura do arquivo.\n");
                exit(1);
            }
        }
    }

    if (g_source_file == NULL) {
        fprintf(stderr, "Parametros incorretos. Uso:\n%s <fileName> [-l]\n", argv[0]);
        exit(1);
    }

    setup_scanner();

    ASTNode *ast = parse_program();

    if (g_parser_verbose) {
        print_ast(ast, 0, 0);
    }

    /*while (g_current_token) {
        if (g_scanner_verbose) {
            print_token(g_current_token);
        }
        get_next_token();
    }*/

    teardown_scanner();
    fclose(g_source_file);

    return 0;
}
