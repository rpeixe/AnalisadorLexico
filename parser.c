#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "scanner.h"

extern Token *g_current_token;
extern const char *TOKEN_NAMES[];

// Macros para manipulação do bitmask
#define EMPTY_SET (0)
#define CREATE_SET(token) (1U << (token))
#define ADD_TO_SET(set, token) ((set) |= (1U << (token)))
#define IS_IN_SET(set, token) ((set) & (1U << (token)))
#define COMBINE_SYNC_SETS(set1, set2) ((set1) | (set2))

const char *AST_NAMES[] = {
    "IF_STMT",
    "WHILE_STMT",
    "RETURN_STMT",
    "COMPOUND_STMT",
    "EXPR_STMT",
    "BINARY_OP",
    "ASSIGN_OP",
    "INDEX",
    "ID",
    "NUM",
    "FUN_CALL",
    "VAR_DECL",
    "FUN_DECL",
    "PARAM_DECL",
    "TYPE",
    "ARRAY"
};

ASTNode* create_ast_node(ASTNodeType node_type, int column, int line) {
    ASTNode* node = (ASTNode *) malloc(sizeof(ASTNode));
    node->node_type = node_type;
    node->column = column;
    node->line = line;
    node->child = NULL;
    node->sibling = NULL;
    return node;
}

ASTNode* create_ast_id_node(char* name, int column, int line) {
    ASTNode *id_node = create_ast_node(AST_ID, column, line);
    
    char *id = (char *) malloc(sizeof(LEXEME_MAX_LENGTH));
    strcpy(id, g_current_token->lexeme);
    id_node->attribute.name = id;

    return id_node;
}

void add_ast_node_child(ASTNode *parent, ASTNode* child) {
    if (parent->child == NULL) {
        parent->child = child;
    }
    else {
        ASTNode* previous_sibling = parent->child;

        while (previous_sibling->sibling != NULL) {
            previous_sibling = previous_sibling->sibling;
        }

        previous_sibling->sibling = child;
    }
}

void add_ast_node_sibling(ASTNode *existing_node, ASTNode* new_node) {
    if (existing_node->sibling == NULL) {
        existing_node->sibling = new_node;
    }
    else {
        ASTNode* previous_sibling = existing_node->sibling;

        while (previous_sibling->sibling != NULL) {
            previous_sibling = previous_sibling->sibling;
        }

        previous_sibling->sibling = new_node;
    }
}

void deallocate_ast(ASTNode *node) {
    if (node == NULL) {
        return;
    }

    if (node->sibling != NULL) {
        deallocate_ast(node->sibling);
    }

    if (node->child != NULL) {
        deallocate_ast(node->child);
    }

    free(node);
}

void print_indent(int spaces) {
    int i;
    for (i = 0; i < spaces; i++) {
        printf(" ");
    }
}

void print_ast(ASTNode *node, int current_indent) {
    if (node == NULL) {
        return;
    }

    print_indent(current_indent);

    printf("%s", AST_NAMES[node->node_type]);

    switch (node->node_type) {
        case AST_BINARY_OP:
            printf(": \"%s\"", TOKEN_NAMES[node->attribute.operation]);
        break;

        case AST_TYPE:
            printf(": \"%s", TOKEN_NAMES[node->attribute.type_info.basic_type]);
            if (node->attribute.type_info.is_array) {
                printf("[]\"");
            }
            else {
                printf("\"");
            }
        break;

        case AST_ID:
            printf(": \"%s\"", node->attribute.name);
        break;

        case AST_NUM:
            printf(": \"%d\"", node->attribute.value);
        break;

        default:
        break;
    }

    if (node->child != NULL) {
        printf(" (\n");
        print_ast(node->child, current_indent + 2);
        print_indent(current_indent);
        printf(")");
    }
    
    if (node->sibling != NULL) {
        printf(",\n");
        print_ast(node->sibling, current_indent);
    }
    else {
        printf("\n");
    }
}

SYNC_SET create_sync_set(TokenType tokens[], int count) {
    SYNC_SET set = EMPTY_SET;
    int i;

    for (i = 0; i < count; i++) {
        ADD_TO_SET(set, tokens[i]);
    }

    return set;
}

