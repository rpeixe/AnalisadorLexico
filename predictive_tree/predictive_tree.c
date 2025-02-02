// NÃO FAZ PARTE DO COMPILADOR
// Cria conjuntos First, Follow, tabela preditiva e diz se a gramática é LL(1)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "predictive_tree.h"
#include "../hash_map.h"

#define MAX_LINE_LEN (256)
#define GRAMMAR_SYMBOL_TABLE_SIZE (128)
#define PREDICTIVE_TABLE_SIZE (128)
#define FIRST_FOLLOW_TABLE_SIZE (64)

// Grammar Symbol Table é um HashMap de GrammarSymbols
HashMap *grammar_symbol_table;

// Predictive Table é um HashMap de HashMaps de Rules, indexado primeiro por não-terminais e depois por terminais
HashMap *predictive_table;
GrammarSymbol *initial_symbol;

// Adiciona um símbolo à tabela hash
GrammarSymbol *add_or_get_symbol(const char *name, int symbol_type) {
    GrammarSymbol *existing = (GrammarSymbol *) hash_map_get(grammar_symbol_table, name);
    if (existing) {
        return existing; // Retorna o símbolo existente se já estiver na tabela
    }

    // Cria um novo símbolo
    GrammarSymbol *new_symbol = (GrammarSymbol *) malloc(sizeof(GrammarSymbol));
    new_symbol->name = (char *) calloc(MAX_KEY_LENGTH, sizeof(char));
    strcpy(new_symbol->name, name);
    new_symbol->symbol_type = symbol_type;
    new_symbol->rules = NULL;

    if (symbol_type == GS_NON_TERMINAL) {
        new_symbol->first = allocate_hash_map(FIRST_FOLLOW_TABLE_SIZE);
        new_symbol->follow = allocate_hash_map(FIRST_FOLLOW_TABLE_SIZE);
    }
    else if (symbol_type == GS_TERMINAL) {
        new_symbol->first = allocate_hash_map(FIRST_FOLLOW_TABLE_SIZE);
        hash_map_insert(new_symbol->first, name, new_symbol); // Se for um terminal, se insere na tabela First
    }

    // Insere na tabela hash
    hash_map_insert(grammar_symbol_table, name, new_symbol);

    return new_symbol;
}

