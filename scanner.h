#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "hash_map.h"
#include "state_machine.h"

typedef struct Buffer {
    char* text;
    int size;
    int buffer_position;
    int line;
    int column;
} Buffer;

typedef struct Token {
    char* lexeme;
    int token_type;
    int line;
    int column;
} Token;

typedef enum {
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_INT,
    TOKEN_RETURN,
    TOKEN_VOID,
    TOKEN_WHILE,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_LESSER,
    TOKEN_LESSER_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_ASSIGN,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_LEFT_PAREN,
    TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACKET,
    TOKEN_RIGHT_BRACKET,
    TOKEN_LEFT_BRACE,
    TOKEN_RIGHT_BRACE,
    TOKEN_ERROR
} TokenType;

extern const char *TOKEN_NAMES[];
extern const char *RESERVED_KEYWORDS[];

Token* allocate_token();
void deallocate_token(Token* token);
void print_token(Token *token);
void populate_tokens_table(HashMap *map);
HashMap *create_tokens_table();
void populate_keywords_table(HashMap *map);
HashMap *create_keywords_table();
Buffer *allocate_buffer();
void deallocate_buffer(Buffer *buffer);
char get_next_char(FILE *file, Buffer *buffer);
Token *get_token(FILE *file, Buffer *buffer, StateMachine *scanner_state_machine, HashMap *keywords_map);

#endif // SCANNER_H
