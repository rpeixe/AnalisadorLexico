#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic_analyzer.h"
#include "parser.h"
#include "hash_map.h"

extern const char *ID_TYPE_NAMES[];
extern const char *DATA_TYPE_NAMES[];
extern const char *OP_TYPE_NAMES[];

HashMap *g_symbol_table = NULL;

void allocate_symbol_table() {
    g_symbol_table = allocate_hash_map(SYMBOL_TABLE_CAPACITY);
}

SymbolTableNode *create_symbol_table_node(char *id_name, char *scope, IDType id_type, DataType data_type, int line) {
    SymbolTableNode *new_node = (SymbolTableNode *) malloc(sizeof(SymbolTableNode));

    new_node->id_name = (char *) calloc(MAX_LEXEME_LENGTH, sizeof(char));
    strcpy(new_node->id_name, id_name);

    new_node->scope = (char *) calloc(MAX_LEXEME_LENGTH, sizeof(char));
    strcpy(new_node->scope, scope);

    new_node->id_type = id_type;
    new_node->data_type = data_type;

    new_node->lines = (LineNode *) malloc(sizeof(LineNode));
    new_node->lines->line = line;
    new_node->lines->next = NULL;

    new_node->params = NULL;

    return new_node;
}

void deallocate_symbol_node(SymbolTableNode *node) {
    free(node->id_name);
    free(node->scope);

    LineNode *current_line_node = node->lines;
    while (current_line_node != NULL) {
        LineNode *next_line_node = current_line_node->next;
        free(current_line_node);
        current_line_node = next_line_node;
    }

    ParamNode *current_param_node = node->params;
    while (current_param_node != NULL) {
        ParamNode *next_param_node = current_param_node->next;
        free(current_param_node->id_name);
        free(current_param_node);
        current_param_node = next_param_node;
    }

    free(node);
}

void deallocate_symbol_table() {
    int i;
    for (i = 0; i < SYMBOL_TABLE_CAPACITY; i++) {
        HashMapNode *current = g_symbol_table->nodes[i];
        while (current != NULL) {
            SymbolTableNode *current_node = (SymbolTableNode *) current->value;
            deallocate_symbol_node(current_node);
            current = current->next;
        }
    }

    deallocate_hash_map(g_symbol_table);
}

SymbolTableNode *insert_symbol(char *id_name, char *scope, IDType id_type, DataType data_type, int line) {
    char key[MAX_KEY_LENGTH];
    strcpy(key, id_name);
    if (strcmp(scope, "") != 0) {
        strcat(key, "_");
        strcat(key, scope);
    }

    SymbolTableNode *existing = (SymbolTableNode *) hash_map_get(g_symbol_table, key);
    if (existing) {
        if (existing->id_type == ID_FUNCTION) {
            printf("ERRO SEMÂNTICO: redeclaração da função '%s'. LINHA: %d\n", id_name, line);
        }
        else {
            printf("ERRO SEMÂNTICO: redeclaração da variável '%s'. LINHA: %d\n", id_name, line);
        }
        return NULL;
    }

    SymbolTableNode *new_node = create_symbol_table_node(id_name, scope, id_type, data_type, line);
    hash_map_insert(g_symbol_table, key, new_node);

    return new_node;
}