// Modo pânico
void synchronize(SYNC_SET sync_set) {
    ADD_TO_SET(sync_set, TOKEN_EOF);
    while (!IS_IN_SET(sync_set, g_current_token->token_type)) {
        get_next_token();
    }
}

void verify_token(SYNC_SET first_set, SYNC_SET sync_set) {
    if (!IS_IN_SET(first_set, g_current_token->token_type)) {
        print_syntax_error();
        synchronize(COMBINE_SYNC_SETS(first_set, sync_set));
    }
}

void print_syntax_error() {
    printf("ERRO SINTATICO: \"%s\" INVALIDO [linha: %d], COLUNA: %d.\n", TOKEN_NAMES[g_current_token->token_type], g_current_token->line, g_current_token->column);
}

void match(TokenType expected) {
    if (g_current_token->token_type == expected) {
        get_next_token();
    }
    else {
        print_syntax_error();
    }
}

ASTNode *parse_program() {
    ASTNode *root_node = NULL;

    SYNC_SET first_set = CREATE_SET(TOKEN_INT);
    ADD_TO_SET(first_set, TOKEN_VOID);

    SYNC_SET follow_set = CREATE_SET(TOKEN_EOF);

    verify_token(first_set, follow_set);
    if (!IS_IN_SET(first_set, g_current_token->token_type)) {
        return NULL;
    }

    root_node = parse_declaration(COMBINE_SYNC_SETS(first_set, follow_set));
    if (root_node == NULL) {
        return NULL;
    }

    while (g_current_token->token_type == TOKEN_INT || g_current_token->token_type == TOKEN_VOID) {
        ASTNode *new_node = parse_declaration(COMBINE_SYNC_SETS(first_set, follow_set));
        if (new_node == NULL) {
            continue;
        }

        add_ast_node_sibling(root_node, new_node);
    }

    verify_token(follow_set, EMPTY_SET);

    return root_node;
}

ASTNode *parse_declaration(SYNC_SET sync_set) {
    // Deve ser escrita explicitamente devido a <type_specifier> "ID" serem compartilhados
    ASTNode *root_node = NULL, *type_node;

    SYNC_SET first_set = CREATE_SET(TOKEN_INT);
    ADD_TO_SET(first_set, TOKEN_VOID);

    verify_token(first_set, sync_set);
    if (!IS_IN_SET(first_set, g_current_token->token_type)) {
        return NULL;
    }

    int starting_column, starting_line;
    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch (g_current_token->token_type) {
        case TOKEN_INT:
        case TOKEN_VOID:
            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);

            type_node->attribute.type_info.basic_type = g_current_token->token_type;
            type_node->attribute.type_info.is_array = 0;

            match(g_current_token->token_type);
        break;

        default:
            print_syntax_error();
        break;
    }

    SYNC_SET id_set = CREATE_SET(TOKEN_IDENTIFIER);
    verify_token(id_set, sync_set);
    if (!IS_IN_SET(id_set, g_current_token->token_type)) {
        free(type_node);
        return NULL;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, g_current_token->column, g_current_token->line);

    match(TOKEN_IDENTIFIER);

    SYNC_SET dec_tail_first_set = CREATE_SET(TOKEN_LEFT_PAREN);
    ADD_TO_SET(dec_tail_first_set, TOKEN_LEFT_BRACKET);
    ADD_TO_SET(dec_tail_first_set, TOKEN_SEMICOLON);
    verify_token(dec_tail_first_set, sync_set);
    if (!IS_IN_SET(dec_tail_first_set, g_current_token->token_type)) {
        free(type_node);
        free(id_node);
        return NULL;
    }

    if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
        // Declaração de função
        root_node = create_ast_node(AST_FUN_DECL, starting_column, starting_line);

        add_ast_node_child(root_node, type_node);
        add_ast_node_child(root_node, id_node);

        match(TOKEN_LEFT_PAREN);
        ASTNode *params = parse_params();
        add_ast_node_child(root_node, params);
        match(TOKEN_RIGHT_PAREN);

        ASTNode *compound_stmt = parse_compound_stmt();
        add_ast_node_child(root_node, compound_stmt);
    }
    else {
        // Declaração de variável
        root_node = create_ast_node(AST_VAR_DECL, starting_column, starting_line);

        add_ast_node_child(root_node, type_node);
        add_ast_node_child(root_node, id_node);

        if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
            // Declaração de vetor
            type_node->attribute.type_info.is_array = 1;

            match(TOKEN_LEFT_BRACKET);

            ASTNode *num_node = create_ast_node(AST_NUM, starting_column, starting_line);

            num_node->attribute.value = atoi(g_current_token->lexeme);
            add_ast_node_child(root_node, num_node);

            match(TOKEN_NUMBER);

            match(TOKEN_RIGHT_BRACKET);
        }

        match(TOKEN_SEMICOLON);
    }

    return root_node;
}

