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

#endif // HASH_MAP_H