void insert_params(SymbolTableNode *function_symbol, ASTNode *param_list_node) {
    ASTNode *current_param_type_node = param_list_node;
    ParamNode *param_head = NULL, *param_tail = NULL;
    while (current_param_type_node != NULL) {
        DataType data_type = current_param_type_node->return_type;
        if (data_type != DATA_INT) {
            printf("ERRO SEMÂNTICO: parâmetro '%s' de tipo '%s' inválido. LINHA: %d\n",
                    current_param_type_node->child[0]->attribute.id.name, DATA_TYPE_NAMES[data_type], current_param_type_node->line);
        }
        
        ASTNode *current_param_id_node = current_param_type_node->child[0];
        IDType id_type = current_param_id_node->attribute.id.id_type;
        char *id_name = current_param_id_node->attribute.id.name;
        int id_line = current_param_id_node->line;

        ParamNode* new_param = (ParamNode *) malloc(sizeof(ParamNode));
        new_param->id_name = (char *) calloc(MAX_LEXEME_LENGTH, sizeof(char));
        new_param->data_type = data_type;
        strcpy(new_param->id_name, id_name);
        new_param->id_type = id_type;
        new_param->next = NULL;

        insert_symbol(id_name, function_symbol->id_name, id_type, data_type, id_line);

        if (param_head == NULL) {
            param_head = new_param;
        }

        if (param_tail != NULL) {
            param_tail->next = new_param;
        }

        param_tail = new_param;

        current_param_type_node = current_param_type_node->sibling;
    }

    function_symbol->params = param_head;
}

SymbolTableNode *reference_symbol(char *id_name, char *scope, int line) {
    char key[MAX_KEY_LENGTH];
    strcpy(key, id_name);
    if (strcmp(scope, "") != 0) {
        strcat(key, "_");
        strcat(key, scope);
    }

    SymbolTableNode *existing = (SymbolTableNode *) hash_map_get(g_symbol_table, key);
    if (!existing) {
        if (strcmp(scope, "") != 0) {
            // Checa o escopo global
            return reference_symbol(id_name, "", line);
        }

        printf("ERRO SEMÂNTICO: variável '%s' não declarada. LINHA: %d\n", id_name, line);
        return NULL;
    }

    // Adiciona a linha à tabela
    LineNode *line_node_tail = existing->lines;
    while (line_node_tail->next != NULL) {
        line_node_tail = line_node_tail->next;
    }

    LineNode *new_line_node = (LineNode *) malloc(sizeof(LineNode));
    new_line_node->line = line;
    new_line_node->next = NULL;

    line_node_tail->next = new_line_node;

    return existing;
}

void print_symbol_table() {
    int i;
    for (i = 0; i < SYMBOL_TABLE_CAPACITY; i++) {
        HashMapNode *current = g_symbol_table->nodes[i];
        while (current != NULL) {
            SymbolTableNode *current_node = (SymbolTableNode *) current->value;
            printf("%s;%s;%s;%s", current_node->id_name, current_node->scope, ID_TYPE_NAMES[current_node->id_type], DATA_TYPE_NAMES[current_node->data_type]);

            LineNode *current_line = current_node->lines;
            while (current_line != NULL) {
                printf(";%d", current_line->line);
                current_line = current_line->next;
            }

            printf("\n");
            current = current->next;
        }
    }
}

// Define int 'input(void) {...}' e 'void output(int x) {...}' na linha 0
void preset_functions() {
        // int input(void) {...}
        insert_symbol("input", "", ID_FUNCTION, DATA_INT, 0);

        // void output(int x) {...}
        SymbolTableNode *output_symbol = insert_symbol("output", "", ID_FUNCTION, DATA_VOID, 0);

        // Parâmetro da função output
        ASTNode *type_node = create_ast_node(AST_TYPE, 0, 0);
        type_node->return_type = DATA_INT;
        ASTNode *id_node = create_ast_id_node("x", 0, 0);
        type_node->child[0] = id_node;

        insert_params(output_symbol, type_node);
        deallocate_ast(type_node); // nó não é mais necessário
}

