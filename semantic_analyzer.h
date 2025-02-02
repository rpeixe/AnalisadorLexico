#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "scanner.h"
#include "parser.h"

#define SYMBOL_TABLE_CAPACITY (256)

typedef struct LineNode LineNode;
typedef struct ParamNode ParamNode;

struct LineNode {
    int line;
    LineNode *next;
};

struct ParamNode{
    char *id_name;
    IDType id_type; // Variável simples ou array
    DataType data_type;
    ParamNode *next;
};

typedef struct SymbolTableNode {
    char *id_name;
    char *scope;
    IDType id_type;
    DataType data_type;
    LineNode *lines;
    ParamNode *params;
} SymbolTableNode;

void allocate_symbol_table();
SymbolTableNode *create_symbol_table_node(char *id_name, char *scope, IDType id_type, DataType data_type, int line);
void deallocate_symbol_node(SymbolTableNode *node);
void deallocate_symbol_table();
SymbolTableNode *insert_symbol(char *id_name, char *scope, IDType id_type, DataType data_type, int line);
void insert_params(SymbolTableNode *function_symbol, ASTNode *param_list_node);
SymbolTableNode *reference_symbol(char *id_name, char *scope, int line);
void print_symbol_table();
void semantic_analysis(ASTNode *ast);
void analyze_node(ASTNode *node, char *scope);
void analyze_args(SymbolTableNode *function_symbol, ASTNode *args_node, char *scope, int function_line);

#endif // SEMANTIC_ANALYZER_H
