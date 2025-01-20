#include <stdio.h>
#include <stdlib.h>

#include "hash_map.h"
#include "state_machine.h"
#include "scanner.h"

#define BUFFER_SIZE (256)

#define TOKENS_TABLE_CAPACITY (128)
#define KEYWORDS_TABLE_CAPACITY (128)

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
    "ERROR"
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
    token->lexeme = (char *) calloc(65, sizeof(char));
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

void populate_tokens_table(HashMap *map) {
    for (int i = 0; i < sizeof(TOKEN_NAMES) / sizeof(TOKEN_NAMES[0]); i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        int *index = (int *) malloc(sizeof(int));
        *index = i;
        hash_map_insert(map, TOKEN_NAMES[i], index);
    }
}

HashMap *create_tokens_table() {
    HashMap *new_hash_map = allocate_hash_map(TOKENS_TABLE_CAPACITY);
    populate_tokens_table(new_hash_map);

    return new_hash_map;
}

void populate_keywords_table(HashMap *map) {
    for (int i = 0; i < sizeof(RESERVED_KEYWORDS) / sizeof(RESERVED_KEYWORDS[0]); i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        int *index = (int *) malloc(sizeof(int));
        *index = i;
        hash_map_insert(map, RESERVED_KEYWORDS[i], index);
    }
}

HashMap *create_keywords_table() {
    HashMap *new_hash_map = allocate_hash_map(KEYWORDS_TABLE_CAPACITY);
    populate_keywords_table(new_hash_map);

    return new_hash_map;
}

Buffer *allocate_buffer() {
    Buffer* buffer = (Buffer *) malloc(sizeof(Buffer));
    buffer->size = BUFFER_SIZE;
    buffer->text = (char *) calloc(BUFFER_SIZE, sizeof(char));
    buffer->buffer_position = 0;
    buffer->line = 1;
    buffer->column = 0; // sera incrementado ao chamar get_next_char

    return buffer;
}

void deallocate_buffer(Buffer *buffer) {
    free(buffer->text);
    free(buffer);
}

char get_next_char(FILE *file, Buffer *buffer) {
    // Mantem um registro do ultimo char para calcular linha e coluna
    // Importante para que o \n nao seja reconhecido como parte da proxima linha
    static char next_char = -1;

    if(buffer->text[buffer->buffer_position] == '\0') {
        buffer->buffer_position = 0;

        char *result = fgets(buffer->text, buffer->size, file);

        if (result == NULL) {
            if (ferror(file)) {
                fprintf(stderr, "Ocorreu um erro durante a leitura do arquivo.\n");
                exit(1);
            }
            
            return EOF;
        }
    }

    if (next_char == '\n') {
        buffer->line++;
        buffer->column = 0;
    }

    buffer->column++;

    next_char = buffer->text[buffer->buffer_position++];

    return next_char;
}

Token *get_token(FILE *file, Buffer *buffer, StateMachine *scanner_state_machine, HashMap *keywords_map) {
    // Inicializa current_char na primeira vez que executa
    static char current_char = -1;

    // Look-ahead
    if (ftell(file) == 0) {
        current_char = get_next_char(file, buffer);
    }
    
    Token *token = allocate_token();
    int lexeme_position = 0;
    int current_token_type = TOKEN_ERROR;
    scanner_state_machine->current_state_id = 0;

    while (current_char != EOF && !state_machine_is_accepting(scanner_state_machine)) {
        if (current_char < 0 || current_char > 127) {
            // Se nao for um caractere ASCII, substitui por '?'
            // Nao sera aceito exceto em comentarios
            
            current_char = '?';
        }

        Transition *transition = get_state_machine_transition(scanner_state_machine, current_char);

        current_token_type = transition->token_type;

        if (transition->store == 1) {
            if (lexeme_position == 0) {
                token->line = buffer->line;
                token->column = buffer->column;
            }
            token->lexeme[lexeme_position++] = current_char;
        }
        else if (transition->store == -1) {
            // Retrocede em caso de comentario

            token->lexeme[--lexeme_position] = '\0';
        }

        if (transition->advance) {
            current_char = get_next_char(file, buffer);
        }

        scanner_state_machine->current_state_id = transition->next_state_id;
    }

    if (state_machine_is_accepting(scanner_state_machine)) {
        token->lexeme[lexeme_position] = '\0';

        if (current_token_type == TOKEN_IDENTIFIER) {
            // É um ID - verifica se é palavra reservada
            int *keyword = (int *) hash_map_get(keywords_map, token->lexeme);

            if (keyword) {
                token->token_type = *keyword;
            }
            else {
                token->token_type = current_token_type;
            }
        }
        else {
            // Não é um ID
            token->token_type = current_token_type;
        }

        return token;
    }
    else {
        deallocate_token(token);
        return NULL;
    }
}