void semantic_analysis(ASTNode *ast) {
    preset_functions(); // adiciona 'input(void) {...}' e 'void output(int x) {...}' à tabela

    // Sempre começa com uma declaração global
    ASTNode *type_node = ast;

    while (type_node != NULL) {
        DataType data_type = type_node->return_type;
        int type_line = type_node->line;

        ASTNode *id_node = type_node->child[0];
        char *id_name = id_node->attribute.id.name;
        IDType id_type = id_node->attribute.id.id_type;
        int id_line = id_node->line;

        SymbolTableNode *id_symbol = insert_symbol(id_name, "", id_type, data_type, id_line);

        if (id_type == ID_FUNCTION) {
            // Declaração de função
            ASTNode *args_node = id_node->child[0];
            insert_params(id_symbol, args_node);

            ASTNode *body = id_node->child[1];
            analyze_node(body, id_name);
        }
        else {
            // Declaração de variável
            if (data_type != DATA_INT) {
                printf("ERRO SEMÂNTICO: tipo de variável '%s' inválido. LINHA: %d\n", DATA_TYPE_NAMES[data_type], type_line);
            }

            if (id_type == ID_ARRAY) {
                ASTNode *index_node = id_node->child[0];

                int array_size = index_node->attribute.value;
                if (array_size <= 0) {
                    printf("ERRO SEMÂNTICO: vetor deve ter tamanho maior que 0. LINHA: %d\n", id_line);
                }
            }
        }

        type_node = type_node->sibling; // Próxima declaração global
    }

    // Verifica se a última declaração é a função 'void main(void) {...}'
    ASTNode *last_declaration_node = ast;
    while (last_declaration_node->sibling != NULL) {
        last_declaration_node = last_declaration_node->sibling;
    }

    // Verifica se é do tipo void
    if (last_declaration_node->return_type != DATA_VOID) {
        printf("ERRO SEMÂNTICO: última declaração deve ser 'void main(void) {...}'. LINHA: %d\n", last_declaration_node->line);
        return;
    }

    // Verifica se é uma função e se chama 'main'
    ASTNode *last_declaration_id_node = last_declaration_node->child[0];
    if (last_declaration_id_node->attribute.id.id_type != ID_FUNCTION || (strcmp(last_declaration_id_node->attribute.id.name, "main") != 0)) {
        printf("ERRO SEMÂNTICO: última declaração deve ser 'void main(void) {...}'. LINHA: %d\n", last_declaration_node->line);
        return;
    }

    // Verifica se não tem parâmetros
    if (last_declaration_id_node->child[0] != NULL) {
        printf("ERRO SEMÂNTICO: última declaração deve ser 'void main(void) {...}'. LINHA: %d\n", last_declaration_node->line);
        return;
    }
}