ASTNode *parse_var_declaration() {
    ASTNode *root_node, *type_node;
    TokenType return_type;

    int starting_column, starting_line;
    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch(g_current_token->token_type) {
        case TOKEN_INT:
        case TOKEN_VOID:
            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);

            return_type = g_current_token->token_type;
            type_node->attribute.type_info.basic_type = return_type;
            type_node->attribute.type_info.is_array = 0;

            match(g_current_token->token_type);
        break;

        default:
            print_syntax_error();
        break;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, g_current_token->column, g_current_token->line);

    match(TOKEN_IDENTIFIER);

    root_node = create_ast_node(AST_VAR_DECL, starting_column, starting_line);
    
    add_ast_node_child(root_node, type_node);
    add_ast_node_child(root_node, id_node);

    if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
        // Declaração de vetor
        type_node->attribute.type_info.is_array = 1;

        match(TOKEN_LEFT_BRACKET);

        ASTNode *num_node = create_ast_node(AST_NUM, starting_column, starting_line);
        
        num_node->attribute.value = atoi(g_current_token->lexeme);
        add_ast_node_child(root_node, num_node);

        match(TOKEN_NUMBER);

        match(TOKEN_RIGHT_BRACKET);
    }

    match(TOKEN_SEMICOLON);

    return root_node;
}

// Cobre as regras <params> e <param_list>
ASTNode *parse_params() {
    ASTNode *root_node = NULL;

    int starting_column, starting_line;
    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch (g_current_token->token_type) {
        case TOKEN_INT:
            root_node = create_ast_node(AST_PARAM_DECL, starting_column, starting_line);

            ASTNode *type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            type_node->attribute.operation = g_current_token->token_type;
            type_node->attribute.type_info.is_array = 0;

            match(TOKEN_INT);

            ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);

            match(TOKEN_IDENTIFIER);

            add_ast_node_child(root_node, type_node);
            add_ast_node_child(root_node, id_node);

            if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                type_node->attribute.type_info.is_array = 1;

                match(TOKEN_LEFT_BRACKET);
                match(TOKEN_RIGHT_BRACKET);
            }
        break;

        case TOKEN_VOID:
            starting_column = g_current_token->column;
            starting_line = g_current_token->line;
            TokenType return_type = g_current_token->token_type;

            match(TOKEN_VOID);

            if (g_current_token->token_type == TOKEN_RIGHT_PAREN) {
                return root_node;
            }

            root_node = create_ast_node(AST_PARAM_DECL, starting_line, starting_line);

            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            type_node->attribute.operation = return_type;
            type_node->attribute.type_info.is_array = 0;

            match(TOKEN_IDENTIFIER);

            add_ast_node_child(root_node, type_node);
            add_ast_node_child(root_node, id_node);

            if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                type_node->attribute.type_info.is_array = 1;

                match(TOKEN_LEFT_BRACKET);
                match(TOKEN_RIGHT_BRACKET);
            }
        break;

        default:
            print_syntax_error();
        break;
    }

    while (g_current_token->token_type == TOKEN_COMMA) {
        match(TOKEN_COMMA);
        ASTNode *param_node = parse_param();
        add_ast_node_sibling(root_node, param_node);
    }

    return root_node;
}

