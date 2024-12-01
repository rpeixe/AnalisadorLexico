#include <stdio.h>
#include <stdlib.h>

#include "funcs.h"
#include "states.h"

#define NUM_TRANSITIONS 128
#define NUM_STATES 4

StateMachine* create_lexer_state_machine() {
    StateMachine *stateMachine = (StateMachine *) malloc(sizeof(StateMachine));
    stateMachine->states = (State *) calloc(NUM_STATES + 1, sizeof(State));
    stateMachine->currentStateId = 1;

    int i;

    stateMachine->states[0] = allocate_state(0, 0);

    stateMachine->states[1] = allocate_state(1, 0);
    for (i = 'A'; i <= 'Z'; i++) {
        set_state_transition(&stateMachine->states[1], i, 2, 1, 1, ID);
    }
    for (i = 'a'; i <= 'z'; i++) {
        set_state_transition(&stateMachine->states[1], i, 2, 1, 1, ID);
    }
    for (i = '0'; i <= '9'; i++) {
        set_state_transition(&stateMachine->states[1], i, 4, 1, 1, NUM);
    }
    set_state_other_transitions(&stateMachine->states[1], 1, 1, 0, 0);

    stateMachine->states[2] = allocate_state(2, 0);
    for (i = 'A'; i <= 'Z'; i++) {
        set_state_transition(&stateMachine->states[2], i, 2, 1, 1, 0);
    }
    for (i = 'a'; i <= 'z'; i++) {
        set_state_transition(&stateMachine->states[2], i, 2, 1, 1, 0);
    }
    set_state_other_transitions(&stateMachine->states[2], 3, 0, 0, 0);

    stateMachine->states[3] = allocate_state(3, 1);

    stateMachine->states[4] = allocate_state(4, 0);
    for (i = '0'; i <= '9'; i++) {
        set_state_transition(&stateMachine->states[4], i, 4, 1, 1, NUM);
    }
    set_state_other_transitions(&stateMachine->states[4], 3, 0, 0, 0);

    return stateMachine;
}

int state_machine_is_accepting(StateMachine* stateMachine) {
    return stateMachine->states[stateMachine->currentStateId].accepting == 1;
}

Transition get_state_machine_transition(StateMachine* stateMachine, char c) {
    Transition transition = stateMachine->states[stateMachine->currentStateId].transitions[c];

    return transition;
}

State allocate_state(int id, int accepting) {
    State newState;
    newState.id = id;
    newState.accepting = accepting;
    newState.transitions = (Transition *) calloc(NUM_TRANSITIONS, sizeof(Transition));

    return newState;
}

void deallocate_state_machine(StateMachine *stateMachine) {
    int i;
    for (i = 0; i < NUM_STATES + 1; i++) {
        free(stateMachine->states[i].transitions);
    }
    free(stateMachine->states);
    free(stateMachine);
}

void set_state_transition(State *state, char transition, int nextStateId, int advance, int store, int token) {
    state->transitions[transition].nextStateId = nextStateId;
    state->transitions[transition].advance = advance;
    state->transitions[transition].store = store;
    state->transitions[transition].token = token;
}

void set_state_other_transitions(State *state, int nextStateId, int advance, int store, int token) {
    int i = 0;
    for (i = 0; i < NUM_TRANSITIONS; i++) {
        if (state->transitions[i].nextStateId == 0) {
            set_state_transition(state, i, nextStateId, advance, store, token);
        }
    }
}
