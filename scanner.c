// Arquivo responsável pela análise léxica dirigida por tabela

#include <stdio.h>
#include <stdlib.h>

#include "hash_map.h"
#include "state_machine.h"
#include "scanner.h"

extern FILE* g_source_file;
extern int g_scanner_verbose;

// Definições de variáveis globais

Buffer *g_buffer = NULL;

StateMachine *g_scanner_state_machine = NULL;

HashMap *g_tokens_table = NULL;
HashMap *g_keywords_table = NULL;

char g_current_char;
Token *g_current_token = NULL;

const char *TOKEN_NAMES[] = {
    "ELSE",
    "IF",
    "INT",
    "RETURN",
    "VOID",
    "WHILE",
    "ID",
    "NUM",
    "+",
    "-",
    "*",
    "/",
    "<",
    "<=",
    ">",
    ">=",
    "==",
    "!=",
    "=",
    ";",
    ",",
    "(",
    ")",
    "[",
    "]",
    "{",
    "}",
    "ERROR",
    "EOF"
};

const char *RESERVED_KEYWORDS[] = {
    "else",
    "if",
    "int",
    "return",
    "void",
    "while"
};

Token* allocate_token() {
    Token* token = (Token *) malloc(sizeof(Token));
    token->lexeme = (char *) calloc(MAX_LEXEME_LENGTH, sizeof(char));
    token->line = 0;

    return token;
}

void deallocate_token(Token* token) {
    free(token->lexeme);
    free(token);
}

void print_token(Token *token) {
    if (token->token_type == TOKEN_ERROR) {
        printf("ERRO LEXICO: \"%s\" INVALIDO [linha: %d], COLUNA %d.\n", token->lexeme, token->line, token->column);
    }
    else {
        printf("%s \"%s\" [linha: %d]\n", TOKEN_NAMES[token->token_type], token->lexeme, token->line);
    }
}

void populate_tokens_table() {
    int i;
    for (i = 0; i < NUM_TOKENS; i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        int *index = (int *) malloc(sizeof(int));
        *index = i;
        hash_map_insert(g_tokens_table, TOKEN_NAMES[i], index);
    }
}

void create_tokens_table() {
    g_tokens_table = allocate_hash_map(TOKENS_TABLE_CAPACITY);
    populate_tokens_table();
}

void deallocate_tokens_table() {
    int i;

    for (i = 0; i < g_tokens_table->capacity; i++) {
        HashMapNode *current = g_tokens_table->nodes[i];
        while (current) {
            HashMapNode *next = current->next;
            free(current->value);
            current = next;
        }
    }
    deallocate_hash_map(g_tokens_table);
}

void populate_keywords_table() {
    int i;
    for (i = 0; i < NUM_KEYWORDS; i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        int *index = (int *) malloc(sizeof(int));
        *index = i;
        hash_map_insert(g_keywords_table, RESERVED_KEYWORDS[i], index);
    }
}

void create_keywords_table() {
    g_keywords_table = allocate_hash_map(KEYWORDS_TABLE_CAPACITY);
    populate_keywords_table();
}

void deallocate_keywords_table() {
    int i;

    for (i = 0; i < g_keywords_table->capacity; i++) {
        HashMapNode *current = g_keywords_table->nodes[i];
        while (current) {
            HashMapNode *next = current->next;
            free(current->value);
            current = next;
        }
    }
    deallocate_hash_map(g_keywords_table);
}

void create_scanner_state_machine() {
    g_scanner_state_machine = create_state_machine("states.txt", g_tokens_table);
}

void deallocate_scanner_state_machine() {
    deallocate_state_machine(g_scanner_state_machine);
}

void allocate_buffer() {
    g_buffer = (Buffer *) malloc(sizeof(Buffer));
    g_buffer->size = BUFFER_SIZE;
    g_buffer->text = (char *) calloc(BUFFER_SIZE, sizeof(char));
    g_buffer->buffer_position = 0;
    g_buffer->line = 1;
    g_buffer->column = 0; // sera incrementado ao chamar get_next_char
}

void deallocate_buffer() {
    free(g_buffer->text);
    free(g_buffer);
}

// Funcao de utilidade para inicializar o scanner
void setup_scanner() {
    allocate_buffer();
    create_keywords_table();
    create_tokens_table();
    create_scanner_state_machine();
    get_next_char();
    get_next_token();
}

// Funcao de utilidade para desalocar o scanner
void teardown_scanner() {
    deallocate_buffer();
    deallocate_scanner_state_machine();
    deallocate_keywords_table();
    deallocate_tokens_table();
    if (g_current_token != NULL) {
        deallocate_token(g_current_token);
        g_current_token = NULL;
    }
}

void get_next_char() {
    if(g_buffer->text[g_buffer->buffer_position] == '\0') {
        g_buffer->buffer_position = 0;

        char *result = fgets(g_buffer->text, g_buffer->size, g_source_file);

        if (result == NULL) {
            if (ferror(g_source_file)) {
                fprintf(stderr, "Ocorreu um erro durante a leitura do arquivo.\n");
                exit(1);
            }
            
            g_current_char = EOF;
            return;
        }
    }

    if (g_current_char == '\n') {
        g_buffer->line++;
        g_buffer->column = 0;
    }

    g_buffer->column++;

    g_current_char = g_buffer->text[g_buffer->buffer_position++];
}

void get_next_token() {
    if (g_current_token == NULL) {
        g_current_token = allocate_token();
    }

    int lexeme_position = 0;
    int current_token_type = TOKEN_ERROR;
    g_scanner_state_machine->current_state_id = 0;

    while (g_current_char != EOF && !state_machine_is_accepting(g_scanner_state_machine)) {
        if (g_current_char < -1) {
            // Se nao for um caractere ASCII, substitui por '?'
            // Nao sera aceito exceto em comentarios
            
            g_current_char = '?';
        }

        Transition *transition = get_state_machine_transition(g_scanner_state_machine, g_current_char);

        current_token_type = transition->token_type;

        if (transition->store == 1) {
            if (lexeme_position == 0) {
                g_current_token->line = g_buffer->line;
                g_current_token->column = g_buffer->column;
            }
            g_current_token->lexeme[lexeme_position++] = g_current_char;
        }
        else if (transition->store == -1) {
            // Retrocede em caso de comentario

            g_current_token->lexeme[--lexeme_position] = '\0';
        }

        if (transition->advance) {
            get_next_char();
        }

        g_scanner_state_machine->current_state_id = transition->next_state_id;
    }

    if (state_machine_is_accepting(g_scanner_state_machine)) {
        g_current_token->lexeme[lexeme_position] = '\0';

        if (current_token_type == TOKEN_IDENTIFIER) {
            // É um ID - verifica se é palavra reservada
            int *keyword = (int *) hash_map_get(g_keywords_table, g_current_token->lexeme);

            if (keyword) {
                g_current_token->token_type = *keyword;
            }
            else {
                g_current_token->token_type = current_token_type;
            }
        }
        else {
            // Não é um ID
            g_current_token->token_type = current_token_type;
        }

        if (g_scanner_verbose) {
            print_token(g_current_token);
        }
    }
    else {
        g_current_token->token_type = TOKEN_EOF;
    }
}
