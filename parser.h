// Declaração antecipada das estruturas
typedef struct GrammarSymbol GrammarSymbol;
typedef struct Rule Rule;
typedef struct RuleNode RuleNode;

// Estrutura para armazenar um símbolo (terminal ou não-terminal)
typedef struct GrammarSymbol {
    char *name;
    int is_terminal; // 1 = terminal, 0 = não-terminal
    Rule *rules; // Lista de regras (NULL se for terminal)
} GrammarSymbol;

// Estrutura para armazenar nós de regras
typedef struct RuleNode {
    GrammarSymbol *symbol;
    RuleNode *next; // Próximo nó da regra, ou NULL se for o último
} RuleNode;

// Estrutura para uma regra de gramática
typedef struct Rule {
    GrammarSymbol *lhs; // Lado esquerdo da regra
    RuleNode *rhs; // Lista encadeada de nós no lado direito
    struct Rule *next; // Próxima regra
} Rule;
