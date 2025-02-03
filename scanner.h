// Arquivo responsável pela análise léxica dirigida por tabela

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "hash_map.h"
#include "state_machine.h"

#define BUFFER_SIZE (256) // Capacidade do buffer de caracteres
#define MAX_LEXEME_LENGTH (64) // Tamanho máximo de um lexema
#define TOKENS_TABLE_CAPACITY (128) // Capacidade da tabela de tokens (nenhuma colisão)
#define KEYWORDS_TABLE_CAPACITY (32) // Capacidade da tabela de palavras reservadas (nenhuma colisão)
#define NUM_TOKENS (29) // Número total de tokens em TokenType
#define NUM_KEYWORDS (6) // Número total de palavras reservadas

// Buffer para caracteres de entrada
typedef struct Buffer {
    char* text;
    int size; // Tamanho do buffer
    int buffer_position; // Índice atual no vetor do buffer
    int line; // Linha atual no arquivo
    int column; // Coluna atual no arquivo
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
    TOKEN_EOF
} TokenType;

typedef struct Token {
    char* lexeme;
    TokenType token_type; // Tipo de token
    int line; // Linha em que começa o lexema
    int column; // Coluna em que começa o lexema
} Token;

// Variáveis globais

extern Buffer *g_buffer; // Buffer de chars do arquivo

extern StateMachine *g_scanner_state_machine; // Máquina de estados do analisador léxico

extern HashMap *g_tokens_table; // Tabela de tokens
extern HashMap *g_keywords_table; // Tabela de palavras-chave

extern char g_current_char; // Caracter atual no buffer
extern Token *g_current_token; // Token atual no analisador léxico

extern const char *TOKEN_NAMES[]; // Converte de TokenType para string
extern const char *RESERVED_KEYWORDS[]; // Nomes de palavras reservadas

// Funções para alocar tokens

Token* allocate_token();
void deallocate_token(Token* token);
void print_token(Token *token);

// Funções para gerenciar tabelas de tokens e palavras-chave

void populate_tokens_table();
void create_tokens_table();
void deallocate_tokens_table();

void populate_keywords_table();
void create_keywords_table();
void deallocate_keywords_table();

// Funções para gerenciamento de memória da máquina de estados

void create_scanner_state_machine();
void deallocate_scanner_state_machine();

// Funções para gerenciamento de memória do buffer

void allocate_buffer();
void deallocate_buffer();

// Funções de utilidade para o scanner

void setup_scanner();
void teardown_scanner();

// FunçÕes para avançar a entrada

void get_next_char();
void get_next_token();

#endif // SCANNER_H
