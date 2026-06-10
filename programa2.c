/*
 * ============================================================
 * CENTRO UNIVERSITÁRIO DE BRASÍLIA - CEUB
 * Disciplina: COMPILADORES
 * Professor: Leonardo Pol
 * Projeto C - Programa 02
 *
 * Descrição: Analisador Léxico (Scanner) completo que:
 *   - Inicializa tabela de símbolos com palavras-chave
 *   - Reconhece números decimais (inteiros e ponto flutuante)
 *   - Reconhece os quatro operadores aritméticos (+, -, *, /)
 *   - Reconhece operadores relacionais (==, !=, <, >, <=, >=)
 *   - Reconhece identificadores e os armazena na tabela
 *   - Remove espaços em branco antes e depois de lexemas
 *   - Remove comentarios de linha (//) e de bloco
 *   - Trata erros gravando mensagem e numero da linha
 *   - Recupera erro de uma posicao (ignora caractere invalido)
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
 * CONSTANTES E TIPOS DE TOKEN
 * ============================================================ */
#define TAM_LEXEMA     100
#define TAM_TABELA     200
#define TAM_ENTRADA   4096

/* Tipos de token */
typedef enum {
    TK_PALAVRA_CHAVE   = 1,
    TK_IDENTIFICADOR   = 2,
    TK_NUMERO_INTEIRO  = 3,
    TK_NUMERO_DECIMAL  = 4,
    TK_OP_ARITMETICO   = 5,
    TK_OP_RELACIONAL   = 6,
    TK_PONTO_VIRGULA   = 7,
    TK_ABRE_PAR        = 8,
    TK_FECHA_PAR       = 9,
    TK_ABRE_CHAVE      = 10,
    TK_FECHA_CHAVE     = 11,
    TK_ATRIBUICAO      = 12,
    TK_EOF             = 99,
    TK_ERRO            = -1
} TipoToken;

const char *nomeTipoToken(TipoToken t) {
    switch (t) {
        case TK_PALAVRA_CHAVE:   return "PALAVRA_CHAVE";
        case TK_IDENTIFICADOR:   return "IDENTIFICADOR";
        case TK_NUMERO_INTEIRO:  return "NUMERO_INTEIRO";
        case TK_NUMERO_DECIMAL:  return "NUMERO_DECIMAL";
        case TK_OP_ARITMETICO:   return "OP_ARITMETICO";
        case TK_OP_RELACIONAL:   return "OP_RELACIONAL";
        case TK_PONTO_VIRGULA:   return "PONTO_VIRGULA";
        case TK_ABRE_PAR:        return "ABRE_PAR";
        case TK_FECHA_PAR:       return "FECHA_PAR";
        case TK_ABRE_CHAVE:      return "ABRE_CHAVE";
        case TK_FECHA_CHAVE:     return "FECHA_CHAVE";
        case TK_ATRIBUICAO:      return "ATRIBUICAO";
        case TK_EOF:             return "EOF";
        default:                 return "ERRO";
    }
}

/* Estrutura de token */
typedef struct {
    char     lexema[TAM_LEXEMA];
    TipoToken tipo;
    int      linha;
} Token;

/* ============================================================
 * TABELA DE SÍMBOLOS
 * ============================================================ */
typedef struct {
    char     lexema[TAM_LEXEMA];
    TipoToken tipo;
    int      indice;
} EntradaTabela;

EntradaTabela tabelaSimbolos[TAM_TABELA];
int qtdSimbolos = 0;

/* Busca na tabela; retorna índice ou -1 */
int buscarSimbolo(const char *lex) {
    int i;
    for (i = 0; i < qtdSimbolos; i++)
        if (strcmp(tabelaSimbolos[i].lexema, lex) == 0)
            return i;
    return -1;
}

