#include <stdio.h>
#include <stdlib.h>

#include "funcs.h"

Buffer* allocate_buffer(int bufferSize) {
    Buffer* pBuffer = (Buffer *) malloc(sizeof(Buffer));
    pBuffer->size = bufferSize;
    pBuffer->text = (char *) calloc(bufferSize, sizeof(char));
    pBuffer->nextCharBufferPos = 0;
    pBuffer->nextCharFileLine = 0;

    return pBuffer;
}

void deallocate_buffer(Buffer* pBuffer) {
    free(pBuffer->text);
    free(pBuffer);
}

Lexeme* allocate_lexem() {
    Lexeme* pLexem = (Lexeme *) malloc(sizeof(Lexeme));
    pLexem->text = (char *) calloc(65, sizeof(char));
    pLexem->line = 0;

    return pLexem;
}

void deallocate_lexem(Lexeme* pLexem) {
    free(pLexem->text);
    free(pLexem);
}

char get_next_char(FILE* pFile, Buffer* pBuffer) {
    if(pBuffer->text[pBuffer->nextCharBufferPos] == '\0') {
        pBuffer->nextCharBufferPos = 0;
        pBuffer->nextCharFileLine++;

        char *result = fgets(pBuffer->text, pBuffer->size, pFile);
        if (result == NULL) {
            if (ferror(pFile)) {
                printf("An error ocurred while reading the file.\n");
            }
            
            return EOF;
        }
    }

    char nextChar = pBuffer->text[pBuffer->nextCharBufferPos];
    pBuffer->nextCharBufferPos++;
    return nextChar;
}

int is_letter(char c) {
    return ((c >= 65 && c <=90) || (c >= 97 && c <= 122));
}

char upper_case(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;
    }

    return c;
}

int get_lexeme_token(char* lexeme) {
    int i;

    for (int i = 1; i <= 33; i++)
    {
        char c1 = lexeme[0];
        char c2 = TOKEN_NAMES[i][0];
        int j = 0;
        while (c1 == c2) {
            if (c1 == '\0') {
                return i;
            }

            j++;
            c1 = lexeme[j];
            c2 = TOKEN_NAMES[i][j];
        }
    }
    
    return ID;
}

void print_lexeme(Lexeme lexeme) {
    printf("Linha: %d, Lexema: %s, Token: %s\n", lexeme.line, lexeme.text, TOKEN_NAMES[lexeme.token]);
}
