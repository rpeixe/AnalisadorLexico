# Analisador Léxico

## Palavras-chave

else if int return void while

## Símbolos especiais

\+ \- \* / < <= > >= == != = ; , \( \) \[ \] \{ \} /\* \*/

## Expressões regulares

IDENTIFIER = \[a\-zA-Z\]\+

NUMBER = \[0\-9\]\+

PLUS = \+

MINUS = \-

MULTIPLY = \*

DIVIDE = /

LESSER = <

LESSER_EQUAL = <=

GREATER = >

GREATER_EQUAL = >=

EQUAL = ==

NOT_EQUAL = !=

ASSIGN = =

SEMICOLON = ;

COMMA = ,

LEFT_PAREN = \(

RIGHT_PAREN = \)

LEFT_BRACKET = \[

RIGHT_BRACKET = \]

LEFT_BRACE = \{

RIGHT_BRACE = \}

COMMENT (não vira token) = /\\\*\(\[\^\*\]|\\\*+\[\^/\])\*\\\*/

WHITE_SPACE (não vira token) = \[ \\n\\t\\r\]
