// Implementação do DFA utilizado na análise léxica

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "hash_map.h"

#define NUM_TRANSITIONS (128) // Número de transições de cada estado
#define NUM_STATES (12) // Número de estados no arquivo states.txt

typedef struct Transition {
    int next_state_id;
    int advance; // Indica se o buffer deve avancar na leitura
    int store; // Indica se o caractere deve ser guardado no Token (-1 apaga)
    int token_type; // Indica o token que será atribuído durante a transição
} Transition;

typedef struct State {
    Transition** transitions; // Tabela de transições indexada por caracter ASCII
    int id;
    int accepting;
} State;

typedef struct StateMachine {
    State** states;
    int current_state_id;
} StateMachine;

// Funções para gerenciamento de memória da máquina de estados

State *allocate_state(int id, int accepting);
void deallocate_state(State *state);
void deallocate_state_machine(StateMachine *state_machine);

// Funções para alocar transições para os estados

void set_state_transition(State *state, char transition, int next_state_id, int advance, int store, int token_type);
void set_state_transition_range(State *state, const char *decoded_charset, int next_state_id, int advance, int store, int token_type);

// Funções para recuperar informações sobre a máquina de estados

State *get_current_state(StateMachine *state_machine);
Transition *get_state_machine_transition(StateMachine *state_machine, char c);
int state_machine_is_accepting(StateMachine *state_machine);

// Funções para a criação da máquina de estados

int decode_charset(const char *charset, char (*out_decoded_charset)[129]);
StateMachine *create_state_machine(const char *path, HashMap *token_table);

#endif // STATE_MACHINE_H
