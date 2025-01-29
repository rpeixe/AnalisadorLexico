// NÃO FAZ PARTE DO COMPILADOR
// Cria conjuntos First, Follow, tabela preditiva e diz se a gramática é LL(1)

#ifndef PREDICTIVE_TREE_H
#define PREDICTIVE_TREE_H

#include "../hash_map.h"

// Declaração antecipada das estruturas
typedef struct GrammarSymbol GrammarSymbol;
typedef struct Rule Rule;
typedef struct RuleNode RuleNode;

typedef enum {
    GS_NON_TERMINAL,
    GS_TERMINAL,
    GS_SPECIAL
} GrammarSymbolType;

// Estrutura para armazenar um símbolo (terminal ou não-terminal)
typedef struct GrammarSymbol {
    char *name;
    int symbol_type;
    Rule *rules; // Lista de regras (NULL se for terminal)
    // Conjuntos first e follow (utilizam hash map para representar set)
    HashMap *first;
    HashMap *follow;
} GrammarSymbol;

// Estrutura para armazenar nós de regras
typedef struct RuleNode {
    GrammarSymbol *symbol;
    RuleNode *next; // Próximo nó da regra, ou NULL se for o último
} RuleNode;

// Estrutura para uma lista encadeada regra de gramática
typedef struct Rule {
    GrammarSymbol *lhs; // Lado esquerdo da regra
    RuleNode *rhs; // Lista encadeada de nós no lado direito
    Rule *next; // Próxima regra
} Rule;

#endif // PREDICTIVE_TREE_H
