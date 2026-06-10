/*
 * ============================================================
 * CENTRO UNIVERSITÁRIO DE BRASÍLIA - CEUB
 * Disciplina: COMPILADORES
 * Professor: Leonardo Pol
 * Projeto C - Programa 01
 *
 * Descrição: Tradutor de expressões infixas para pós-fixas
 *            - Suporta números inteiros de um ou mais dígitos
 *            - Operadores: *, /, +, -
 *            - Remove espaços
 *            - Lógica pura com tabela de símbolos versão 1 (sem ponteiro)
 *            - Diagrama de Transição implementado com switch/case
 * ============================================================
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
 * TABELA DE SÍMBOLOS - Versão 1 (sem ponteiro, array estático)
 * ============================================================ */
#define TAM_TABELA 100
#define TAM_LEXEMA  50

typedef struct {
    char lexema[TAM_LEXEMA];
    char tipo[TAM_LEXEMA];
} EntradaTabela;

EntradaTabela tabelaSimbolos[TAM_TABELA];
int qtdSimbolos = 0;

/* Insere símbolo na tabela */
void inserirSimbolo(const char *lexema, const char *tipo) {
    int i;
    for (i = 0; i < qtdSimbolos; i++) {
        if (strcmp(tabelaSimbolos[i].lexema, lexema) == 0) return; /* já existe */
    }
    if (qtdSimbolos < TAM_TABELA) {
        strncpy(tabelaSimbolos[qtdSimbolos].lexema, lexema, TAM_LEXEMA - 1);
        strncpy(tabelaSimbolos[qtdSimbolos].tipo,   tipo,   TAM_LEXEMA - 1);
        qtdSimbolos++;
    }
}

/* Imprime a tabela de símbolos */
void imprimirTabela() {
    int i;
    printf("\n--- Tabela de Simbolos ---\n");
    printf("%-20s %-20s\n", "LEXEMA", "TIPO");
    printf("------------------------------------------\n");
    for (i = 0; i < qtdSimbolos; i++) {
        printf("%-20s %-20s\n", tabelaSimbolos[i].lexema, tabelaSimbolos[i].tipo);
    }
    printf("------------------------------------------\n");
}

/* ============================================================
 * PILHA (para o algoritmo de conversão infix -> postfix)
 * ============================================================ */
#define TAM_PILHA 100

char pilha[TAM_PILHA][TAM_LEXEMA];
int topo = -1;

void empilhar(const char *elem) {
    if (topo < TAM_PILHA - 1) {
        topo++;
        strncpy(pilha[topo], elem, TAM_LEXEMA - 1);
    }
}

void desempilhar(char *dest) {
    if (topo >= 0) {
        strncpy(dest, pilha[topo], TAM_LEXEMA - 1);
        topo--;
    }
}

char *topo_pilha() {
    if (topo >= 0) return pilha[topo];
    return NULL;
}

int pilha_vazia() {
    return topo == -1;
}

/* ============================================================
 * PRECEDÊNCIA DOS OPERADORES
 * ============================================================ */
int precedencia(const char *op) {
    if (strcmp(op, "*") == 0 || strcmp(op, "/") == 0) return 2;
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0) return 1;
    return 0;
}

int eh_operador(char c) {
    return (c == '+' || c == '-' || c == '*' || c == '/');
}

/* ============================================================
 * DIAGRAMA DE TRANSIÇÃO COM CASE (estados do autômato)
 * ============================================================
 *  Estado 0: inicial / entre tokens
 *  Estado 1: lendo número inteiro
 *  Estado 2: operador encontrado
 *  Estado 3: erro
 *  Estado 99: fim de entrada
 */
#define ESTADO_INICIAL   0
#define ESTADO_NUMERO    1
#define ESTADO_OPERADOR  2
#define ESTADO_ERRO      3
#define ESTADO_FIM       99

void converterInfixaParaPosfixa(const char *expr) {
    char saida[512]   = "";
    char numBuf[TAM_LEXEMA] = "";
    char opBuf[TAM_LEXEMA]  = "";
    char temp[TAM_LEXEMA]   = "";
    int estado = ESTADO_INICIAL;
    int i = 0;
    char c;

    printf("\nExpressao infixa  : %s\n", expr);

    while (estado != ESTADO_FIM) {
        c = expr[i];

        switch (estado) {

            /* ---- Estado 0: inicial, esperando número ou '(' ---- */
            case ESTADO_INICIAL:
                if (c == '\0') {
                    estado = ESTADO_FIM;
                } else if (isspace(c)) {
                    i++;           /* ignora espaço */
                } else if (isdigit(c)) {
                    numBuf[0] = c;
                    numBuf[1] = '\0';
                    i++;
                    estado = ESTADO_NUMERO;
                } else if (eh_operador(c)) {
                    opBuf[0] = c;
                    opBuf[1] = '\0';
                    i++;
                    estado = ESTADO_OPERADOR;
                } else {
                    estado = ESTADO_ERRO;
                }
                break;

            /* ---- Estado 1: lendo número de um ou mais dígitos ---- */
            case ESTADO_NUMERO:
                if (isdigit(c)) {
                    /* acumula dígito */
                    int len = strlen(numBuf);
                    numBuf[len]     = c;
                    numBuf[len + 1] = '\0';
                    i++;
                } else {
                    /* número completo: envia para saída e tabela */
                    strcat(saida, numBuf);
                    strcat(saida, " ");
                    inserirSimbolo(numBuf, "NUMERO_INTEIRO");
                    numBuf[0] = '\0';
                    estado = ESTADO_INICIAL;
                    /* não avança i — o caractere atual será lido no próx. estado */
                }
                break;

            /* ---- Estado 2: processamento de operador ---- */
            case ESTADO_OPERADOR:
                /* Desempilha operadores de maior ou igual precedência */
                while (!pilha_vazia() &&
                       precedencia(topo_pilha()) >= precedencia(opBuf)) {
                    desempilhar(temp);
                    strcat(saida, temp);
                    strcat(saida, " ");
                }
                empilhar(opBuf);
                inserirSimbolo(opBuf, "OPERADOR");
                opBuf[0] = '\0';
                estado = ESTADO_INICIAL;
                break;

            /* ---- Estado 3: erro ---- */
            case ESTADO_ERRO:
                printf("[ERRO] Caractere invalido: '%c' (posicao %d)\n", c, i);
                i++;
                estado = ESTADO_INICIAL;
                break;

            default:
                estado = ESTADO_FIM;
                break;
        }
    }

    /* Desempilha operadores restantes */
    while (!pilha_vazia()) {
        desempilhar(temp);
        strcat(saida, temp);
        strcat(saida, " ");
    }

    printf("Expressao pos-fixa: %s\n", saida);
}

/* ============================================================
 * MAIN
 * ============================================================ */
int main() {
    char expr[256];

    /* Inicializa tabela com operadores conhecidos */
    inserirSimbolo("+", "OPERADOR");
    inserirSimbolo("-", "OPERADOR");
    inserirSimbolo("*", "OPERADOR");
    inserirSimbolo("/", "OPERADOR");

    printf("============================================\n");
    printf("  PROGRAMA 1 - Infixa para Pos-Fixa\n");
    printf("  Disciplina: COMPILADORES - CEUB\n");
    printf("============================================\n");
    printf("Digite a expressao infixa (ex: 3 + 5 * 2): ");
    fgets(expr, sizeof(expr), stdin);

    /* Remove newline */
    int len = strlen(expr);
    if (len > 0 && expr[len - 1] == '\n') expr[len - 1] = '\0';

    converterInfixaParaPosfixa(expr);
    imprimirTabela();

    return 0;
}
