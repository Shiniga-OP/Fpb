// compilador/entrada/operadores.h
#pragma once

// operador aritmético ou de bit de uma expressão binária. A AST e a IR usam os mesmos enums.
enum class OperadorAritmetico {
    SOMA, SUBTRACAO, MULTIPLICACAO, DIVISAO, MODULO,
    E_BIT, OU_BIT, XOU, DESL_ESQ, DESL_DIR
};

// operador de comparação de "se"/"enquanto"
enum class OperadorComparacao {
    IGUAL, DIFERENTE, MAIOR, MENOR, MAIOR_IGUAL,
    MENOR_IGUAL
};