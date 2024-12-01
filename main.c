#include <stdio.h>
#include <stdlib.h>

#include "funcs.c"
#include "states.c"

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
    Lexeme *lexeme = allocate_lexem();
    StateMachine *lexerStateMachine = create_lexer_state_machine();
    Token currentToken;

    while (c != EOF) {
        while (c != EOF && !state_machine_is_accepting(lexerStateMachine)) {
            Transition transition = get_state_machine_transition(lexerStateMachine, c);

            if (transition.store == 1) {
                lexeme->text[i] = c;
                i++;
            }
            if (transition.advance == 1) {
                c = get_next_char(file, buffer);
            }
            if (transition.token > 0) {
                currentToken = transition.token;
            }

            lexerStateMachine->currentStateId = transition.nextStateId;
        }
        if (state_machine_is_accepting(lexerStateMachine)) {
            lexeme->text[i] = '\0';
            lexeme->line = buffer->nextCharFileLine;

            if (currentToken == 0) {
                printf("An error occurred while parsing the lexeme.");
            }
            if (currentToken == ID) {
                lexeme->token = get_lexeme_token(lexeme->text);
            }
            else {
                lexeme->token = currentToken;
            }

            print_lexeme(*lexeme);

            i = 0;
            lexerStateMachine->currentStateId = 1;
        }
    }

    deallocate_lexem(lexeme);
    deallocate_buffer(buffer);
    deallocate_state_machine(lexerStateMachine);

    fclose(file);

    return 0;
}