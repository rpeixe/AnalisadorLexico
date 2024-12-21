#include <stdio.h>
#include <stdlib.h>

#include "buffer.h"
#include "states.h"
#include "hash_map.c"

#define NUM_TRANSITIONS 128
#define NUM_STATES 3

State *allocate_state(int id, int accepting, int token) {
    State *new_state = (State *) malloc(sizeof(State));
    new_state->id = id;
    new_state->accepting = accepting;
    new_state->transitions = (Transition **) calloc(NUM_TRANSITIONS, sizeof(Transition *));

    int i;
    for (i = 0; i < NUM_TRANSITIONS; i++) {
        new_state->transitions[i] = (Transition *) malloc(sizeof(Transition));
    }

    new_state->token = token;

    return new_state;
}

void deallocate_state(State *state) {
    int i;
    for (i = 0; i < NUM_TRANSITIONS; i++) {
        free(state->transitions[i]);
    }
    free(state->transitions);
    free(state);
}

void deallocate_state_machine(StateMachine *state_machine) {
    int i;
    for (i = 0; i < NUM_STATES; i++) {
        deallocate_state(state_machine->states[i]);
    }
    free(state_machine->states);
    free(state_machine);
}

void set_state_transition(State *state, char transition, int next_state_id, int advance, int store) {
    state->transitions[transition]->next_state_id = next_state_id;
    state->transitions[transition]->advance = advance;
    state->transitions[transition]->store = store;
}

void set_state_transition_range(State *state, const char *decoded_charset, int next_state_id, int advance, int store) {
    int i;
    for (i = 0; decoded_charset[i] != '\0'; i++) {
        set_state_transition(state, decoded_charset[i], next_state_id, advance, store);
    }
}

State *get_current_state(StateMachine *state_machine) {
    return state_machine->states[state_machine->current_state_id];
}

Token get_current_token(StateMachine *state_machine) {
    State *current_state = get_current_state(state_machine);
    return current_state->token;
}

Transition *get_state_machine_transition(StateMachine *state_machine, char c) {
    State *current_state = get_current_state(state_machine);
    Transition *transition = current_state->transitions[c];

    return transition;
}

int state_machine_is_accepting(StateMachine *state_machine) {
    State *current_state = get_current_state(state_machine);
    return current_state->accepting == 1;
}

// Retorna 0 se nao chegar ou 1 se chegar no estado de aceitacao
int decode_charset(State *state, const char *charset, char (*out_decoded_charset)[129]) {
    int i = 0, j = 0, charset_state = 0;
    char c;

    while ((c = charset[i++]) != '\0') {
        switch(charset_state) {
            // Estado inicial
            case 0:
                switch (c) {
                    case '.':
                        for (j = 0; j < NUM_TRANSITIONS-1; j++) {
                            (*out_decoded_charset)[j] = j+1;
                        }
                        charset_state = 1;
                    break;

                    case '\\':
                        charset_state = 3;
                    break;

                    default:
                        (*out_decoded_charset)[j++] = c;
                        charset_state = 2;
                    break;
                }
            break;

            // Metacaractere .
            case 1:
                return 0;
            break;

            // Caractere nao escapado
            case 2:
                switch (c) {
                    // Caractere de escape
                    case '\\':
                        charset_state = 3;
                    break;

                    // Caractere de range
                    case '-':
                        charset_state = 4;
                    break;

                    default:
                        (*out_decoded_charset)[j++] = c;
                    break;
                }
            break;

            // Caractere escapado
            case 3:
                switch (c) {
                    case '\\':
                    case '-':
                    case '.':
                        (*out_decoded_charset)[j++] = c;
                        charset_state = 2;
                    break;

                    case 'n':
                        (*out_decoded_charset)[j++] = '\n';
                        charset_state = 2;
                    break;

                    case 's':
                        (*out_decoded_charset)[j++] = ' ';
                        charset_state = 2;
                    break;

                    case 't':
                        (*out_decoded_charset)[j++] = '\t';
                        charset_state = 2;
                    break;

                    default:
                        return 0;
                    break;
                }
            break;

            // Range
            case 4:
                if (c <= (*out_decoded_charset)[j-1]) {
                    return 0;
                }
                
                char next_char = (*out_decoded_charset)[j-1] + 1;
                while (next_char <= c) {
                    (*out_decoded_charset)[j++] = next_char++;
                }

                charset_state = 2;
            break;
        }
    }

    (*out_decoded_charset)[j] = '\0';

    // Se estiver no estado de aceitacao, retorna a string
    if (charset_state == 1 || charset_state == 2) {
        return 1;
    }
    else {
        return 0;
    }
}

StateMachine *create_state_machine(const char *path, HashMap *token_table) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        printf("An error occurred while trying to open the state machine file.\n");
        return NULL;
    }

    StateMachine *state_machine = (StateMachine *) malloc(sizeof(StateMachine));
    state_machine->states = (State **) calloc(NUM_STATES, sizeof(State *));
    state_machine->current_state_id = 0;

    char c;
    char decoded_charset[NUM_TRANSITIONS + 1];
    State *current_state;

    while ((c = getc(file)) != EOF) {
        switch (c) {
            // Comentario
            case '#':
                // Consome uma linha
                fscanf(file, "%*[^\n]\n");
            break;

            // Linha vazia
            case '\n':
            break;

            // Estado
            case '>':
                int id, accepting, token;
                char token_name[32];

                fscanf(file, "%d %d %s\n", &id, &accepting, token_name);

                if (hash_map_get(token_table, token_name, &token)) {
                    current_state = allocate_state(id, accepting, token);
                }
                else {
                    printf("Error: unrecognized token in state machine file: %s\n", token_name);
                    return NULL;
                }
                printf("Id: %d, Accepting: %d, Token: %s\n", id, accepting, TOKEN_NAMES[token]);

                state_machine->states[id] = current_state;
            break;

            // Transicao
            case '+':
                char charset[NUM_TRANSITIONS + 1];
                int next, advance, store;

                fscanf(file, "%d %d %d %s\n", &next, &advance, &store, charset);
                printf("Next: %d, Advance: %d, Store: %d, Charset: %s\n", next, advance, store, charset);

                decode_charset(current_state, charset, &decoded_charset);
                if (decoded_charset == 0) {
                    printf("An error occurred while decoding the charset: %s.\n", charset);
                    return NULL;
                }

                set_state_transition_range(current_state, decoded_charset, next, advance, store);
            break;

            default:
                printf("An error occurred while reading the state machine file.\n");
                printf("Expected: #, > or +. Got: \'%c\'\n", c);
                return NULL;
            break;
        }
    }

    return state_machine;
}
