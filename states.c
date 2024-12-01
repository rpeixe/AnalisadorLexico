#include <stdio.h>
#include <stdlib.h>

#include "funcs.h"
#include "states.h"

#define NUM_TRANSITIONS 128
#define NUM_STATES 4

State allocate_state(int id, int accepting) {
    State new_state;
    new_state.id = id;
    new_state.accepting = accepting;
    new_state.transitions = (Transition *) calloc(NUM_TRANSITIONS, sizeof(Transition));

    return new_state;
}

void deallocate_state_machine(StateMachine *state_machine) {
    int i;
    for (i = 0; i < NUM_STATES + 1; i++) {
        free(state_machine->states[i].transitions);
    }
    free(state_machine->states);
    free(state_machine);
}

void set_state_transition(State *state, char transition, int next_state_id, int advance, int store, int token) {
    state->transitions[transition].next_state_id = next_state_id;
    state->transitions[transition].advance = advance;
    state->transitions[transition].store = store;
    state->transitions[transition].token = token;
}

void set_state_other_transitions(State *state, int next_state_id, int advance, int store, int token) {
    int i = 0;
    for (i = 0; i < NUM_TRANSITIONS; i++) {
        if (state->transitions[i].next_state_id == 0) {
            set_state_transition(state, i, next_state_id, advance, store, token);
        }
    }
}

StateMachine* create_lexer_state_machine() {
    StateMachine *state_machine = (StateMachine *) malloc(sizeof(StateMachine));
    state_machine->states = (State *) calloc(NUM_STATES + 1, sizeof(State));
    state_machine->current_state_id = 1;

    int i;

    state_machine->states[0] = allocate_state(0, 0);

    state_machine->states[1] = allocate_state(1, 0);
    for (i = 'A'; i <= 'Z'; i++) {
        set_state_transition(&state_machine->states[1], i, 2, 1, 1, ID);
    }
    for (i = 'a'; i <= 'z'; i++) {
        set_state_transition(&state_machine->states[1], i, 2, 1, 1, ID);
    }
    for (i = '0'; i <= '9'; i++) {
        set_state_transition(&state_machine->states[1], i, 4, 1, 1, NUM);
    }
    set_state_other_transitions(&state_machine->states[1], 1, 1, 0, ERROR);

    state_machine->states[2] = allocate_state(2, 0);
    for (i = 'A'; i <= 'Z'; i++) {
        set_state_transition(&state_machine->states[2], i, 2, 1, 1, ERROR);
    }
    for (i = 'a'; i <= 'z'; i++) {
        set_state_transition(&state_machine->states[2], i, 2, 1, 1, ERROR);
    }
    set_state_other_transitions(&state_machine->states[2], 3, 0, 0, ERROR);

    state_machine->states[3] = allocate_state(3, 1);

    state_machine->states[4] = allocate_state(4, 0);
    for (i = '0'; i <= '9'; i++) {
        set_state_transition(&state_machine->states[4], i, 4, 1, 1, NUM);
    }
    set_state_other_transitions(&state_machine->states[4], 3, 0, 0, ERROR);

    return state_machine;
}

void read_states_file() {
    
}

int state_machine_is_accepting(StateMachine* state_machine) {
    return state_machine->states[state_machine->current_state_id].accepting == 1;
}

Transition get_state_machine_transition(StateMachine* state_machine, char c) {
    Transition transition = state_machine->states[state_machine->current_state_id].transitions[c];

    return transition;
}