int process_rule_line(const char *line, int line_index) {
    int i = 0, j = 0, state = 0;
    char c, buffer[MAX_KEY_LENGTH];

    Rule *new_rule = (Rule *) malloc(sizeof(Rule));
    new_rule->lhs = NULL;
    new_rule->next = NULL;
    new_rule->rhs = NULL;

    GrammarSymbol *lhs = NULL;
    RuleNode *new_rule_node = NULL;
    RuleNode *rhs_tail = NULL;

    while ((c = line[i++]) != '\0') {
        switch (state) {
            case 0:
                switch (c) {
                    case '<':
                        state = 1;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava '<', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 1:
                switch (c) {
                    case '>':
                        buffer[j] = '\0';
                        lhs = add_or_get_symbol(buffer, GS_NON_TERMINAL);
                        new_rule->lhs = lhs;
                        new_rule->next = lhs->rules;
                        lhs->rules = new_rule;

                        // Define o símbolo inicial como o primeiro do arquivo
                        if (initial_symbol == NULL) {
                            initial_symbol = lhs;
                        }

                        j = 0;
                        state = 2;
                    break;

                    default:
                        buffer[j++] = c;
                    break;
                }
            break;

            case 2:
                switch (c) {
                    case ' ':
                    case '\t':
                    break;

                    case ':':
                        state = 3;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava ':', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 3:
                switch (c) {
                    case ':':
                        state = 4;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava ':', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 4:
                switch (c) {
                    case '=':
                        state = 5;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava '=', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 5:
                switch (c) {
                    case ' ':
                    case '\t':
                    break;

                    case '<':
                        state = 6;
                    break;

                    case '"':
                        state = 7;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava '\"' ou '<', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 6:
                switch (c) {
                    case '>':
                        buffer[j] = '\0';
                        new_rule_node = (RuleNode *) malloc(sizeof(RuleNode));
                        new_rule_node->next = NULL;
                        new_rule_node->symbol = add_or_get_symbol(buffer, GS_NON_TERMINAL);

                        if (rhs_tail == NULL) {
                            new_rule->rhs = new_rule_node;
                        }
                        else {
                            rhs_tail->next = new_rule_node;
                        }

                        rhs_tail = new_rule_node;
                        j = 0;
                        state = 8;
                    break;

                    case '\\':
                        state = 9;
                    break;

                    default:
                        buffer[j++] = c;
                    break;
                }
            break;

            case 7:
                switch (c) {
                    case '"':
                        buffer[j] = '\0';
                        new_rule_node = (RuleNode *) malloc(sizeof(RuleNode));
                        new_rule_node->next = NULL;
                        new_rule_node->symbol = add_or_get_symbol(buffer, GS_TERMINAL);

                        if (rhs_tail == NULL) {
                            new_rule->rhs = new_rule_node;
                        }
                        else {
                            rhs_tail->next = new_rule_node;
                        }

                        rhs_tail = new_rule_node;
                        j = 0;
                        state = 8;
                    break;

                    case '\\':
                        state = 10;
                    break;

                    default:
                        buffer[j++] = c;
                    break;
                }
            break;

            case 8:
                switch (c) {
                    case ' ':
                    case '\t':
                    case '\n':
                    break;

                    case '|':
                        new_rule = (Rule *) malloc(sizeof(Rule));
                        new_rule->lhs = lhs;
                        new_rule->next = lhs->rules;
                        lhs->rules = new_rule;
                        new_rule->rhs = NULL;
                        rhs_tail = NULL;
                        state = 5;
                    break;

                    case '<':
                        state = 6;
                    break;

                    case '"':
                        state = 7;
                    break;
                    
                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: esperava '<', '\"' ou '|', encontrou: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 9:
                switch (c) {
                    case '>':
                    case '\\':
                        buffer[j++] = c;
                        state = 6;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: caractere de escape nao reconhecido: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            case 10:
                switch (c) {
                    case '"':
                    case '\\':
                        buffer[j++] = c;
                        state = 7;
                    break;

                    default:
                        fprintf(stderr, "Erro no arquivo de gramatica: caractere de escape nao reconhecido: '%c' (linha %d).\n", c, line_index);
                        exit(1);
                    break;
                }
            break;

            default:
                fprintf(stderr, "Erro: gramatica alcancou estado desconhecido.\n");
                exit(1);
            break;
        }
    }

    if (state == 8) {
        return 1;
    }
    else {
        return 0;
    }
}

// Lê as regras da gramática de um arquivo
void read_grammar(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Erro ao tentar abrir o arquivo de gramatica.\n");
        exit(1);
    }

    char line[MAX_LINE_LEN];
    int i = 1;
    while (fgets(line, MAX_LINE_LEN, file)) {
        int status = process_rule_line(line, i);
        if (status == 0) {
            fprintf(stderr, "Erro: gramatica nao terminou em estado de aceitacao (linha %d).\n", line);
            exit(1);
        }
        i++;
    }

    fclose(file);
}

// Exibe os símbolos
void print_symbols() {
    printf("Símbolos:\n");
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];
        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

            if (current_symbol->symbol_type == GS_NON_TERMINAL) {
                printf("<%s>\n", current_symbol->name);
            }
            else if (current_symbol->symbol_type == GS_TERMINAL) {
                printf("\"%s\"\n", current_symbol->name);
            }

            current = current->next;
        }
    }
}

// Exibe as regras
void print_rules() {
    printf("\nRegras:\n");
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];

        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

            if (current_symbol->symbol_type != GS_NON_TERMINAL) {
                current = current->next;
                continue;
            }

            Rule *current_rule = current_symbol->rules;
            while (current_rule != NULL) {
                printf("<%s> ::= ", current_rule->lhs->name);
                RuleNode *current_rule_node = current_rule->rhs;
                while (current_rule_node != NULL) {
                    if (current_rule_node->symbol->symbol_type) {
                        printf("\"%s\" ", current_rule_node->symbol->name);
                    }
                    else {
                        printf("<%s> ", current_rule_node->symbol->name);
                    }
                    current_rule_node = current_rule_node->next;
                }
                printf("\n");
                current_rule = current_rule->next;
            }
            current = current->next;
        }
    }
}

