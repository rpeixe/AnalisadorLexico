#include <stdio.h>
#include <stdlib.h>

#include "state_machine.h"
#include "scanner.h"

int main(int argc, char *argv[]) {
    FILE *file = NULL;
    int scanner_verbose = 0;
    
    int i;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            switch (argv[i][1]) {
                case 'l':
                case 'L':
                    scanner_verbose = 1;
                break;

                default:
                    fprintf(stderr, "Flag nao reconhecida: -%c.\n", argv[i][1]);
                    exit(1);
                break;
            }
        } 
        else {
            if (file != NULL) {
                fprintf(stderr, "Parametros incorretos. Uso:\n%s <fileName> [-l]\n", argv[0]);
                exit(1);
            }

            file = fopen(argv[i], "r");
            if (file == NULL) {
                fprintf(stderr, "Ocorreu um erro na abertura do arquivo.\n");
                exit(1);
            }
        }
    }

    if (file == NULL) {
        fprintf(stderr, "Parametros incorretos. Uso:\n%s <fileName> [-l]\n", argv[0]);
        exit(1);
    }

    Buffer *buffer = allocate_buffer();
    HashMap *keywords_map = create_keywords_table();
    HashMap *tokens_map = create_tokens_table();
    StateMachine *scanner_state_machine = create_state_machine("states.txt", tokens_map);
    Token *token;

    while ((token = get_token(file, buffer, scanner_state_machine, keywords_map)) != NULL) {
        if (scanner_verbose) {
            print_token(token);
        }
        deallocate_token(token);
    }

    deallocate_buffer(buffer);
    deallocate_state_machine(scanner_state_machine);
    deallocate_hash_map(keywords_map);
    deallocate_hash_map(tokens_map);

    fclose(file);

    return 0;
}