/* Insere na tabela; retorna índice */
int inserirSimbolo(const char *lex, TipoToken tipo) {
    int idx = buscarSimbolo(lex);
    if (idx != -1) return idx;
    if (qtdSimbolos < TAM_TABELA) {
        strncpy(tabelaSimbolos[qtdSimbolos].lexema, lex, TAM_LEXEMA - 1);
        tabelaSimbolos[qtdSimbolos].tipo   = tipo;
        tabelaSimbolos[qtdSimbolos].indice = qtdSimbolos;
        return qtdSimbolos++;
    }
    return -1;
}

/* Imprime tabela de símbolos */
void imprimirTabela() {
    int i;
    printf("\n========== TABELA DE SIMBOLOS ==========\n");
    printf("%-5s %-20s %-20s\n", "IDX", "LEXEMA", "TIPO");
    printf("------------------------------------------\n");
    for (i = 0; i < qtdSimbolos; i++)
        printf("%-5d %-20s %-20s\n", i,
               tabelaSimbolos[i].lexema,
               nomeTipoToken(tabelaSimbolos[i].tipo));
    printf("==========================================\n");
}

/* ============================================================
 * INICIALIZAÇÃO DA TABELA COM PALAVRAS-CHAVE
 * ============================================================ */
void inicializarPalavrasChave() {
    /* Palavras-chave da linguagem C */
    const char *kws[] = {
        "if", "else", "while", "for", "do",
        "int", "float", "char", "return", "void",
        "break", "continue", "switch", "case", "default",
        NULL
    };
    int i;
    for (i = 0; kws[i] != NULL; i++)
        inserirSimbolo(kws[i], TK_PALAVRA_CHAVE);
}

/* ============================================================
 * ESTRUTURA DO SCANNER
 * ============================================================ */
typedef struct {
    char *src;      /* código-fonte (após remoção de comentários) */
    int   pos;      /* posição atual */
    int   linha;    /* linha atual   */
    int   erros;    /* contador de erros */
} Scanner;

/* Inicializa scanner */
void initScanner(Scanner *sc, char *src) {
    sc->src   = src;
    sc->pos   = 0;
    sc->linha = 1;
    sc->erros = 0;
}

/* Retorna caractere atual sem consumir */
char peek(Scanner *sc) {
    return sc->src[sc->pos];
}

/* Retorna caractere atual e avança */
char avancar(Scanner *sc) {
    char c = sc->src[sc->pos];
    if (c == '\n') sc->linha++;
    sc->pos++;
    return c;
}

/* ============================================================
 * REMOÇÃO DE COMENTÁRIOS
 * Suporta comentarios de linha (//) e de bloco
 * ============================================================ */
void removerComentarios(char *src, char *dest, int tamDest) {
    int i = 0, j = 0;
    int linha = 1;

    while (src[i] != '\0' && j < tamDest - 1) {
        /* Comentario de bloco */
        if (src[i] == '/' && src[i+1] == '*') {
            i += 2;
            while (src[i] != '\0') {
                if (src[i] == '\n') { dest[j++] = '\n'; linha++; }
                if (src[i] == '*' && src[i+1] == '/') { i += 2; break; }
                i++;
            }
        }
        /* Comentário de linha: // ... \n */
        else if (src[i] == '/' && src[i+1] == '/') {
            i += 2;
            while (src[i] != '\0' && src[i] != '\n') i++;
        }
        else {
            if (src[i] == '\n') linha++;
            dest[j++] = src[i++];
        }
    }
    dest[j] = '\0';
}

/* ============================================================
 * PULA ESPAÇOS EM BRANCO
 * ============================================================ */
void pularEspacos(Scanner *sc) {
    while (isspace((unsigned char)peek(sc)))
        avancar(sc);
}

/* ============================================================
 * DIAGRAMA DE TRANSIÇÃO - PRÓXIMO TOKEN
 * Estados internos (via switch/case):
 *   0  - inicial
 *   1  - lendo identificador/palavra-chave
 *   2  - lendo número (inteiro ou decimal)
 *   3  - operador aritmético
 *   4  - operador relacional / atribuição
 *   5  - erro
 * ============================================================ */
