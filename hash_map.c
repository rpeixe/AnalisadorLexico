// Implementação da tabela hash

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash_map.h"

// Algoritmo DJB2 para função hash. Funciona melhor em tabelas onde a capacidade é uma potência de 2 (128, 256, etc).
unsigned int hash_function(const char *str) {
    unsigned int hash = 5381;
    int c;

    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return hash;
}

void hash_map_insert(HashMap *map, const char *key, void *value) {
    unsigned int hash = hash_function(key) % map->capacity;

    HashMapNode *new_node = (HashMapNode *) malloc(sizeof(HashMapNode))
    ;
    new_node->key = (char *) calloc(MAX_KEY_LENGTH, sizeof(char));
    strncpy(new_node->key, key, MAX_KEY_LENGTH);

    new_node->value = value;
    new_node->next = map->nodes[hash];

    map->nodes[hash] = new_node;
}

void *hash_map_get(HashMap *map, const char *key) {
    unsigned int hash = hash_function(key) % map->capacity;
    HashMapNode *current = map->nodes[hash];

    while (current) {
        if (strcmp(current->key, key) == 0) {
            return current->value;
        }
        current = current->next;
    }

    return NULL;
}

HashMap *allocate_hash_map(int capacity) {
    HashMap *new_table = (HashMap *) malloc(sizeof(HashMap));

    new_table->capacity = capacity;
    new_table->nodes = (HashMapNode **) calloc(capacity, sizeof(HashMapNode *));

    return new_table;
}

void deallocate_hash_map(HashMap *map) {
    int i;

    for (i = 0; i < map->capacity; i++) {
        HashMapNode *current = map->nodes[i];
        while (current) {
            HashMapNode *next = current->next;
            free(current->key);
            free(current);
            current = next;
        }
    }
    
    free(map->nodes);
    free(map);
}
