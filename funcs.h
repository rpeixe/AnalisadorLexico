#ifndef FUNCS_H
#define FUNCS_H

typedef struct Buffer {
    char* text;
    int size;
    int nextCharBufferPos;
    int nextCharFileLine;
} Buffer;

typedef enum Token {
    ERROR,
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
    INT,
    LONG,
    REGISTER,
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
    _PACKED,
    ID,
    NUM
} Token;

const char* TOKEN_NAMES[] = {
    "ERROR",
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
    "INT",
    "LONG",
    "REGISTER",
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
    "_PACKED",
    "ID",
    "NUM"
};

const int NUM_TOKENS = 36;

typedef struct Lexeme {
    char* text;
    Token token;
    int line;
} Lexeme;

Buffer* allocate_buffer(int bufferSize);
void deallocate_buffer(Buffer* pBuffer);
Lexeme* allocate_lexem();
void deallocate_lexem(Lexeme* pLexem);
char get_next_char(FILE* pFile, Buffer* pBuffer);
int is_letter(char c);
int get_lexeme_token(char* lexeme);
void print_lexeme(Lexeme lexeme);

#endif // FUNCS_H
