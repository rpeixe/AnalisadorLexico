#include <stdio.h>
#include <stdlib.h>

#include "funcs.c"

#define BUFFERSIZE 256

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Incorrect number of parameters. Usage:\n./main <fileName>\n");
        return 1;
    }

    FILE *pFile = fopen(argv[1], "r");
    if (pFile == NULL) {
        printf("An error occurred while trying to open the file.\n");
        return 2;
    }

    buffer_t *pBuffer = allocate_buffer(BUFFERSIZE);

    int repeat = 0, i = 0;
    char c;
    lexem_t *pLexem = allocate_lexem();
    while ((c = get_next_char(pFile, pBuffer, repeat)) != EOF) {
        repeat = 0;

        if (is_letter(c)) {
            pLexem->lexem[i] = c;
            i++;
        }
        else if (i != 0) {
            // Acabou um lexema
            pLexem->lexem[i] = '\0';
            pLexem->line = pBuffer->nextCharFileLine;
            pLexem->token = get_lexem_token(pLexem->lexem);

            print_lexem(*pLexem);

            repeat = 1;
            i = 0;
        }
    }

    deallocate_lexem(pLexem);
    deallocate_buffer(pBuffer);

    fclose(pFile);

    return 0;
}