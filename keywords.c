#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "keywords.h"
#include "hash_map.c"

#define KEYWORDS_TABLE_CAPACITY 128

void populate_table(HashMap *map) {
    for (int i = 0; i < sizeof(RESERVED_KEYWORDS) / sizeof(RESERVED_KEYWORDS[0]); i++) {
        // Os tokens e palavras reservadas devem estar alinhados
        hash_map_insert(map, RESERVED_KEYWORDS[i], i);
    }
}

int is_reserved_keyword(HashMap *map, const char *str, int *out_token) {
    unsigned int hash = hash_function(str) % map->capacity;
    HashMapNode *current = map->nodes[hash];

    while (current) {
        if (strcmp(current->key, str) == 0) {
            if (out_token) {
                *out_token = current->value;
            }
            return 1;
        }
        current = current->next;
    }

    return 0;
}

HashMap *create_keywords_table() {
    HashMap *new_hash_map = allocate_hash_map(KEYWORDS_TABLE_CAPACITY);
    populate_table(new_hash_map);

    return new_hash_map;
}