Token proximoToken(Scanner *sc) {
    Token tok;
    tok.tipo   = TK_ERRO;
    tok.linha  = sc->linha;
    tok.lexema[0] = '\0';

    char c;
    int  estado = 0;
    int  bufIdx = 0;
    char buf[TAM_LEXEMA];
    buf[0] = '\0';

    pularEspacos(sc);
    tok.linha = sc->linha; /* atualiza após pular espaços */

    while (1) {
        c = peek(sc);

        switch (estado) {

            /* ----- Estado 0: inicial ----- */
            case 0:
                if (c == '\0') {
                    tok.tipo = TK_EOF;
                    strcpy(tok.lexema, "EOF");
                    return tok;
                }
                else if (isalpha((unsigned char)c) || c == '_') {
                    estado = 1;          /* inicia identificador */
                }
                else if (isdigit((unsigned char)c)) {
                    estado = 2;          /* inicia número */
                }
                else if (c == '+' || c == '-' || c == '*' || c == '/') {
                    estado = 3;
                }
                else if (c == '<' || c == '>' || c == '!' || c == '=') {
                    estado = 4;
                }
                else if (c == ';') {
                    avancar(sc);
                    tok.tipo = TK_PONTO_VIRGULA;
                    strcpy(tok.lexema, ";");
                    return tok;
                }
                else if (c == '(') {
                    avancar(sc);
                    tok.tipo = TK_ABRE_PAR;
                    strcpy(tok.lexema, "(");
                    return tok;
                }
                else if (c == ')') {
                    avancar(sc);
                    tok.tipo = TK_FECHA_PAR;
                    strcpy(tok.lexema, ")");
                    return tok;
                }
                else if (c == '{') {
                    avancar(sc);
                    tok.tipo = TK_ABRE_CHAVE;
                    strcpy(tok.lexema, "{");
                    return tok;
                }
                else if (c == '}') {
                    avancar(sc);
                    tok.tipo = TK_FECHA_CHAVE;
                    strcpy(tok.lexema, "}");
                    return tok;
                }
                else if (c == ',') {
                    avancar(sc);
                    tok.tipo = TK_PONTO_VIRGULA;
                    strcpy(tok.lexema, ",");
                    return tok;
                }
                else {
                    estado = 5;          /* erro */
                }
                break;

            /* ----- Estado 1: identificador / palavra-chave ----- */
            case 1:
                if (isalnum((unsigned char)c) || c == '_') {
                    buf[bufIdx++] = avancar(sc);
                    buf[bufIdx]   = '\0';
                } else {
                    /* fim do identificador */
                    strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                    if (buscarSimbolo(buf) != -1 &&
                        tabelaSimbolos[buscarSimbolo(buf)].tipo == TK_PALAVRA_CHAVE) {
                        tok.tipo = TK_PALAVRA_CHAVE;
                    } else {
                        tok.tipo = TK_IDENTIFICADOR;
                        inserirSimbolo(buf, TK_IDENTIFICADOR);
                    }
                    return tok;
                }
                break;

            /* ----- Estado 2: número inteiro ou decimal ----- */
            case 2:
                if (isdigit((unsigned char)c)) {
                    buf[bufIdx++] = avancar(sc);
                    buf[bufIdx]   = '\0';
                } else if (c == '.' && isdigit((unsigned char)sc->src[sc->pos + 1])) {
                    /* ponto decimal */
                    buf[bufIdx++] = avancar(sc); /* consome '.' */
                    buf[bufIdx]   = '\0';
                    /* continua lendo dígitos decimais */
                    while (isdigit((unsigned char)peek(sc))) {
                        buf[bufIdx++] = avancar(sc);
                        buf[bufIdx]   = '\0';
                    }
                    strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                    tok.tipo = TK_NUMERO_DECIMAL;
                    inserirSimbolo(buf, TK_NUMERO_DECIMAL);
                    return tok;
                } else {
                    strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                    tok.tipo = TK_NUMERO_INTEIRO;
                    inserirSimbolo(buf, TK_NUMERO_INTEIRO);
                    return tok;
                }
                break;

            /* ----- Estado 3: operador aritmético ----- */
            case 3:
                buf[0] = avancar(sc);
                buf[1] = '\0';
                strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                tok.tipo = TK_OP_ARITMETICO;
                return tok;

            /* ----- Estado 4: operador relacional ou atribuição ----- */
            case 4: {
                buf[0] = avancar(sc);
                buf[1] = '\0';
                /* Verifica operadores de dois caracteres */
                char next = peek(sc);
                if ((buf[0] == '<' || buf[0] == '>' ||
                     buf[0] == '!' || buf[0] == '=') && next == '=') {
                    buf[1] = avancar(sc);
                    buf[2] = '\0';
                    strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                    tok.tipo = TK_OP_RELACIONAL;
                } else if (buf[0] == '=') {
                    tok.tipo = TK_ATRIBUICAO;
                    strcpy(tok.lexema, "=");
                } else {
                    strncpy(tok.lexema, buf, TAM_LEXEMA - 1);
                    tok.tipo = TK_OP_RELACIONAL;
                }
                return tok;
            }

            /* ----- Estado 5: erro ----- */
            case 5:
                sc->erros++;
                printf("[ERRO LEXICO] Linha %d: Caractere invalido '%c' (cod %d). Recuperando...\n",
                       sc->linha, c, (unsigned char)c);
                avancar(sc); /* recuperação: ignora o caractere inválido */
                estado = 0;  /* reinicia do estado inicial */
                pularEspacos(sc);
                tok.linha = sc->linha;
                break;

            default:
                tok.tipo = TK_EOF;
                return tok;
        }
    }
}