void analyze_node(ASTNode *node, char *scope) {
    SymbolTableNode *function_node = (SymbolTableNode *) hash_map_get(g_symbol_table, scope);
    if (!function_node) {
        printf("Erro interno\n");
        exit(1);
    }

    switch(node->node_type) {
        case AST_IF:
            analyze_node(node->child[0], scope);
            analyze_node(node->child[1], scope);
            if (node->child[2]) {
                analyze_node(node->child[2], scope);
            }
        break;

        case AST_WHILE:
            analyze_node(node->child[0], scope);
            analyze_node(node->child[1], scope);
        break;

        case AST_RETURN:
            if (node->child[0]) {
                analyze_node(node->child[0], scope);
                DataType returned_expression_type = node->child[0]->return_type;

                if (function_node->data_type == DATA_VOID) {
                    printf("ERRO SEMÂNTICO: função de tipo VOID não deve retornar valor. LINHA: %d\n", node->line);
                }
                else if (returned_expression_type != DATA_INT) {
                    printf("ERRO SEMÂNTICO: tipo retornado inválido: '%s'. LINHA: %d\n", DATA_TYPE_NAMES[returned_expression_type], node->line);
                }
            }
            else if (function_node->data_type == DATA_INT) {
                printf("ERRO SEMÂNTICO: função de tipo 'INT' deve retornar valor. LINHA: %d\n", node->line);
            }
        break;

        case AST_OP:
        {
            ASTNode *left_operand_node = node->child[0];
            ASTNode *right_operand_node = node->child[1];

            if (!left_operand_node) {
                printf("Erro: operador sem operando esquerdo\n");
                exit(1);
            }
            if (!right_operand_node) {
                printf("Erro: operador sem operando direito\n");
                exit(1);
            }

            analyze_node(left_operand_node, scope);
            analyze_node(right_operand_node, scope);

            DataType left_node_type = left_operand_node->return_type;
            DataType right_node_type = right_operand_node->return_type;

            node->return_type = DATA_INT;

            // Verifica tipos de dados
            if (left_node_type != DATA_INT || right_node_type != DATA_INT) {
                node->return_type = DATA_ERROR;
                printf("ERRO SEMÂNTICO: operação '%s' inválida entre operandos de tipo '%s' e '%s'. LINHA: %d\n",
                        OP_TYPE_NAMES[node->attribute.operation], DATA_TYPE_NAMES[left_node_type], DATA_TYPE_NAMES[right_node_type], node->line);
            }

            // Verifica aritmética de ponteiros
            if (left_operand_node->node_type == AST_ID) {
                if (left_operand_node->attribute.id.id_type == ID_VAR && left_operand_node->attribute.id.symbol_type == ID_ARRAY) {
                    node->return_type = DATA_ERROR;
                    printf("ERRO SEMÂNTICO: operações com vetores não indexados não são permitidas. LINHA: %d\n", node->line);
                }
                else if (left_operand_node->attribute.id.id_type == ID_VAR && left_operand_node->attribute.id.symbol_type == ID_FUNCTION) {
                    node->return_type = DATA_ERROR;
                    printf("ERRO SEMÂNTICO: operações com ponteiros de função não são permitidas. LINHA: %d\n", node->line);
                }
            }
            else if (right_operand_node->node_type == AST_ID) {
                if (right_operand_node->attribute.id.id_type == ID_VAR && right_operand_node->attribute.id.symbol_type == ID_ARRAY) {
                    node->return_type = DATA_ERROR;
                    printf("ERRO SEMÂNTICO: operações com vetores não indexados não são permitidas. LINHA: %d\n", node->line);
                }
                else if (right_operand_node->attribute.id.id_type == ID_VAR && right_operand_node->attribute.id.symbol_type == ID_FUNCTION) {
                    node->return_type = DATA_ERROR;
                    printf("ERRO SEMÂNTICO: operações com ponteiros de função não são permitidas. LINHA: %d\n", node->line);
                }
            }
        }
        break;

        case AST_ID:
        {
            // Pode ser variável, vetor ou chamada de função
            char *id_name = node->attribute.id.name;
            IDType id_type = node->attribute.id.id_type;
            int id_line = node->line;

            SymbolTableNode *symbol = reference_symbol(id_name, scope, id_line);
            if (!symbol) {
                // Variável não declarada
                node->return_type = DATA_ERROR;
                if (node->child[0]) {
                    analyze_node(node->child[0], scope);
                }
                break;
            }

            node->return_type = symbol->data_type;
            node->attribute.id.symbol_type = symbol->id_type;

            if (id_type == ID_FUNCTION) {
                ASTNode *args_node = node->child[0];

                if (symbol->id_type != ID_FUNCTION) {
                    printf("ERRO SEMÂNTICO: tentando invocar uma variável que não é função. LINHA: %d\n", node->line);
                    if (args_node) {
                        analyze_node(args_node, scope);
                    }
                }
                else {
                    analyze_args(symbol, args_node, scope, id_line);
                }
            }
            else if (id_type == ID_ARRAY) {
                ASTNode *index_node = node->child[0];

                if (index_node == NULL) {
                    printf("Erro de construção da AST: array sem índice.\n");
                    exit(1);
                }
                
                analyze_node(index_node, scope);
            }
        }
        break;

        case AST_NUM:
            node->return_type = DATA_INT;
        break;
        
        case AST_TYPE:
        {
            // Declaração de variável
            DataType data_type = node->return_type;
            int type_line = node->line;

            ASTNode *declared_id_node = node->child[0];

            if (!declared_id_node) {
                printf("Erro de construção da AST: declaração sem ID.\n");
                exit(1);
            }

            char *declared_id_name = declared_id_node->attribute.id.name;
            IDType declared_id_type = declared_id_node->attribute.id.id_type;
            int declared_id_line = declared_id_node->line;

            insert_symbol(declared_id_name, scope, declared_id_type, data_type, declared_id_line);

            if (data_type != DATA_INT) {
                printf("ERRO SEMÂNTICO: tipo de variável '%s' inválido. LINHA: %d\n", DATA_TYPE_NAMES[data_type], type_line);
            }

            if (declared_id_type == ID_ARRAY) {
                ASTNode *index_node = declared_id_node->child[0];

                if (!declared_id_node->child[0]) {
                    printf("Erro de construção da AST: array sem índice.\n");
                    exit(1);
                }
                
                if (index_node->node_type == AST_NUM) {
                    int array_size = index_node->attribute.value;
                    if (array_size <= 0) {
                        printf("ERRO SEMÂNTICO: vetor deve ter tamanho maior que 0. LINHA: %d\n", declared_id_line);
                    }
                }

                analyze_node(index_node, scope);
            }
        }
        break;
    }

    if (node->sibling) {
        analyze_node(node->sibling, scope);
    }
}

