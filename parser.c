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
    "IF",
    "WHILE",
    "RETURN",
    "OP",
    "ID",
    "NUM",
    "TYPE"
};

const char *ID_TYPE_NAMES[] = {
    "var_simples",
    "vetor",
    "função"
};

const char *DATA_TYPE_NAMES[] = {
    "error_type",
    "int",
    "void"
};

const char *OP_TYPE_NAMES[] = {
    "error_op",
    "+",
    "-",
    "*",
    "/",
    "<",
    "<=",
    ">",
    ">=",
    "==",
    "!=",
    "="
};

DataType get_token_data_type(TokenType token_type) {
    switch (token_type) {
        case TOKEN_INT:
            return DATA_INT;
            break;
        case TOKEN_VOID:
            return DATA_VOID;
            break;
        default:
            return DATA_ERROR;
            break;
    }
}

OperationType get_token_op_type(TokenType token_type) {
    switch (token_type) {
        case TOKEN_PLUS:
            return OP_PLUS;
            break;
        case TOKEN_MINUS:
            return OP_MINUS;
            break;
        case TOKEN_MULTIPLY:
            return OP_MULTIPLY;
            break;
        case TOKEN_DIVIDE:
            return OP_DIVIDE;
            break;
        case TOKEN_LESSER:
            return OP_LESSER;
            break;
        case TOKEN_LESSER_EQUAL:
            return OP_LESSER_EQUAL;
            break;
        case TOKEN_GREATER:
            return OP_GREATER;
            break;
        case TOKEN_GREATER_EQUAL:
            return OP_GREATER_EQUAL;
            break;
        case TOKEN_EQUAL:
            return OP_EQUAL;
            break;
        case TOKEN_NOT_EQUAL:
            return OP_NOT_EQUAL;
            break;
        case TOKEN_ASSIGN:
            return OP_ASSIGN;
            break;
        default:
            return OP_ERROR;
            break;
    }
}

ASTNode* create_ast_node(ASTNodeType node_type, int column, int line) {
    ASTNode* node = (ASTNode *) malloc(sizeof(ASTNode));
    node->node_type = node_type;
    node->column = column;
    node->line = line;
    node->return_type = DATA_ERROR;

    int i;
    for (i = 0; i < AST_CHILDREN; i++) {
        node->child[i] = NULL;
    }
    
    node->sibling = NULL;
    return node;
}

ASTNode* create_ast_id_node(char* name, int column, int line) {
    ASTNode *id_node = create_ast_node(AST_ID, column, line);
    
    char *id = (char *) calloc(MAX_LEXEME_LENGTH, sizeof(char));
    strcpy(id, name);
    id_node->attribute.id.name = id;
    id_node->attribute.id.id_type = ID_VAR;
    id_node->attribute.id.symbol_type = ID_VAR;

    return id_node;
}

void deallocate_ast(ASTNode *node) {
    if (node == NULL) {
        return;
    }

    int i;
    for (i = 0; i < AST_CHILDREN; i++) {
        if (node->child[i] != NULL) {
            deallocate_ast(node->child[i]);
        }
    }

    if (node->sibling != NULL) {
        deallocate_ast(node->sibling);
    }

    if (node->node_type == AST_ID) {
        free(node->attribute.id.name);
    }

    free(node);
}

void print_indent(int spaces) {
    int i;
    for (i = 0; i < spaces; i++) {
        printf(" ");
    }
}

