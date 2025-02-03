// Implementação da tabela hash

#ifndef HASH_MAP_H
#define HASH_MAP_H

#define MAX_KEY_LENGTH (128) // Tamanho máximo das chaves do HashMap

// Entrada do HashMap
typedef struct HashMapNode {
    char *key;
    void *value;
    struct HashMapNode *next;
} HashMapNode;

typedef struct HashMap {
    HashMapNode **nodes;
    int capacity; // Capacidade da tabela (user potência de 2 por causa do algoritmo DJB2)
} HashMap;

// Função de Hash

unsigned int hash_function(const char *str);

// Funções de manipulação do HashMap

void hash_map_insert(HashMap *map, const char *key, void *value);
void *hash_map_get(HashMap *map, const char *key);

// Funções de gerenciamento de memória do HashMap

HashMap *allocate_hash_map(int capacity);
void deallocate_hash_map(HashMap *map);

#endif // HASH_MAP_H