ASTNode *parse_param() {
    ASTNode *root_node, *type_node;
    int starting_column, starting_line;
    TokenType return_type;

    switch(g_current_token->token_type) {
        case TOKEN_INT:
        case TOKEN_VOID:
            starting_column = g_current_token->column;
            starting_line = g_current_token->line;
            return_type = g_current_token->token_type;

            root_node = create_ast_node(AST_PARAM_DECL, starting_column, starting_line);

            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            type_node->attribute.operation = return_type;
            type_node->attribute.type_info.is_array = 0;

            match(g_current_token->token_type);
        break;

        default:
            print_syntax_error();
        break;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);

    match(TOKEN_IDENTIFIER);

    add_ast_node_child(root_node, type_node);
    add_ast_node_child(root_node, id_node);

    if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
        type_node->attribute.type_info.is_array = 1;
        match(TOKEN_LEFT_BRACKET);
        match(TOKEN_RIGHT_BRACKET);
    }

    return root_node;
}

// Cobre as regras <parse_compound_stmt>, <local_declarations> e <statement_list>
ASTNode *parse_compound_stmt() {
    ASTNode *root_node;
    
    root_node = create_ast_node(AST_COMPOUND_STMT, g_current_token->column, g_current_token->line);

    match(TOKEN_LEFT_BRACE);

    ASTNode *local_decl_node = parse_local_declarations();
    ASTNode *statement_list_node = parse_statement_list();

    add_ast_node_child(root_node, local_decl_node);
    add_ast_node_child(root_node, statement_list_node);

    match(TOKEN_RIGHT_BRACE);

    return root_node;
}

ASTNode *parse_local_declarations() {
    ASTNode *root_node = NULL;

    while (g_current_token->token_type == TOKEN_INT || g_current_token->token_type == TOKEN_VOID) {
        ASTNode *var_declaration_node = parse_var_declaration();

        if (root_node == NULL) {
            root_node = var_declaration_node;
        }
        else {
            add_ast_node_sibling(root_node, var_declaration_node);
        }
    }

    return root_node;
}

ASTNode *parse_statement_list() {
    ASTNode *root_node = NULL;

    while (
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER ||
        g_current_token->token_type == TOKEN_SEMICOLON ||
        g_current_token->token_type == TOKEN_LEFT_PAREN ||
        g_current_token->token_type == TOKEN_LEFT_BRACKET ||
        g_current_token->token_type == TOKEN_IF ||
        g_current_token->token_type == TOKEN_WHILE ||
        g_current_token->token_type == TOKEN_RETURN
    ) {
        ASTNode *statement_node = parse_statement();

        if (root_node == NULL) {
            root_node = statement_node;
        }
        else {
            add_ast_node_sibling(root_node, statement_node);
        }
    }

    return root_node;
}

ASTNode *parse_statement() {
    ASTNode *root_node = NULL;

    switch (g_current_token->token_type) {
        case TOKEN_IDENTIFIER:
        case TOKEN_NUMBER:
        case TOKEN_SEMICOLON:
        case TOKEN_LEFT_PAREN:
            root_node = parse_expression_stmt();
        break;

        case TOKEN_LEFT_BRACE:
            root_node = parse_compound_stmt();
        break;

        case TOKEN_IF:
            root_node = parse_selection_stmt();
        break;

        case TOKEN_WHILE:
            root_node = parse_iteration_stmt();
        break;

        case TOKEN_RETURN:
            root_node = parse_return_stmt();
        break;

        default:
            print_syntax_error();
        break;
    }

    return root_node;
}

ASTNode *parse_expression_stmt() {
    ASTNode *root_node = NULL;

    if (
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER ||
        g_current_token->token_type == TOKEN_LEFT_PAREN 
    ) {
        root_node = parse_expression();
    }
    
    match(TOKEN_SEMICOLON);

    return root_node;
}

ASTNode *parse_selection_stmt() {
    ASTNode *root_node;

    root_node = create_ast_node(AST_IF_STMT, g_current_token->column, g_current_token->line);

    match(TOKEN_IF);
    match(TOKEN_LEFT_PAREN);
    ASTNode *condition_node = parse_expression();
    match(TOKEN_RIGHT_PAREN);
    ASTNode *then_node = parse_statement();

    add_ast_node_child(root_node, condition_node);
    add_ast_node_child(root_node, then_node);

    if (g_current_token->token_type == TOKEN_ELSE) {
        match(TOKEN_ELSE);
        ASTNode *else_node = parse_statement();
        add_ast_node_child(root_node, else_node);
    }

    return root_node;
}

