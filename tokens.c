#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"
#include "hash_map.c"

#define TOKENS_TABLE_CAPACITY 128
#define KEYWORDS_TABLE_CAPACITY 128

void populate_tokens_table(HashMap *map) {
    for (int i = 0; i < sizeof(TOKEN_NAMES) / sizeof(TOKEN_NAMES[0]); i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        hash_map_insert(map, TOKEN_NAMES[i], i);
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
        hash_map_insert(map, RESERVED_KEYWORDS[i], i);
    }
}

HashMap *create_keywords_table() {
    HashMap *new_hash_map = allocate_hash_map(KEYWORDS_TABLE_CAPACITY);
    populate_keywords_table(new_hash_map);

    return new_hash_map;
}