// Constrói o conjunto First dos não-terminais
void build_first_set() {
    int i, modified = 1;

    // Algoritmo adaptado do livro do KCL p. 168
    while (modified == 1) {
        modified = 0;
        for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
            HashMapNode *current = grammar_symbol_table->nodes[i];

            // Percorre os símbolos
            while (current) {
                GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

                // Se não for um não-terminal, pula
                if (current_symbol->symbol_type != GS_NON_TERMINAL) {
                    current = current->next;
                    continue;
                }

                Rule *current_rule = current_symbol->rules;

                // Percorre as regras
                while (current_rule) {
                    int symbol_nullable = 1;
                    RuleNode *current_rule_node = current_rule->rhs;

                    // Percorre os símbolos da regra
                    while ((current_rule_node) && (symbol_nullable == 1)) {
                        symbol_nullable = 0;
                        int j;
                        
                        // Percorre o conjunto First do símbolo da regra
                        for (j = 0; j < FIRST_FOLLOW_TABLE_SIZE; j++) {
                            HashMapNode *first_current_node = current_rule_node->symbol->first->nodes[j];
                            while (first_current_node) {
                                GrammarSymbol *first_current_symbol = (GrammarSymbol *) first_current_node->value;

                                if (strcmp(first_current_symbol->name, "") == 0) {
                                    symbol_nullable = 1;
                                }
                                else {
                                    GrammarSymbol *existing = (GrammarSymbol *) hash_map_get(current_symbol->first, first_current_symbol->name);

                                    // Verifica se o símbolo já se encontra no First
                                    if (existing == NULL) {
                                        hash_map_insert(current_symbol->first, first_current_symbol->name, first_current_symbol);
                                        modified = 1;
                                    }
                                }

                                first_current_node = first_current_node->next;
                            }
                        }

                        current_rule_node = current_rule_node->next;
                    }

                    if (symbol_nullable == 1) {
                        GrammarSymbol *existing = (GrammarSymbol *) hash_map_get(current_symbol->first, "");

                        if (existing == NULL) {
                            GrammarSymbol *empty = add_or_get_symbol("", GS_TERMINAL);
                            hash_map_insert(current_symbol->first, "", empty);
                        }
                    }

                    current_rule = current_rule->next;
                }

                current = current->next;
            }
        }
    }
}

void print_first_set() {
    printf("\nFirst:\n");
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];
        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

            if (current_symbol->symbol_type == GS_NON_TERMINAL) {
                printf("<%s>: ", current_symbol->name);
            }
            else if (current_symbol->symbol_type == GS_TERMINAL) {
                printf("\"%s\": ", current_symbol->name);
            }
            else {
                current = current->next;
                continue;
            }

            int j;
            for (j = 0; j < FIRST_FOLLOW_TABLE_SIZE; j++) {
                HashMapNode *current_first_node = current_symbol->first->nodes[j];
                while (current_first_node) {
                    GrammarSymbol *current_first_symbol = (GrammarSymbol *) current_first_node->value;
                    printf("\"%s\" ", current_first_symbol->name);
                    current_first_node = current_first_node->next;
                }
            }
            printf("\n");

            current = current->next;
        }
    }
}