/* ============================================================
 * FUNÇÃO PRINCIPAL DO SCANNER: analisa toda a entrada
 * ============================================================ */
void analisarEntrada(char *codigoFonte) {
    char semComentarios[TAM_ENTRADA];
    Scanner sc;
    Token tok;
    int contTokens = 0;

    /* Remove comentários antes de analisar */
    removerComentarios(codigoFonte, semComentarios, TAM_ENTRADA);

    initScanner(&sc, semComentarios);

    printf("\n========== TOKENS RECONHECIDOS ==========\n");
    printf("%-5s %-20s %-20s %-5s\n", "Nº", "LEXEMA", "TIPO", "LINHA");
    printf("------------------------------------------\n");

    do {
        tok = proximoToken(&sc);
        if (tok.tipo != TK_EOF && tok.tipo != TK_ERRO) {
            printf("%-5d %-20s %-20s %-5d\n",
                   ++contTokens, tok.lexema,
                   nomeTipoToken(tok.tipo), tok.linha);
        }
    } while (tok.tipo != TK_EOF);

    printf("==========================================\n");
    printf("Total de tokens: %d | Erros: %d\n", contTokens, sc.erros);

    imprimirTabela();
}

/* ============================================================
 * MAIN
 * ============================================================ */
int main() {
    char entrada[TAM_ENTRADA];
    char linha[256];
    int  total = 0;
    memset(entrada, 0, sizeof(entrada));

    inicializarPalavrasChave();

    printf("============================================\n");
    printf("  PROGRAMA 2 - Analisador Lexico\n");
    printf("  Disciplina: COMPILADORES - CEUB\n");
    printf("============================================\n");
    printf("Digite o codigo-fonte (encerre com uma linha contendo apenas '#'):\n\n");

    while (fgets(linha, sizeof(linha), stdin)) {
        /* '#' sozinho na linha indica fim da entrada */
        if (strcmp(linha, "#\n") == 0 || strcmp(linha, "#") == 0) break;
        int len = strlen(linha);
        if (total + len < TAM_ENTRADA - 1) {
            strcat(entrada, linha);
            total += len;
        }
    }

    analisarEntrada(entrada);

    return 0;
}
