#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "funcs.h"

buffer_t* allocate_buffer(int bufferSize) {
    buffer_t* pBuffer = (buffer_t *) malloc(sizeof(buffer_t));
    pBuffer->size = bufferSize;
    pBuffer->buffer = (char *) calloc(bufferSize, sizeof(char));
    pBuffer->nextCharBufferPos = 0;
    pBuffer->nextCharFileLine = 0;

    return pBuffer;
}

void deallocate_buffer(buffer_t* pBuffer) {
    free(pBuffer->buffer);
    free(pBuffer);
}

lexem_t* allocate_lexem() {
    lexem_t* pLexem = (lexem_t *) malloc(sizeof(lexem_t));
    pLexem->lexem = (char *) calloc(65, sizeof(char));
    pLexem->line = 0;

    return pLexem;
}

void deallocate_lexem(lexem_t* pLexem) {
    free(pLexem->lexem);
    free(pLexem);
}

char get_next_char(FILE* pFile, buffer_t* pBuffer, int repeat) {
    if(repeat != 0) {
        pBuffer->nextCharBufferPos--;
    }

    if(pBuffer->buffer[pBuffer->nextCharBufferPos] == '\0') {
        pBuffer->nextCharBufferPos = 0;
        pBuffer->nextCharFileLine++;

        char *result = fgets(pBuffer->buffer, pBuffer->size, pFile);
        if (result == NULL) {
            if (ferror(pFile)) {
                printf("An error ocurred while reading the file.\n");
            }
            
            return EOF;
        }
    }

    char nextChar = pBuffer->buffer[pBuffer->nextCharBufferPos];
    pBuffer->nextCharBufferPos++;
    return nextChar;
}

int is_letter(char c) {
    return ((c >= 65 && c <=90) || (c >= 97 && c <= 122));
}

int get_lexem_token(char* lexem) {
    const char* tokenNames[] = {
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
    };

    int i = 0;

    for (int i = 0; i < 33; i++)
    {
        if (strcasecmp(lexem, tokenNames[i]) == 0) {
            return i;
        }
    }
    
    return ID;
}

char* get_token_name(int token) {
    const char* tokenNames[] = {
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
    };

    return (char *) tokenNames[token];
}

void print_lexem(lexem_t l) {
    printf("Linha: %d, Lexema: %s, Token: %s\n", l.line, l.lexem, get_token_name(l.token));
}