// Constrói o conjunto Follow dos não-terminais
void build_follow_set() {
    int i, modified = 1;
    GrammarSymbol *eof_symbol = add_or_get_symbol("$", GS_TERMINAL);
    hash_map_insert(initial_symbol->follow, "$", eof_symbol);

    // Algoritmo adaptado do livro do KCL p. 175
    while (modified == 1) {
        modified = 0;
        for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
            HashMapNode *current = grammar_symbol_table->nodes[i];

            // Percorre os símbolos
            while (current) {
                GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

                // Se não for um não-terminal, pula
                if (current_symbol->symbol_type != GS_NON_TERMINAL) {
                    current = current->next;
                    continue;
                }

                Rule *current_rule = current_symbol->rules;

                // Percorre as regras
                while (current_rule) {
                    RuleNode *current_rule_node = current_rule->rhs;

                    // Percorre os símbolos da regra
                    while (current_rule_node) {
                        GrammarSymbol *current_rule_node_symbol = current_rule_node->symbol;

                        // Se não for um não-terminal, pula
                        if (current_rule_node_symbol->symbol_type != GS_NON_TERMINAL) {
                            current_rule_node = current_rule_node->next;
                            continue;
                        }

                        // Se for o último símbolo da regra, adiciona o Follow do lado esquerdo da regra
                        if (current_rule_node->next == NULL) {
                            int k;
                            for (k = 0; k < FIRST_FOLLOW_TABLE_SIZE; k++) {
                                HashMapNode *current_lhs_follow_node = (HashMapNode *) current_rule->lhs->follow->nodes[k];

                                while (current_lhs_follow_node) {
                                    GrammarSymbol *current_lhs_follow_symbol = (GrammarSymbol *) current_lhs_follow_node->value;
                                    GrammarSymbol *existing = hash_map_get(current_rule_node_symbol->follow, current_lhs_follow_symbol->name);

                                    if (existing == NULL) {
                                        modified = 1;
                                        hash_map_insert(current_rule_node_symbol->follow, current_lhs_follow_symbol->name, current_lhs_follow_symbol);
                                    }

                                    current_lhs_follow_node = current_lhs_follow_node->next;
                                }
                            }
                        }
                        else {
                            GrammarSymbol *next_symbol = current_rule_node->next->symbol;
                            int j;
                        
                            // Percorre o conjunto First do símbolo da regra
                            for (j = 0; j < FIRST_FOLLOW_TABLE_SIZE; j++) {
                                HashMapNode *first_current_node = next_symbol->first->nodes[j];
                                while (first_current_node) {
                                    GrammarSymbol *first_current_symbol = (GrammarSymbol *) first_current_node->value;

                                    if (strcmp(first_current_symbol->name, "") == 0) {
                                        // Se for anulável, adiciona o follow do símbolo
                                        int k;
                                        for (k = 0; k < FIRST_FOLLOW_TABLE_SIZE; k++) {
                                            HashMapNode *current_follow_node = (HashMapNode *) next_symbol->follow->nodes[k];

                                            while (current_follow_node) {
                                                GrammarSymbol *current_follow_symbol = (GrammarSymbol *) current_follow_node->value;
                                                GrammarSymbol *existing = hash_map_get(current_rule_node_symbol->follow, current_follow_symbol->name);

                                                if (existing == NULL) {
                                                    modified = 1;
                                                    hash_map_insert(current_rule_node_symbol->follow, current_follow_symbol->name, current_follow_symbol);
                                                }

                                                current_follow_node = current_follow_node->next;
                                            }
                                        }
                                    }
                                    else {
                                        // Adiciona o símbolo ao Follow
                                        GrammarSymbol *existing = hash_map_get(current_rule_node_symbol->follow, first_current_symbol->name);

                                        if (existing == NULL) {
                                            modified = 1;
                                            hash_map_insert(current_rule_node_symbol->follow, first_current_symbol->name, first_current_symbol);
                                        }
                                    }

                                    first_current_node = first_current_node->next;
                                }
                            }
                        }

                        current_rule_node = current_rule_node->next;
                    }

                    current_rule = current_rule->next;
                }

                current = current->next;
            }
        }
    }
}

// Desaloca o símbolo e suas regras
void deallocate_grammar_symbol(GrammarSymbol *symbol) {
    Rule *current_rule = symbol->rules;
    while (current_rule) {
        RuleNode *current_rule_node = current_rule->rhs;
        while (current_rule_node) {
            RuleNode *next_rule_node = current_rule_node->next;
            free(current_rule_node);
            current_rule_node = next_rule_node;
        }

        Rule *next_rule = current_rule->next;
        free(current_rule);
        current_rule = next_rule;
    }

    free(symbol->name);

    if (symbol->symbol_type == GS_NON_TERMINAL) {
        deallocate_hash_map(symbol->first);
        deallocate_hash_map(symbol->follow);
    }
    else if (symbol->symbol_type == GS_TERMINAL) {
        deallocate_hash_map(symbol->first);
    }

    free(symbol);
}

