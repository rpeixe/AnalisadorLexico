#ifndef HASH_MAP_H
#define HASH_MAP_H

#define MAX_KEY_LENGTH (128)

typedef struct HashMapNode {
    char *key;
    void *value;
    struct HashMapNode *next;
} HashMapNode;

typedef struct HashMap {
    HashMapNode **nodes;
    int capacity;
} HashMap;

unsigned int hash_function(const char *str);
void hash_map_insert(HashMap *map, const char *key, void *value);
void *hash_map_get(HashMap *map, const char *key);
HashMap *allocate_hash_map(int capacity);
void deallocate_hash_map(HashMap *map);

#endif // HASH_MAP_H
