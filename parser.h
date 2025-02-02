#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"

#define AST_CHILDREN (3)

// Bitmask para o conjunto de sincronização (suporta até 32 tokens). Cada bit diz se o token está ou não no conjunto.
typedef __uint32_t SYNC_SET;

typedef enum ASTNodeKind {
    KIND_STATEMENT,
    KIND_EXPRESSION,
    KIND_DECLARATION
} ASTNodeKind;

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

typedef struct ASTNode ASTNode;
struct ASTNode {
    ASTNodeType node_type;
    ASTNode *child[AST_CHILDREN];
    ASTNode *sibling;
    DataType return_type; // usado na análise semântica
    int column;
    int line;
    union attribute {
        int value;
        OperationType operation;
        struct id {
            char *name;
            IDType id_type;
            IDType symbol_type; // usado na análise semântica
        } id;
    } attribute;
};

DataType get_token_data_type(TokenType token_type);
OperationType get_token_op_type(TokenType token_type);

ASTNode* create_ast_node(ASTNodeType node_type, int column, int line);
ASTNode* create_ast_id_node(char* name, int column, int line);
void deallocate_ast(ASTNode *node);

void print_indent(int spaces);
void print_ast(ASTNode *node, int current_indent, int has_sibling);

void synchronize(SYNC_SET sync_set);
void verify_token(SYNC_SET first_set, SYNC_SET sync_set);
void print_syntax_error();
void match(TokenType expected);

ASTNode *parse_program();
ASTNode *parse_declaration(SYNC_SET sync_set);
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