void print_ast(ASTNode *node, int current_indent, int has_sibling) {
    if (node == NULL) {
        return;
    }

    print_indent(current_indent);

    switch (node->node_type) {
        case AST_OP:
            printf("%s", OP_TYPE_NAMES[node->attribute.operation]);
        break;

        case AST_TYPE:
            printf("%s", DATA_TYPE_NAMES[node->return_type]);
        break;

        case AST_ID:
            printf("%s", node->attribute.id.name);
            if (node->attribute.id.id_type == ID_ARRAY) {
                printf("[]");
            }
        break;

        case AST_NUM:
            printf("%d", node->attribute.value);
        break;

        default:
            printf("%s", AST_NAMES[node->node_type]);
        break;
    }

    if (node->child[0] || node->child[1] || node->child[2]) {
        printf(" (\n");

        int i = 0;
        for (i = 0; i < AST_CHILDREN; i++) {
            int child_has_sibling = 0;
            if (i < 2 && node->child[i+1] != NULL) {
                child_has_sibling = 1;
            }

            print_ast(node->child[i], current_indent + 2, child_has_sibling);
        }
        print_indent(current_indent);

        printf(")");
    }
    
    if (node->sibling != NULL) {
        printf(",\n");
        print_ast(node->sibling, current_indent, has_sibling);
    }
    else {
        if (has_sibling) {
            printf(",");
        }
        printf("\n");
    }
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

    ASTNode *tail_node = root_node;
    while (g_current_token->token_type == TOKEN_INT || g_current_token->token_type == TOKEN_VOID) {
        ASTNode *new_node = parse_declaration(COMBINE_SYNC_SETS(first_set, follow_set));
        if (new_node == NULL) {
            continue;
        }

        tail_node->sibling = new_node;
        tail_node = new_node;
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

    type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
    root_node = type_node;

    type_node->return_type = get_token_data_type(g_current_token->token_type);

    match(g_current_token->token_type);

    SYNC_SET id_set = CREATE_SET(TOKEN_IDENTIFIER);
    verify_token(id_set, sync_set);
    if (!IS_IN_SET(id_set, g_current_token->token_type)) {
        deallocate_ast(root_node);
        return NULL;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, g_current_token->column, g_current_token->line);
    type_node->child[0] = id_node;

    match(TOKEN_IDENTIFIER);

    SYNC_SET dec_tail_first_set = CREATE_SET(TOKEN_LEFT_PAREN);
    ADD_TO_SET(dec_tail_first_set, TOKEN_LEFT_BRACKET);
    ADD_TO_SET(dec_tail_first_set, TOKEN_SEMICOLON);
    verify_token(dec_tail_first_set, sync_set);
    if (!IS_IN_SET(dec_tail_first_set, g_current_token->token_type)) {
        deallocate_ast(root_node);
        return NULL;
    }

    if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
        // Declaração de função
        id_node->attribute.id.id_type = ID_FUNCTION;

        match(TOKEN_LEFT_PAREN);
        ASTNode *params = parse_params();
        id_node->child[0] = params;
        match(TOKEN_RIGHT_PAREN);

        ASTNode *compound_stmt = parse_compound_stmt();
        id_node->child[1] = compound_stmt;
    }
    else {
        if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
            // Declaração de vetor
            id_node->attribute.id.id_type = ID_ARRAY;

            match(TOKEN_LEFT_BRACKET);

            ASTNode *num_node = create_ast_node(AST_NUM, starting_column, starting_line);

            num_node->attribute.value = atoi(g_current_token->lexeme);
            id_node->child[0] = num_node;

            match(TOKEN_NUMBER);

            match(TOKEN_RIGHT_BRACKET);
        }

        match(TOKEN_SEMICOLON);
    }

    return root_node;
}

ASTNode *parse_var_declaration() {
    ASTNode *root_node, *type_node;
    DataType return_type;

    int starting_column, starting_line;
    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch(g_current_token->token_type) {
        case TOKEN_INT:
        case TOKEN_VOID:
            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            root_node = type_node;

            return_type = get_token_data_type(g_current_token->token_type);
            type_node->return_type = return_type;

            match(g_current_token->token_type);
        break;

        default:
            print_syntax_error();
        break;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, g_current_token->column, g_current_token->line);
    type_node->child[0] = id_node;

    match(TOKEN_IDENTIFIER);

    if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
        // Declaração de vetor
        id_node->attribute.id.id_type = ID_ARRAY;

        match(TOKEN_LEFT_BRACKET);

        ASTNode *num_node = create_ast_node(AST_NUM, starting_column, starting_line);
        
        num_node->attribute.value = atoi(g_current_token->lexeme);
        id_node->child[0] = num_node;

        match(TOKEN_NUMBER);

        match(TOKEN_RIGHT_BRACKET);
    }

    match(TOKEN_SEMICOLON);

    return root_node;
}

// Cobre as regras <params> e <param_list>
ASTNode *parse_params() {
    ASTNode *root_node = NULL, *id_node;

    int starting_column, starting_line;
    starting_column = g_current_token->column;
    starting_line = g_current_token->line;

    switch (g_current_token->token_type) {
        case TOKEN_INT:
        {
            ASTNode *type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            root_node = type_node;

            type_node->return_type = DATA_INT;

            match(TOKEN_INT);

            id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            type_node->child[0] = id_node;

            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                id_node->attribute.id.id_type = ID_ARRAY;

                match(TOKEN_LEFT_BRACKET);
                match(TOKEN_RIGHT_BRACKET);
            }
        }
        break;

        case TOKEN_VOID:
        {
            starting_column = g_current_token->column;
            starting_line = g_current_token->line;

            match(TOKEN_VOID);

            if (g_current_token->token_type == TOKEN_RIGHT_PAREN) {
                return root_node;
            }

            ASTNode *type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            root_node = type_node;

            type_node->return_type = DATA_VOID;

            id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            type_node->child[0] = id_node;

            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                id_node->attribute.id.id_type = ID_ARRAY;

                match(TOKEN_LEFT_BRACKET);
                match(TOKEN_RIGHT_BRACKET);
            }
        }
        break;

        default:
            print_syntax_error();
        break;
    }

    ASTNode *tail_node = root_node;
    while (g_current_token->token_type == TOKEN_COMMA) {
        match(TOKEN_COMMA);
        ASTNode *param_node = parse_param();
        if (param_node) {
            tail_node->sibling = param_node;
            tail_node = param_node;
        }
    }

    return root_node;
}

