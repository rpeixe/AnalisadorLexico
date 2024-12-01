#ifndef STATES_H
#define STATES_H

typedef struct Transition {
    int next_state_id;
    int advance;
    int store;
    int token;
} Transition;

typedef struct State {
    Transition* transitions;
    int id;
    int accepting;
} State;

typedef struct StateMachine {
    State* states;
    int current_state_id;
} StateMachine;

#endif // STATES_H