ASTNode *parse_iteration_stmt() {
    ASTNode *root_node;

    root_node = create_ast_node(AST_WHILE_STMT, g_current_token->column, g_current_token->line);

    match(TOKEN_WHILE);
    match(TOKEN_LEFT_PAREN);
    ASTNode *condition_node = parse_expression();
    match(TOKEN_RIGHT_PAREN);
    ASTNode *body_node = parse_statement();

    add_ast_node_child(root_node, condition_node);
    add_ast_node_child(root_node, body_node);

    return root_node;
}

ASTNode *parse_return_stmt() {
    ASTNode *root_node;

    root_node = create_ast_node(AST_RETURN_STMT, g_current_token->column, g_current_token->line);

    match (TOKEN_RETURN);

    if (
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER ||
        g_current_token->token_type == TOKEN_LEFT_PAREN
    ) {
        ASTNode *expression_node = parse_expression();

        add_ast_node_child(root_node, expression_node);
    }

    match(TOKEN_SEMICOLON);

    return root_node;
}

ASTNode *parse_expression() {
    // Como ambos podem começar com ID, temos de verificar o próximo token e desenrolar as regras
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch (g_current_token->token_type) {
        case TOKEN_IDENTIFIER:
            root_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
                // Ativação
                ASTNode *func_call_node = create_ast_node(AST_FUN_CALL, starting_column, starting_line);

                match(TOKEN_LEFT_PAREN);
                ASTNode *args_node = parse_args();
                match(TOKEN_RIGHT_PAREN);

                add_ast_node_child(func_call_node, root_node);
                add_ast_node_child(func_call_node, args_node);
                root_node = func_call_node;
            }
            else {
                // <var>

                if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                    match(TOKEN_LEFT_BRACKET);
                    ASTNode *expression_node = parse_expression();

                    ASTNode *index_node = create_ast_node(AST_INDEX, starting_column, starting_line);

                    add_ast_node_child(index_node, root_node);
                    add_ast_node_child(index_node, expression_node);
                    root_node = index_node;

                    match(TOKEN_RIGHT_BRACKET);
                }

                switch (g_current_token->token_type) {
                    // <var> = <expression>
                    case TOKEN_ASSIGN:
                        ASTNode *assign_node = create_ast_node(AST_ASSIGN_OP, starting_column, starting_line);

                        match(TOKEN_ASSIGN);

                        ASTNode *expression_node = parse_expression();
                        add_ast_node_child(assign_node, root_node);
                        add_ast_node_child(assign_node, expression_node);
                        root_node = assign_node;
                    break;

                    // <var> { <mult> <factor> } { <add> <term> } [ <relational> <additive_expression> ]
                    default:
                        while (g_current_token->token_type == TOKEN_MULTIPLY || g_current_token->token_type == TOKEN_DIVIDE) {
                            ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
                            operation_node->attribute.operation = g_current_token->token_type;

                            match(g_current_token->token_type);

                            ASTNode *factor_node = parse_factor();

                            add_ast_node_child(operation_node, root_node);
                            add_ast_node_child(operation_node, factor_node);

                            root_node = operation_node;
                        }

                        while (g_current_token->token_type == TOKEN_PLUS || g_current_token->token_type == TOKEN_MINUS) {
                            ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
                            operation_node->attribute.operation = g_current_token->token_type;

                            match(g_current_token->token_type);

                            ASTNode *term_node = parse_term();

                            add_ast_node_child(operation_node, root_node);
                            add_ast_node_child(operation_node, term_node);

                            root_node = operation_node;
                        }

                        switch(g_current_token->token_type) {
                            case TOKEN_LESSER_EQUAL:
                            case TOKEN_LESSER:
                            case TOKEN_GREATER:
                            case TOKEN_GREATER_EQUAL:
                            case TOKEN_EQUAL:
                            case TOKEN_NOT_EQUAL:
                                ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
                                operation_node->attribute.operation = g_current_token->token_type;

                                match(g_current_token->token_type);

                                ASTNode *additive_expression_node = parse_additive_expression();

                                add_ast_node_child(operation_node, root_node);
                                add_ast_node_child(operation_node, additive_expression_node);

                                root_node = operation_node;
                            break;

                            default:
                            break;
                        }
                    break;
                }
            }
        break;
        
        case TOKEN_NUMBER:
        case TOKEN_LEFT_PAREN:
            // ID já é coberto pelo case de cima
            root_node = parse_simple_expression();
        break;

        default:
            print_syntax_error();
        break;
    }

    return root_node;
}

