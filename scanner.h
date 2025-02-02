#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "hash_map.h"
#include "state_machine.h"

#define BUFFER_SIZE (256)
#define MAX_LEXEME_LENGTH (64)
#define TOKENS_TABLE_CAPACITY (128)
#define KEYWORDS_TABLE_CAPACITY (128)
#define NUM_TOKENS (30)
#define NUM_KEYWORDS (6)

typedef struct Buffer {
    char* text;
    int size;
    int buffer_position;
    int line;
    int column;
} Buffer;

typedef enum TokenType {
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
    TOKEN_ERROR,
    TOKEN_EOF,
    TOKEN_EMPTY // Não realmente um token, mas usado para os conjuntos First e Follow
} TokenType;

typedef struct Token {
    char* lexeme;
    TokenType token_type;
    int line;
    int column;
} Token;

extern const char *TOKEN_NAMES[];
extern const char *RESERVED_KEYWORDS[];

Token* allocate_token();
void deallocate_token(Token* token);
void print_token(Token *token);

void populate_tokens_table();
void create_tokens_table();
void deallocate_tokens_table();

void populate_keywords_table();
void create_keywords_table();
void deallocate_keywords_table();

void create_scanner_state_machine();
void deallocate_scanner_state_machine();

void allocate_buffer();
void deallocate_buffer();

void setup_scanner();
void teardown_scanner();

void get_next_char();
void get_next_token();

#endif // SCANNER_H
