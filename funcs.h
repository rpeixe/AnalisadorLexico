typedef struct buffer {
    char* buffer;
    int size;
    int nextCharBufferPos;
    int nextCharFileLine;
} buffer_t;

typedef enum Token {
    AUTO,
    BREAK,
    CASE,
    CHAR,
    CONST,
    CONTINUE,
    DEFAULT,
    DO,
    DOUBLE,
    ELSE,
    ENUM,
    EXTERN,
    FLOAT,
    FOR,
    GOTO,
    IF,
    INT,
    LONG,
    REGISTER,
    RETURN,
    SHORT,
    SIGNED,
    SIZEOF,
    STATIC,
    STRUCT,
    SWITCH,
    TYPEDEF,
    UNION,
    UNSIGNED,
    VOID,
    VOLATILE,
    WHILE,
    _PACKED,
    ID,
} token_t;

typedef struct lexem {
    char* lexem;
    token_t token;
    int line;
} lexem_t;
