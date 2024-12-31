#ifndef HASH_MAP_H
#define HASH_MAP_H

typedef struct HashMapNode {
    const char *key;
    int value;
    struct HashMapNode *next;
} HashMapNode;

typedef struct HashMap {
    HashMapNode **nodes;
    int capacity;
} HashMap;

unsigned int hash_function(const char *str);
void hash_map_insert(HashMap *map, const char *key, int value);
int hash_map_get(HashMap *map, const char *str, int *out_value);
HashMap *allocate_hash_map(int capacity);
void deallocate_hash_map(HashMap *map);

#endif // HASH_MAP_H
