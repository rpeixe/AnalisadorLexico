#ifndef FUNCS_H
#define FUNCS_H

typedef enum Token {
    ERROR = -1,
    AUTO,
    BREAK,
    CASE,
    CHAR,
    CONST,
    CONTINUE,
    DEFAULT,
    DO,
    DOUBLE,
    ELSE,
    ENUM,
    EXTERN,
    FLOAT,
    FOR,
    GOTO,
    IF,
    INLINE,
    INT,
    LONG,
    REGISTER,
    RESTRICT,
    RETURN,
    SHORT,
    SIGNED,
    SIZEOF,
    STATIC,
    STRUCT,
    SWITCH,
    TYPEDEF,
    UNION,
    UNSIGNED,
    VOID,
    VOLATILE,
    WHILE,
    _ALIGNAS,
    _ALIGNOF,
    _ATOMIC,
    _BOOL,
    _COMPLEX,
    _GENERIC,
    _IMAGINARY,
    _NORETURN,
    _STATIC_ASSERT,
    _THREAD_LOCAL,
    ID,
    NUM
} Token;

const char *TOKEN_NAMES[] = {
    "AUTO",
    "BREAK",
    "CASE",
    "CHAR",
    "CONST",
    "CONTINUE",
    "DEFAULT",
    "DO",
    "DOUBLE",
    "ELSE",
    "ENUM",
    "EXTERN",
    "FLOAT",
    "FOR",
    "GOTO",
    "IF",
    "INLINE",
    "INT",
    "LONG",
    "REGISTER",
    "RESTRICT",
    "RETURN",
    "SHORT",
    "SIGNED",
    "SIZEOF",
    "STATIC",
    "STRUCT",
    "SWITCH",
    "TYPEDEF",
    "UNION",
    "UNSIGNED",
    "VOID",
    "VOLATILE",
    "WHILE",
    "_ALIGNAS",
    "_ALIGNOF",
    "_ATOMIC",
    "_BOOL",
    "_COMPLEX",
    "_GENERIC",
    "_IMAGINARY",
    "_NORETURN",
    "_STATIC_ASSERT",
    "_THREAD_LOCAL",
    "ID",
    "NUM"
};

typedef struct Buffer {
    char* text;
    int size;
    int buffer_position;
    int line;
} Buffer;

typedef struct Lexeme {
    char* text;
    Token token;
    int line;
} Lexeme;

#endif // FUNCS_H
