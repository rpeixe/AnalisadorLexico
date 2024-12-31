#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "hash_map.h"

typedef struct Transition {
    int next_state_id;
    int advance;
    int store;
    int token_type;
} Transition;

typedef struct State {
    Transition** transitions;
    int id;
    int accepting;
} State;

typedef struct StateMachine {
    State** states;
    int current_state_id;
} StateMachine;

State *allocate_state(int id, int accepting);
void deallocate_state(State *state);
void deallocate_state_machine(StateMachine *state_machine);
void set_state_transition(State *state, char transition, int next_state_id, int advance, int store, int token_type);
void set_state_transition_range(State *state, const char *decoded_charset, int next_state_id, int advance, int store, int token_type);
State *get_current_state(StateMachine *state_machine);
Transition *get_state_machine_transition(StateMachine *state_machine, char c);
int state_machine_is_accepting(StateMachine *state_machine);
int decode_charset(State *state, const char *charset, char (*out_decoded_charset)[129]);
StateMachine *create_state_machine(const char *path, HashMap *token_table);

#endif // STATE_MACHINE_H