ASTNode *parse_param() {
    ASTNode *root_node = NULL, *type_node;
    int starting_column, starting_line;
    DataType return_type;

    switch(g_current_token->token_type) {
        case TOKEN_INT:
        case TOKEN_VOID:
            starting_column = g_current_token->column;
            starting_line = g_current_token->line;
            return_type = get_token_data_type(g_current_token->token_type);

            type_node = create_ast_node(AST_TYPE, starting_column, starting_line);
            root_node = type_node;

            type_node->return_type = return_type;

            match(g_current_token->token_type);
        break;

        default:
            print_syntax_error();
        break;
    }

    ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
    type_node->child[0] = id_node;

    match(TOKEN_IDENTIFIER);

    if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
        id_node->attribute.id.id_type = ID_ARRAY;
        match(TOKEN_LEFT_BRACKET);
        match(TOKEN_RIGHT_BRACKET);
    }

    return root_node;
}

// Cobre as regras <parse_compound_stmt>, <local_declarations> e <statement_list>
ASTNode *parse_compound_stmt() {
    ASTNode *root_node = NULL;

    match(TOKEN_LEFT_BRACE);

    ASTNode *local_decl_node = parse_local_declarations();
    root_node = local_decl_node;

    ASTNode *statement_list_node = parse_statement_list();

    if (root_node) {
        ASTNode *tail_node = root_node;
        while (tail_node->sibling != NULL) {
            tail_node = tail_node->sibling;
        }

        tail_node->sibling = statement_list_node;
    }
    else {
        root_node = statement_list_node;
    }

    match(TOKEN_RIGHT_BRACE);

    return root_node;
}

ASTNode *parse_local_declarations() {
    ASTNode *root_node = NULL;

    ASTNode *tail_node;
    while (g_current_token->token_type == TOKEN_INT || g_current_token->token_type == TOKEN_VOID) {
        ASTNode *var_declaration_node = parse_var_declaration();

        if (root_node == NULL) {
            root_node = var_declaration_node;
            tail_node = var_declaration_node;
        }
        else {
            tail_node->sibling = var_declaration_node;
            tail_node = var_declaration_node;
        }
    }

    return root_node;
}

ASTNode *parse_statement_list() {
    ASTNode *root_node = NULL;

    ASTNode *tail_node;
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
            tail_node = root_node;
            
            while (tail_node->sibling != NULL) {
                tail_node = tail_node->sibling;
            }
        }
        else {
            if (statement_node) {
                tail_node->sibling = statement_node;
                tail_node = statement_node;

                while (tail_node->sibling != NULL) {
                    tail_node = tail_node->sibling;
                }
            }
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

    root_node = create_ast_node(AST_IF, g_current_token->column, g_current_token->line);

    match(TOKEN_IF);
    match(TOKEN_LEFT_PAREN);
    ASTNode *condition_node = parse_expression();
    root_node->child[0] = condition_node;

    match(TOKEN_RIGHT_PAREN);
    ASTNode *then_node = parse_statement();
    root_node->child[1] = then_node;

    if (g_current_token->token_type == TOKEN_ELSE) {
        match(TOKEN_ELSE);
        ASTNode *else_node = parse_statement();
        root_node->child[2] = else_node;
    }

    return root_node;
}

ASTNode *parse_iteration_stmt() {
    ASTNode *root_node;

    root_node = create_ast_node(AST_WHILE, g_current_token->column, g_current_token->line);

    match(TOKEN_WHILE);
    match(TOKEN_LEFT_PAREN);

    ASTNode *condition_node = parse_expression();
    root_node->child[0] = condition_node;

    match(TOKEN_RIGHT_PAREN);
    ASTNode *body_node = parse_statement();
    root_node->child[1] = body_node;

    return root_node;
}

