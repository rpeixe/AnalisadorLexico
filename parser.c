#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "parser.h"
#include "hash_map.h"

#define MAX_LINE_LEN (256)
#define GRAMMAR_SYMBOL_HASH_SIZE (100)

HashMap *symbol_table;

// Adiciona um símbolo à tabela hash
GrammarSymbol *add_or_get_symbol(const char *name, int is_terminal) {
    GrammarSymbol *existing = (GrammarSymbol *) hash_map_get(symbol_table, name);
    if (existing) {
        return existing; // Retorna o símbolo existente se já estiver na tabela
    }

    // Cria um novo símbolo
    GrammarSymbol *new_symbol = (GrammarSymbol *) malloc(sizeof(GrammarSymbol));
    new_symbol->name = (char *) calloc(MAX_KEY_LEN, sizeof(char));
    strcpy(new_symbol->name, name);
    new_symbol->is_terminal = is_terminal;
    new_symbol->rules = NULL;

    // Insere na tabela hash
    hash_map_insert(symbol_table, name, new_symbol);

    return new_symbol;
}

int process_rule_line(const char *line, int line_index) {
    int i = 0, j = 0, state = 0;
    char c, buffer[MAX_KEY_LEN];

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
                        lhs = add_or_get_symbol(buffer, 0);
                        new_rule->lhs = lhs;
                        new_rule->next = lhs->rules;
                        lhs->rules = new_rule;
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
                        new_rule_node->symbol = add_or_get_symbol(buffer, 0);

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
                        new_rule_node->symbol = add_or_get_symbol(buffer, 1);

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
        perror("Erro ao abrir o arquivo");
        exit(1);
    }

    char line[MAX_LINE_LEN];
    int i = 1;
    while (fgets(line, MAX_LINE_LEN, file)) {
        int status = process_rule_line(line, i);
        if (status == 0) {
            fprintf(stderr, "Erro: gramatica nao terminou em estado de aceitacao");
        }
        i++;
    }

    fclose(file);
}

// Exibe os símbolos
void print_symbols() {
    printf("Símbolos:\n");
    for (int i = 0; i < GRAMMAR_SYMBOL_HASH_SIZE; i++) {
        HashMapNode *current = symbol_table->nodes[i];
        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;
            printf("%s (%s)\n", current_symbol->name, current_symbol->is_terminal ? "Terminal" : "Não-terminal");
            current = current->next;
        }
    }
}

// Exibe as regras
void print_rules() {
    printf("\nRegras:\n");
    int i;
    for (i = 0; i < GRAMMAR_SYMBOL_HASH_SIZE; i++) {
        HashMapNode *current = symbol_table->nodes[i];
        while (current) {
            GrammarSymbol *current_symbol = (GrammarSymbol *) current->value;
            if (current_symbol->is_terminal == 0) {
                Rule *current_rule = current_symbol->rules;
                while (current_rule != NULL) {
                    printf("<%s> ::= ", current_rule->lhs->name);
                    RuleNode *current_rule_node = current_rule->rhs;
                    while (current_rule_node != NULL) {
                        if (current_rule_node->symbol->is_terminal) {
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
            }
            current = current->next;
        }
    }
}

int main() {
    // Inicializa a tabela hash
    symbol_table = allocate_hash_map(GRAMMAR_SYMBOL_HASH_SIZE);

    // Lê o arquivo da gramática
    read_grammar("grammar.txt");

    // Exibe os símbolos e regras
    print_symbols();
    print_rules();

    return 0;
}
