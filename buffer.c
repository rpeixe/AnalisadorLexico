#include <stdio.h>
#include <stdlib.h>

#include "buffer.h"
#include "tokens.h"

Buffer* allocate_buffer(int buffer_size) {
    Buffer* buffer = (Buffer *) malloc(sizeof(Buffer));
    buffer->size = buffer_size;
    buffer->text = (char *) calloc(buffer_size, sizeof(char));
    buffer->buffer_position = 0;
    buffer->line = 0;

    return buffer;
}

void deallocate_buffer(Buffer* buffer) {
    free(buffer->text);
    free(buffer);
}

Lexeme* allocate_lexeme() {
    Lexeme* lexeme = (Lexeme *) malloc(sizeof(Lexeme));
    lexeme->text = (char *) calloc(65, sizeof(char));
    lexeme->line = 0;

    return lexeme;
}

void deallocate_lexeme(Lexeme* lexeme) {
    free(lexeme->text);
    free(lexeme);
}

char get_next_char(FILE* file, Buffer* buffer) {
    if(buffer->text[buffer->buffer_position] == '\0') {
        buffer->buffer_position = 0;
        buffer->line++;

        char *result = fgets(buffer->text, buffer->size, file);
        if (result == NULL) {
            if (ferror(file)) {
                printf("An error ocurred while reading the file.\n");
            }
            
            return EOF;
        }
    }

    char next_char = buffer->text[buffer->buffer_position];
    buffer->buffer_position++;
    return next_char;
}

void print_lexeme(Lexeme *lexeme) {
    printf("%s \"%s\" [linha: %d]\n", TOKEN_NAMES[lexeme->token], lexeme->text, lexeme->line);
}
