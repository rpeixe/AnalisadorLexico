#ifndef FUNCS_H
#define FUNCS_H

typedef struct Buffer {
    char* text;
    int size;
    int buffer_position;
    int line;
} Buffer;

typedef struct Lexeme {
    char* text;
    int token;
    int line;
} Lexeme;

#endif // FUNCS_H
