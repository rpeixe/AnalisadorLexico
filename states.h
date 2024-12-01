#ifndef STATES_H
#define STATES_H

typedef struct Transition {
    int nextStateId;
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
    int currentStateId;
} StateMachine;

StateMachine* create_lexer_state_machine();
int state_machine_is_accepting(StateMachine* stateMachine);
Transition get_state_machine_transition(StateMachine* stateMachine, char c);
State allocate_state(int id, int accepting);
void set_state_transition(State *state, char transition, int nextStateId, int advance, int store, int token);
void set_state_other_transitions(State *state, int nextStateId, int advance, int store, int token);

#endif // STATES_H