// Desaloca a tabela de símbolos gramaticais e todos os símbolos
void deallocate_grammar_symbol_table() {
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];

        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;
            deallocate_grammar_symbol(current_symbol);

            current = current->next;
        }
    }

    deallocate_hash_map(grammar_symbol_table);
}

void print_follow_set() {
    printf("\nFollow:\n");
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];
        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;
            if (current_symbol->symbol_type != GS_NON_TERMINAL) {
                current = current->next;
                continue;
            }

            printf("<%s>: ", current_symbol->name);

            int j;
            for (j = 0; j < FIRST_FOLLOW_TABLE_SIZE; j++) {
                HashMapNode *current_follow_node = current_symbol->follow->nodes[j];
                while (current_follow_node) {
                    GrammarSymbol *current_first_symbol = (GrammarSymbol *) current_follow_node->value;
                    printf("\"%s\" ", current_first_symbol->name);
                    current_follow_node = current_follow_node->next;
                }
            }
            printf("\n");

            current = current->next;
        }
    }
}

// Constrói a tabela preditiva
void build_predictive_table() {
    predictive_table = allocate_hash_map(PREDICTIVE_TABLE_SIZE);

    int i;
    // Percorre os não terminais
    for (i = 0; i < GRAMMAR_SYMBOL_TABLE_SIZE; i++) {
        HashMapNode *current = grammar_symbol_table->nodes[i];

        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;

            // Verifica se é não terminal
            if (current_symbol->symbol_type != GS_NON_TERMINAL) {
                current = current->next;
                continue;
            }

            // Cria um novo hash map para cada não terminal
            HashMap *new_hash_map = allocate_hash_map(PREDICTIVE_TABLE_SIZE);

            Rule *current_rule = current_symbol->rules;
            while (current_rule) {
                GrammarSymbol *current_rule_symbol = current_rule->rhs->symbol;

                int j;
                for (j = 0; j < current_rule_symbol->first->capacity; j++) {
                    HashMapNode *current_first_node = current_rule_symbol->first->nodes[j];

                    while (current_first_node) {
                        GrammarSymbol *current_first_symbol = (GrammarSymbol *) current_first_node->value;

                        if (strcmp(current_first_symbol->name, "") == 0) {
                            int k;
                            // Percorre o Follow
                            for (k = 0; k < current_symbol->follow->capacity; k++) {
                                HashMapNode *current_follow_node = current_symbol->follow->nodes[k];

                                while (current_follow_node) {
                                    GrammarSymbol *current_follow_symbol = (GrammarSymbol *) current_follow_node->value;

                                    Rule *existing = (Rule *) hash_map_get(new_hash_map, current_follow_symbol->name);
                                    if (existing) {
                                        printf("Aviso: gramática ambigua. Nao-terminal: <%s>, terminal: \"%s\".\n", current_symbol->name, current_follow_symbol->name);
                                    }
                                    hash_map_insert(new_hash_map, current_follow_symbol->name, current_rule);

                                    current_follow_node = current_follow_node->next;
                                }
                            }
                        }
                        else {
                            Rule *existing = (Rule *) hash_map_get(new_hash_map, current_first_symbol->name);
                            if (existing) {
                                printf("Aviso: gramatica nao e LL(1). Nao-terminal: <%s>, terminal: \"%s\".\n", current_symbol->name, current_first_symbol->name);
                            }

                            hash_map_insert(new_hash_map, current_first_symbol->name, current_rule);
                        }

                        current_first_node = current_first_node->next;
                    }
                }

                current_rule = current_rule->next;
            }

            hash_map_insert(predictive_table, current_symbol->name, new_hash_map);

            current = current->next;
        }
    }
}

int main() {
    // Inicializa a tabela hash
    grammar_symbol_table = allocate_hash_map(GRAMMAR_SYMBOL_TABLE_SIZE);

    // Lê o arquivo da gramática
    read_grammar("grammar.txt");

    // Exibe os símbolos e regras
    print_symbols();
    print_rules();
    build_first_set();
    print_first_set();
    build_follow_set();
    print_follow_set();
    build_predictive_table();
    deallocate_grammar_symbol_table();

    return 0;
}