void analyze_args(SymbolTableNode *function_symbol, ASTNode *args_node, char *scope, int function_line) {
    ParamNode *current_param = function_symbol->params;
    ASTNode *current_arg_node = args_node;
    int count = 0;

    if (current_arg_node != NULL) {
        analyze_node(current_arg_node, scope); // analisa os argumentos individualmente
    }

    while (current_arg_node != NULL && current_param != NULL) {
        // Pode ver variável, vetor, ativação, número ou operação
        count++;
        DataType arg_data_type = current_arg_node->return_type;
        int arg_line = current_arg_node->line;

        if (current_arg_node->node_type == AST_ID) {
            IDType arg_id_type = current_arg_node->attribute.id.id_type;
            IDType arg_symbol_type = current_arg_node->attribute.id.symbol_type;

            // Se for um vetor, verifica se está indexado
            int is_indexed  = 0;
            if (arg_id_type == ID_ARRAY && current_arg_node->child[0] != NULL) {
                is_indexed = 1;
            }

            if (arg_symbol_type == ID_FUNCTION && arg_id_type == ID_VAR) {
                // Função sem parênteses
                printf("ERRO SEMÂNTICO: argumento %d é um ponteiro de função. LINHA: %d\n", count, arg_line);
            }
            if (arg_symbol_type == ID_VAR && current_param->id_type == ID_ARRAY) {
                // Passando variável simples ao invés de vetor
                printf("ERRO SEMÂNTICO: argumento %d é uma variável simples, mas era esperado um vetor. LINHA: %d\n", count, arg_line);
            }
            else if (arg_symbol_type == ID_ARRAY && is_indexed == 1 && current_param->id_type == ID_ARRAY) {
                // Vetor indexado é avaliado como variável simples
                printf("ERRO SEMÂNTICO: argumento %d é uma variável simples, mas era esperado um vetor. LINHA: %d\n", count, arg_line);
            }
            else if (arg_symbol_type == ID_ARRAY && is_indexed == 0 && current_param->id_type == ID_VAR) {
                // Passando vetor não indexado ao invés de variável simples
                printf("ERRO SEMÂNTICO: argumento %d é um vetor, mas era esperada uma variável simples. LINHA: %d\n", count, arg_line);
            }
        }

        if (arg_data_type != current_param->data_type) {
            printf("ERRO SEMÂNTICO: argumento %d de tipo inválido (esperava: '%s', encontrou: '%s'). LINHA: %d\n",
                    count, DATA_TYPE_NAMES[current_param->data_type], DATA_TYPE_NAMES[arg_data_type], arg_line);
        }

        current_param = current_param->next;
        current_arg_node = current_arg_node->sibling;
    }

    if (current_param != NULL) {
        printf("ERRO SEMÂNTICO: faltam argumentos para a chamada da função '%s'. LINHA: %d\n", function_symbol->id_name, function_line);
    }
    else if (current_arg_node != NULL) {
        printf("ERRO SEMÂNTICO: argumentos demais para a chamada da função '%s'. LINHA: %d\n", function_symbol->id_name, function_line);
    }
}