ASTNode *parse_var() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
    match(TOKEN_IDENTIFIER);

    root_node = id_node;

    if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
        match(TOKEN_LEFT_BRACKET);
        ASTNode *expression_node = parse_expression();

        ASTNode *index_node = create_ast_node(AST_INDEX, starting_column, starting_line);

        add_ast_node_child(index_node, id_node);
        add_ast_node_child(index_node, expression_node);
        root_node = index_node;

        match(TOKEN_RIGHT_BRACKET);
    }

    return root_node;
}

ASTNode *parse_simple_expression() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    root_node = parse_additive_expression();

    switch(g_current_token->token_type) {
        case TOKEN_LESSER_EQUAL:
        case TOKEN_LESSER:
        case TOKEN_GREATER:
        case TOKEN_GREATER_EQUAL:
        case TOKEN_EQUAL:
        case TOKEN_NOT_EQUAL:
            ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
            operation_node->attribute.operation = g_current_token->token_type;

            match(g_current_token->token_type);

            ASTNode *additive_expression_2_node = parse_additive_expression();

            add_ast_node_child(operation_node, root_node);
            add_ast_node_child(operation_node, additive_expression_2_node);

            root_node = operation_node;
        break;

        default:
        break;
    }

    return root_node;
}

ASTNode *parse_additive_expression() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    root_node = parse_term();

    while (g_current_token->token_type == TOKEN_PLUS || g_current_token->token_type == TOKEN_MINUS) {
        ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
        operation_node->attribute.operation = g_current_token->token_type;

        match(g_current_token->token_type);

        ASTNode *term_node = parse_term();

        add_ast_node_child(operation_node, root_node);
        add_ast_node_child(operation_node, term_node);

        root_node = operation_node;
    }

    return root_node;
}

ASTNode *parse_term() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    root_node = parse_factor();

    while (g_current_token->token_type == TOKEN_MULTIPLY || g_current_token->token_type == TOKEN_DIVIDE) {
        ASTNode *operation_node = create_ast_node(AST_BINARY_OP, starting_column, starting_line);
        operation_node->attribute.operation = g_current_token->token_type;

        match(g_current_token->token_type);

        ASTNode *factor_node = parse_factor();

        add_ast_node_child(operation_node, root_node);
        add_ast_node_child(operation_node, factor_node);

        root_node = operation_node;
    }

    return root_node;
}

ASTNode *parse_factor() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch (g_current_token->token_type) {
        case TOKEN_LEFT_PAREN:
            match(TOKEN_LEFT_PAREN);
            root_node = parse_expression();
            match(TOKEN_RIGHT_PAREN);
        break;

        case TOKEN_IDENTIFIER: 
            root_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
                // Ativação
                ASTNode *func_call_node = create_ast_node(AST_FUN_CALL, starting_column, starting_line);

                match(TOKEN_LEFT_PAREN);
                ASTNode *args_node = parse_args();
                match(TOKEN_RIGHT_PAREN);

                add_ast_node_child(func_call_node, root_node);
                add_ast_node_child(func_call_node, args_node);
                root_node = func_call_node;
            }
        break; 

        case TOKEN_NUMBER:
            root_node = create_ast_node(AST_NUM, starting_column, starting_line);
            root_node->attribute.value = atoi(g_current_token->lexeme);
            match(TOKEN_NUMBER);
        break;

        default:
            print_syntax_error();
        break;
    }

    return root_node;
}

ASTNode *parse_args() {
    ASTNode *root_node = NULL;
    int starting_column, starting_line;

    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    if (
        g_current_token->token_type == TOKEN_LEFT_PAREN ||
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER
    ) {
        root_node = parse_expression();

        while (g_current_token->token_type == TOKEN_COMMA) {
            match(TOKEN_COMMA);
            ASTNode *new_expression_node = parse_expression();
            add_ast_node_sibling(root_node, new_expression_node);
        }
    }

    return root_node;
}
