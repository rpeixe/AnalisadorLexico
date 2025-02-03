// Arquivo responsável pela análise semântica

#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "scanner.h"
#include "parser.h"

#define SYMBOL_TABLE_CAPACITY (128) // Capacidade do HashMap da tabela de símbolos

// Lista ligada de linhas da tabela de símbolos
typedef struct LineNode LineNode;
struct LineNode {
    int line;
    LineNode *next;
};

// Lista ligada de parâmetros de função da tabela de símbolos
typedef struct ParamNode ParamNode;
struct ParamNode{
    char *id_name;
    IDType id_type; // Variável simples ou vetor
    DataType data_type;
    ParamNode *next;
};

// Entrada da tabela de símbolos
typedef struct SymbolTableNode {
    char *id_name;
    char *scope;
    IDType id_type; // Variável, vetor ou função
    DataType data_type;
    LineNode *lines; // Lista ligada de linhas onde a variável foi referenciada
    ParamNode *params; // Lista ligada de parâmetros, caso o símbolo seja uma função
} SymbolTableNode;

// Variáveis globais

extern HashMap *g_symbol_table; // Tabela de símbolos

// Funções para gerenciamento de memória da tabela de símbolos

void allocate_symbol_table();
SymbolTableNode *create_symbol_table_node(char *id_name, char *scope, IDType id_type, DataType data_type, int line);
void deallocate_symbol_node(SymbolTableNode *node);
void deallocate_symbol_table();

// Funções para inserir, buscar ou imprimir símbolos na tabela

SymbolTableNode *insert_symbol(char *id_name, char *scope, IDType id_type, DataType data_type, int line);
void insert_params(SymbolTableNode *function_symbol, ASTNode *param_list_node);
SymbolTableNode *reference_symbol(char *id_name, char *scope, int line);
void print_symbol_table();

// Funções da análise semântica

void semantic_analysis(ASTNode *ast);
void analyze_node(ASTNode *node, char *scope);
void analyze_args(SymbolTableNode *function_symbol, ASTNode *args_node, char *scope, int function_line);

#endif // SEMANTIC_ANALYZER_H
