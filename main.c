#include <stdio.h>
#include <stdlib.h>

#include "buffer.c"
#include "states.c"
#include "tokens.c"

#define BUFFER_SIZE 256

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Incorrect number of parameters. Usage:\n./main <fileName>\n");
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        printf("An error occurred while trying to open the file.\n");
        return 2;
    }

    Buffer *buffer = allocate_buffer(BUFFER_SIZE);

    int i = 0;
    char c = get_next_char(file, buffer);
    Lexeme *lexeme = allocate_lexeme();
    HashMap *keywords_map = create_keywords_table();
    HashMap *tokens_map = create_tokens_table();
    StateMachine *lexer_state_machine = create_state_machine("states.txt", tokens_map);
    if (lexer_state_machine == NULL) {
        return 3;
    }

    while (c != EOF) {
        while (c != EOF && !state_machine_is_accepting(lexer_state_machine)) {
            Transition *transition = get_state_machine_transition(lexer_state_machine, c);

            if (transition->store == 1) {
                lexeme->text[i] = c;
                i++;
            }
            if (transition->advance == 1) {
                c = get_next_char(file, buffer);
            }

            lexer_state_machine->current_state_id = transition->next_state_id;
        }

        if (state_machine_is_accepting(lexer_state_machine)) {
            lexeme->text[i] = '\0';
            lexeme->line = buffer->line;
            Token current_token = get_current_token(lexer_state_machine);

            if (current_token == ERROR) {
                printf("An error occurred while parsing the lexeme. Token: %d\n", current_token);
                lexeme->token = current_token;
                print_lexeme(lexeme);
                return 4;
            }
            if (current_token == ID) {
                int keyword;
                if (hash_map_get(keywords_map, lexeme->text, &keyword)) {
                    lexeme->token = keyword;
                }
                else {
                    lexeme->token = ID;
                }
            }
            else {
                lexeme->token = current_token;
            }

            print_lexeme(lexeme);

            i = 0;
            current_token = -1;
            lexer_state_machine->current_state_id = 0;
        }
    }

    deallocate_lexeme(lexeme);
    deallocate_buffer(buffer);
    deallocate_state_machine(lexer_state_machine);
    deallocate_hash_map(keywords_map);
    deallocate_hash_map(tokens_map);

    fclose(file);

    return 0;
}