ASTNode *parse_return_stmt() {
    ASTNode *root_node;

    root_node = create_ast_node(AST_RETURN, g_current_token->column, g_current_token->line);

    match (TOKEN_RETURN);

    if (
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER ||
        g_current_token->token_type == TOKEN_LEFT_PAREN
    ) {
        ASTNode *expression_node = parse_expression();

        root_node->child[0] = expression_node;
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
        {
            ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            root_node = id_node;

            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
                // Ativação
                id_node->attribute.id.id_type = ID_FUNCTION;

                match(TOKEN_LEFT_PAREN);

                ASTNode *args_node = parse_args();
                id_node->child[0] = args_node;

                match(TOKEN_RIGHT_PAREN);
            }
            else {
                // <var>

                if (g_current_token->token_type == TOKEN_LEFT_BRACKET) {
                    // Vetor
                    id_node->attribute.id.id_type = ID_ARRAY;

                    match(TOKEN_LEFT_BRACKET);
                    ASTNode *expression_node = parse_expression();
                    id_node->child[0] = expression_node;

                    match(TOKEN_RIGHT_BRACKET);
                }

                switch (g_current_token->token_type) {
                    // <var> = <expression>
                    case TOKEN_ASSIGN:
                    {
                        ASTNode *assign_node = create_ast_node(AST_OP, starting_column, starting_line);
                        assign_node->attribute.operation = OP_ASSIGN;

                        match(TOKEN_ASSIGN);

                        ASTNode *expression_node = parse_expression();

                        assign_node->child[0] = root_node;
                        assign_node->child[1] = expression_node;
                        root_node = assign_node;
                    }
                    break;

                    // <var> { <mult> <factor> } { <add> <term> } [ <relational> <additive_expression> ]
                    default:
                    {
                        while (g_current_token->token_type == TOKEN_MULTIPLY || g_current_token->token_type == TOKEN_DIVIDE) {
                            ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
                            operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

                            match(g_current_token->token_type);

                            ASTNode *factor_node = parse_factor();

                            operation_node->child[0] = root_node;
                            operation_node->child[1] = factor_node;
                            root_node = operation_node;
                        }

                        while (g_current_token->token_type == TOKEN_PLUS || g_current_token->token_type == TOKEN_MINUS) {
                            ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
                            operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

                            match(g_current_token->token_type);

                            ASTNode *term_node = parse_term();

                            operation_node->child[0] = root_node;
                            operation_node->child[1] = term_node;
                            root_node = operation_node;
                        }

                        switch(g_current_token->token_type) {
                            case TOKEN_LESSER_EQUAL:
                            case TOKEN_LESSER:
                            case TOKEN_GREATER:
                            case TOKEN_GREATER_EQUAL:
                            case TOKEN_EQUAL:
                            case TOKEN_NOT_EQUAL:
                            {
                                ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
                                operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

                                match(g_current_token->token_type);

                                ASTNode *additive_expression_node = parse_additive_expression();

                                operation_node->child[0] = root_node;
                                operation_node->child[1] = additive_expression_node;
                                root_node = operation_node;
                            }
                            break;

                            default:
                            break;
                        }
                    }
                    break;
                }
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
        // Vetor
        id_node->attribute.id.id_type = ID_ARRAY;

        match(TOKEN_LEFT_BRACKET);

        ASTNode *expression_node = parse_expression();
        id_node->child[0] = expression_node;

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
        {
            ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
            operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

            match(g_current_token->token_type);

            ASTNode *additive_expression_node = parse_additive_expression();

            operation_node->child[0] = root_node;
            operation_node->child[1] = additive_expression_node;
            root_node = operation_node;
        }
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
        ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
        operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

        match(g_current_token->token_type);

        ASTNode *term_node = parse_term();

        operation_node->child[0] = root_node;
        operation_node->child[1] = term_node;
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
        ASTNode *operation_node = create_ast_node(AST_OP, starting_column, starting_line);
        operation_node->attribute.operation = get_token_op_type(g_current_token->token_type);

        match(g_current_token->token_type);

        ASTNode *factor_node = parse_factor();

        operation_node->child[0] = root_node;
        operation_node->child[1] = factor_node;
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
        {
            ASTNode *id_node = create_ast_id_node(g_current_token->lexeme, starting_column, starting_line);
            root_node = id_node;
            match(TOKEN_IDENTIFIER);

            if (g_current_token->token_type == TOKEN_LEFT_PAREN) {
                // Ativação
                id_node->attribute.id.id_type = ID_FUNCTION;

                match(TOKEN_LEFT_PAREN);

                ASTNode *args_node = parse_args();
                id_node->child[0] = args_node;

                match(TOKEN_RIGHT_PAREN);
            }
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

    if (
        g_current_token->token_type == TOKEN_LEFT_PAREN ||
        g_current_token->token_type == TOKEN_IDENTIFIER ||
        g_current_token->token_type == TOKEN_NUMBER
    ) {
        root_node = parse_expression();

        ASTNode *tail_node = root_node;
        while (g_current_token->token_type == TOKEN_COMMA) {
            match(TOKEN_COMMA);
            ASTNode *new_expression_node = parse_expression();

            if (new_expression_node) {
                tail_node->sibling = new_expression_node;
                tail_node = new_expression_node;
            }
        }
    }

    return root_node;
}
