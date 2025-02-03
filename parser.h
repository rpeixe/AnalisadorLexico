// Arquivo responsável pela análise sintática descendente recursiva (sem recuperação de erro)

#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"

#define AST_CHILDREN (3) // Número máximo de filhos diretos de cada nó (cada filho ainda pode ter n irmãos)

// Enums de tipo

typedef enum ASTNodeType {
    AST_IF,
    AST_WHILE,
    AST_RETURN,
    AST_OP,
    AST_ID,
    AST_NUM,
    AST_TYPE
} ASTNodeType;

typedef enum IDType {
    ID_VAR,
    ID_ARRAY,
    ID_FUNCTION
} IDType;

typedef enum DataType {
    DATA_ERROR,
    DATA_INT,
    DATA_VOID
} DataType;

typedef enum OperationType {
    OP_ERROR,
    OP_PLUS,
    OP_MINUS,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_LESSER,
    OP_LESSER_EQUAL,
    OP_GREATER,
    OP_GREATER_EQUAL,
    OP_EQUAL,
    OP_NOT_EQUAL,
    OP_ASSIGN,
} OperationType;

// Nó de árvore sintática abstrata
typedef struct ASTNode ASTNode;
struct ASTNode {
    ASTNodeType node_type;
    ASTNode *child[AST_CHILDREN];
    ASTNode *sibling;
    DataType return_type;
    int column;
    int line;
    union attribute {
        int value;
        OperationType operation;
        struct id {
            char *name;
            IDType id_type; // Variável, vetor ou função
            IDType symbol_type; // Tipo de dados do nome da tabela de símbolos
        } id;
    } attribute;
};

// Vetores para conversão de tipos (enum) para strings

extern const char *AST_NAMES[]; // Converte de ASTNodeType para string
extern const char *ID_TYPE_NAMES[]; // Converte de IDType para string
extern const char *DATA_TYPE_NAMES[]; // Converte de DataType para string
extern const char *OP_TYPE_NAMES[]; // Converte de OperationType para string

// Funções para conversão de tipos

DataType get_token_data_type(TokenType token_type); // Converte de TokenType para DataType
OperationType get_token_op_type(TokenType token_type); // Converte de TokenType para OperationType

// Funções para gerenciamento de memória

ASTNode* create_ast_node(ASTNodeType node_type, int column, int line);
ASTNode* create_ast_id_node(char* name, int column, int line);
void deallocate_ast(ASTNode *node);

// Funções para imprimir a árvore sintática

void print_indent(int spaces);
void print_ast(ASTNode *node, int current_indent, int has_sibling);

// Funções para verificação e tratamento de erros

void syntax_error();
void match(TokenType expected);

// Funções para análise sintática descendente recursiva

ASTNode *parse_program();
ASTNode *parse_declaration();
ASTNode *parse_var_declaration();
ASTNode *parse_params();
ASTNode *parse_param();
ASTNode *parse_compound_stmt();
ASTNode *parse_local_declarations();
ASTNode *parse_statement_list();
ASTNode *parse_statement();
ASTNode *parse_expression_stmt();
ASTNode *parse_selection_stmt();
ASTNode *parse_iteration_stmt();
ASTNode *parse_return_stmt();
ASTNode *parse_expression();
ASTNode *parse_var();
ASTNode *parse_simple_expression();
ASTNode *parse_additive_expression();
ASTNode *parse_term();
ASTNode *parse_factor();
ASTNode *parse_args();

#endif // PARSER_H
