#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"

// Bitmask para o conjunto de sincronização (suporta até 32 tokens). Cada bit diz se o token está ou não no conjunto.
typedef __uint32_t SYNC_SET;

typedef enum {
    KIND_STATEMENT,
    KIND_EXPRESSION,
    KIND_DECLARATION
} ASTNodeKind;

typedef enum {
    AST_IF_STMT,
    AST_WHILE_STMT,
    AST_RETURN_STMT,
    AST_COMPOUND_STMT,
    AST_EXPR_STMT,
    AST_BINARY_OP,
    AST_ASSIGN_OP,
    AST_INDEX,
    AST_ID,
    AST_NUM,
    AST_FUN_CALL,
    AST_VAR_DECL,
    AST_FUN_DECL,
    AST_PARAM_DECL,
    AST_TYPE,
    AST_ARRAY
} ASTNodeType;

typedef struct ASTNode ASTNode;
struct ASTNode {
    ASTNodeType node_type;
    ASTNode *child;
    ASTNode *sibling;
    int column;
    int line;
    union attribute {
        char *name;
        int value;
        TokenType operation;
        struct type_info {
            TokenType basic_type;
            int is_array;
        } type_info;
    } attribute;
};

ASTNode* create_ast_node(ASTNodeType node_type, int column, int line);
void add_ast_node_child(ASTNode *parent, ASTNode* child);
void add_ast_node_sibling(ASTNode *existing_node, ASTNode* new_node);
void deallocate_ast(ASTNode *node);

void print_indent(int spaces);
void print_ast(ASTNode *node, int current_indent);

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
