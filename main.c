#include <stdio.h>
#include <stdlib.h>

#include "funcs.c"
#include "states.c"
#include "keywords.c"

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
    StateMachine *lexer_state_machine = create_lexer_state_machine();
    HashMap *keywords_map = create_keywords_table();
    Token current_token = -1;

    while (c != EOF) {
        while (c != EOF && !state_machine_is_accepting(lexer_state_machine)) {
            Transition transition = get_state_machine_transition(lexer_state_machine, c);

            if (transition.store == 1) {
                lexeme->text[i] = c;
                i++;
            }
            if (transition.advance == 1) {
                c = get_next_char(file, buffer);
            }
            if (transition.token != -1) {
                current_token = transition.token;
            }

            lexer_state_machine->current_state_id = transition.next_state_id;
        }
        if (state_machine_is_accepting(lexer_state_machine)) {
            lexeme->text[i] = '\0';
            lexeme->line = buffer->line;

            if (current_token == -1) {
                printf("An error occurred while parsing the lexeme.\n");
            }
            if (current_token == ID) {
                Token keyword;
                if (is_reserved_keyword(keywords_map, lexeme->text, &keyword)) {
                    lexeme->token = keyword;
                }
                else {
                    lexeme->token = ID;
                }
            }
            else {
                lexeme->token = current_token;
            }

            print_lexeme(*lexeme);

            i = 0;
            current_token = -1;
            lexer_state_machine->current_state_id = 1;
        }
    }

    deallocate_lexeme(lexeme);
    deallocate_buffer(buffer);
    deallocate_state_machine(lexer_state_machine);
    deallocate_hash_map(keywords_map);

    fclose(file);

    return 0;
}