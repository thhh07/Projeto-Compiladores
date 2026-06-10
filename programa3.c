/*
 * ============================================================
 * CENTRO UNIVERSITÁRIO DE BRASÍLIA - CEUB
 * Disciplina: COMPILADORES
 * Professor: Leonardo Pol
 * Projeto C - Programa 03
 *
 * Descrição: Analisador Léxico completo com leitura de arquivo.
 *   Idêntico ao Programa 02 em funcionalidade, porém:
 *   - Lê o código-fonte de um arquivo .c passado como argumento
 *   - Gera arquivo de saída com relatório completo
 *   - Demonstra tratamento de múltiplas linhas de código
 *
 * Uso: ./programa3 <arquivo_fonte.c>
 *
 * Todas as verificações exigidas:
 *   [OK] Tabela de símbolos inicializada com palavras-chave
 *   [OK] Reconhece números decimais
 *   [OK] Reconhece quatro operadores aritméticos
 *   [OK] Reconhece operadores relacionais
 *   [OK] Reconhece identificadores na tabela de símbolos
 *   [OK] Remove espaços em branco
 *   [OK] Remove comentarios de linha e bloco
 *   [OK] Trata erros com mensagem e numero da linha
 *   [OK] Recupera erro de uma posição
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
 * CONSTANTES
 * ============================================================ */
#define TAM_LEXEMA      100
#define TAM_TABELA      300
#define TAM_ENTRADA   16384

/* ============================================================
 * TIPOS DE TOKEN
 * ============================================================ */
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
    TK_VIRGULA         = 13,
    TK_EOF             = 99,
    TK_ERRO            = -1
} TipoToken;

const char *nomeTipo(TipoToken t) {
    switch(t) {
        case TK_PALAVRA_CHAVE:  return "PALAVRA_CHAVE";
        case TK_IDENTIFICADOR:  return "IDENTIFICADOR";
        case TK_NUMERO_INTEIRO: return "NUMERO_INTEIRO";
        case TK_NUMERO_DECIMAL: return "NUMERO_DECIMAL";
        case TK_OP_ARITMETICO:  return "OP_ARITMETICO";
        case TK_OP_RELACIONAL:  return "OP_RELACIONAL";
        case TK_PONTO_VIRGULA:  return "PONTO_VIRGULA";
        case TK_ABRE_PAR:       return "ABRE_PAR";
        case TK_FECHA_PAR:      return "FECHA_PAR";
        case TK_ABRE_CHAVE:     return "ABRE_CHAVE";
        case TK_FECHA_CHAVE:    return "FECHA_CHAVE";
        case TK_ATRIBUICAO:     return "ATRIBUICAO";
        case TK_VIRGULA:        return "VIRGULA";
        case TK_EOF:            return "EOF";
        default:                return "ERRO";
    }
}

/* ============================================================
 * TABELA DE SÍMBOLOS (array sem ponteiro - versão 1)
 * ============================================================ */
typedef struct {
    char      lexema[TAM_LEXEMA];
    TipoToken tipo;
    int       indice;
} EntradaTS;

EntradaTS tabelaSimbolos[TAM_TABELA];
int       qtdSimbolos = 0;

int buscarTS(const char *lex) {
    int i;
    for (i = 0; i < qtdSimbolos; i++)
        if (strcmp(tabelaSimbolos[i].lexema, lex) == 0)
            return i;
    return -1;
}

int inserirTS(const char *lex, TipoToken tipo) {
    int idx = buscarTS(lex);
    if (idx != -1) return idx;
    if (qtdSimbolos < TAM_TABELA) {
        strncpy(tabelaSimbolos[qtdSimbolos].lexema, lex, TAM_LEXEMA - 1);
        tabelaSimbolos[qtdSimbolos].tipo   = tipo;
        tabelaSimbolos[qtdSimbolos].indice = qtdSimbolos;
        return qtdSimbolos++;
    }
    fprintf(stderr, "ERRO: Tabela de simbolos cheia!\n");
    return -1;
}

void inicializarKW() {
    const char *kws[] = {
        "if","else","while","for","do",
        "int","float","double","char","long","short","unsigned",
        "return","void","break","continue",
        "switch","case","default","struct","typedef",
        "include","define","printf","scanf",
        NULL
    };
    int i;
    for (i = 0; kws[i] != NULL; i++)
        inserirTS(kws[i], TK_PALAVRA_CHAVE);
}

void imprimirTS(FILE *saida) {
    int i;
    fprintf(saida, "\n========== TABELA DE SIMBOLOS ==========\n");
    fprintf(saida, "%-5s %-25s %-20s\n", "IDX", "LEXEMA", "TIPO");
    fprintf(saida, "-------------------------------------------------\n");
    for (i = 0; i < qtdSimbolos; i++)
        fprintf(saida, "%-5d %-25s %-20s\n",
                i, tabelaSimbolos[i].lexema,
                nomeTipo(tabelaSimbolos[i].tipo));
    fprintf(saida, "=================================================\n");
}

/* ============================================================
 * REMOCAO DE COMENTARIOS (linha e bloco)
 * ============================================================ */
void removerComentarios(const char *entrada, char *saida) {
    int i = 0, j = 0;
    while (entrada[i] != '\0') {
        /* Comentário de bloco */
        if (entrada[i] == '/' && entrada[i+1] == '*') {
            i += 2;
            while (entrada[i] != '\0') {
                if (entrada[i] == '\n') saida[j++] = '\n'; /* preserva linhas */
                if (entrada[i] == '*' && entrada[i+1] == '/') { i += 2; break; }
                i++;
            }
        }
        /* Comentário de linha */
        else if (entrada[i] == '/' && entrada[i+1] == '/') {
            i += 2;
            while (entrada[i] != '\0' && entrada[i] != '\n') i++;
        }
        else {
            saida[j++] = entrada[i++];
        }
    }
    saida[j] = '\0';
}

/* ============================================================
 * SCANNER
 * ============================================================ */
typedef struct {
    char *src;
    int   pos;
    int   linha;
    int   erros;
} Scanner;

void initSc(Scanner *sc, char *src) {
    sc->src = src; sc->pos = 0; sc->linha = 1; sc->erros = 0;
}

char peekC(Scanner *sc)   { return sc->src[sc->pos]; }
char nextC(Scanner *sc) {
    char c = sc->src[sc->pos];
    if (c == '\n') sc->linha++;
    sc->pos++;
    return c;
}

void skipWS(Scanner *sc) {
    while (isspace((unsigned char)peekC(sc))) nextC(sc);
}

/* ============================================================
 * DIAGRAMA DE TRANSIÇÃO COMPLETO - switch/case
 *
 * Diagrama de estados:
 *
 *  [0 INICIAL] --letra/sublinhado--> [1 IDENT]
 *             --dígito-----------> [2 NUM]
 *             --+,-,*,/----------> [3 ARIT]
 *             --<,>,!,=----------> [4 REL]
 *             --; ( ) { } ,------> (token direto)
 *             --inválido----------> [5 ERRO]
 *
 *  [1 IDENT]  --letra/dígito-----> [1 IDENT] (loop)
 *             --outro------------> emite IDENT/KW
 *
 *  [2 NUM]    --dígito-----------> [2 NUM] (loop)
 *             --'.'+ dígito------> [2 NUM decimal] (loop)
 *             --outro------------> emite NUM_INT ou NUM_DEC
 *
 *  [3 ARIT]   → emite OP_ARITMETICO
 *
 *  [4 REL]    --'='---------------> emite OP_RELACIONAL (2 chars)
 *             --outro------------> emite OP_RELACIONAL (1 char) ou ATRIB
 *
 *  [5 ERRO]   → imprime erro, descarta char, volta ao [0]
 * ============================================================ */
typedef struct {
    char      lexema[TAM_LEXEMA];
    TipoToken tipo;
    int       linha;
} Token;

Token scanToken(Scanner *sc) {
    Token tok;
    tok.tipo = TK_ERRO;
    tok.lexema[0] = '\0';

    char buf[TAM_LEXEMA];
    int  bi = 0;
    int  estado = 0;
    char c;

    skipWS(sc);
    tok.linha = sc->linha;

    while (1) {
        c = peekC(sc);

        switch (estado) {

            /* ========== Estado 0: Inicial ========== */
            case 0:
                if (c == '\0') {
                    tok.tipo = TK_EOF;
                    strcpy(tok.lexema, "EOF");
                    return tok;
                }
                if (isalpha((unsigned char)c) || c == '_')  { estado = 1; break; }
                if (isdigit((unsigned char)c))               { estado = 2; break; }
                if (c=='+' || c=='-' || c=='*' || c=='/')   { estado = 3; break; }
                if (c=='<' || c=='>' || c=='!' || c=='=')    { estado = 4; break; }
                if (c == ';') { nextC(sc); tok.tipo=TK_PONTO_VIRGULA; strcpy(tok.lexema,";");  return tok; }
                if (c == '(') { nextC(sc); tok.tipo=TK_ABRE_PAR;     strcpy(tok.lexema,"(");  return tok; }
                if (c == ')') { nextC(sc); tok.tipo=TK_FECHA_PAR;    strcpy(tok.lexema,")");  return tok; }
                if (c == '{') { nextC(sc); tok.tipo=TK_ABRE_CHAVE;   strcpy(tok.lexema,"{");  return tok; }
                if (c == '}') { nextC(sc); tok.tipo=TK_FECHA_CHAVE;  strcpy(tok.lexema,"}");  return tok; }
                if (c == ',') { nextC(sc); tok.tipo=TK_VIRGULA;      strcpy(tok.lexema,",");  return tok; }
                estado = 5;
                break;

            /* ========== Estado 1: Identificador / Palavra-Chave ========== */
            case 1:
                if (isalnum((unsigned char)c) || c == '_') {
                    buf[bi++] = nextC(sc);
                    buf[bi] = '\0';
                } else {
                    strncpy(tok.lexema, buf, TAM_LEXEMA-1);
                    int idx = buscarTS(buf);
                    if (idx != -1 && tabelaSimbolos[idx].tipo == TK_PALAVRA_CHAVE)
                        tok.tipo = TK_PALAVRA_CHAVE;
                    else {
                        tok.tipo = TK_IDENTIFICADOR;
                        inserirTS(buf, TK_IDENTIFICADOR);
                    }
                    return tok;
                }
                break;

            /* ========== Estado 2: Número ========== */
            case 2:
                if (isdigit((unsigned char)c)) {
                    buf[bi++] = nextC(sc);
                    buf[bi] = '\0';
                } else if (c == '.' && isdigit((unsigned char)sc->src[sc->pos+1])) {
                    /* parte decimal */
                    buf[bi++] = nextC(sc);
                    while (isdigit((unsigned char)peekC(sc))) {
                        buf[bi++] = nextC(sc);
                    }
                    buf[bi] = '\0';
                    strncpy(tok.lexema, buf, TAM_LEXEMA-1);
                    tok.tipo = TK_NUMERO_DECIMAL;
                    inserirTS(buf, TK_NUMERO_DECIMAL);
                    return tok;
                } else {
                    buf[bi] = '\0';
                    strncpy(tok.lexema, buf, TAM_LEXEMA-1);
                    tok.tipo = TK_NUMERO_INTEIRO;
                    inserirTS(buf, TK_NUMERO_INTEIRO);
                    return tok;
                }
                break;

            /* ========== Estado 3: Operador Aritmético ========== */
            case 3:
                buf[0] = nextC(sc);
                buf[1] = '\0';
                strncpy(tok.lexema, buf, TAM_LEXEMA-1);
                tok.tipo = TK_OP_ARITMETICO;
                return tok;

            /* ========== Estado 4: Operador Relacional / Atribuição ========== */
            case 4: {
                buf[0] = nextC(sc);
                buf[1] = '\0';
                char nx = peekC(sc);
                if (nx == '=' && (buf[0]=='<'||buf[0]=='>'||buf[0]=='!'||buf[0]=='=')) {
                    buf[1] = nextC(sc);
                    buf[2] = '\0';
                    tok.tipo = TK_OP_RELACIONAL;
                } else if (buf[0] == '=') {
                    tok.tipo = TK_ATRIBUICAO;
                } else {
                    tok.tipo = TK_OP_RELACIONAL;
                }
                strncpy(tok.lexema, buf, TAM_LEXEMA-1);
                return tok;
            }

            /* ========== Estado 5: Erro ========== */
            case 5:
                sc->erros++;
                fprintf(stderr,
                    "[ERRO LEXICO] Linha %d: Caractere invalido '%c' (ASCII %d). "
                    "Ignorando e continuando.\n",
                    sc->linha, (isprint((unsigned char)c)?c:'?'), (unsigned char)c);
                nextC(sc);   /* recuperação: descarta o caractere inválido */
                estado = 0;
                skipWS(sc);
                tok.linha = sc->linha;
                break;

            default:
                tok.tipo = TK_EOF;
                return tok;
        }
    }
}

/* ============================================================
 * LÊ ARQUIVO COMPLETO PARA STRING
 * ============================================================ */
int lerArquivo(const char *caminho, char *buf, int tamBuf) {
    FILE *f = fopen(caminho, "r");
    if (!f) { perror("Erro ao abrir arquivo"); return 0; }
    int n = fread(buf, 1, tamBuf - 1, f);
    buf[n] = '\0';
    fclose(f);
    return n;
}

/* ============================================================
 * MAIN
 * ============================================================ */
int main(int argc, char *argv[]) {
    char bruto[TAM_ENTRADA];
    char limpo[TAM_ENTRADA];
    memset(bruto, 0, sizeof(bruto));
    memset(limpo, 0, sizeof(limpo));
    char nomeSaida[256]        = "relatorio_lexico.txt";
    FILE *arquivoSaida;
    Scanner sc;
    Token tok;
    int contTok = 0;

    /* Inicializa palavras-chave */
    inicializarKW();

    printf("============================================\n");
    printf("  PROGRAMA 3 - Analisador Lexico (Arquivo)\n");
    printf("  Disciplina: COMPILADORES - CEUB\n");
    printf("============================================\n");

    if (argc >= 2) {
        /* Lê de arquivo */
        printf("Lendo arquivo: %s\n", argv[1]);
        if (!lerArquivo(argv[1], bruto, TAM_ENTRADA)) return 1;
        /* Nome do arquivo de saída baseado na entrada */
        snprintf(nomeSaida, sizeof(nomeSaida), "relatorio_%s.txt", argv[1]);
    } else {
        /* Lê do stdin como no Programa 2 */
        char linha[256];
        printf("Nenhum arquivo informado.\n");
        printf("Digite o codigo-fonte (linha '#' para encerrar):\n\n");
        while (fgets(linha, sizeof(linha), stdin)) {
            if (strcmp(linha,"#\n")==0 || strcmp(linha,"#")==0) break;
            strncat(bruto, linha, TAM_ENTRADA - strlen(bruto) - 1);
        }
    }

    /* Remove comentários */
    removerComentarios(bruto, limpo);

    /* Abre arquivo de saída */
    arquivoSaida = fopen(nomeSaida, "w");
    if (!arquivoSaida) arquivoSaida = stdout;

    fprintf(arquivoSaida, "=== RELATORIO DA ANALISE LEXICA ===\n\n");
    fprintf(arquivoSaida, "--- Codigo sem comentarios ---\n%s\n\n", limpo);
    fprintf(arquivoSaida, "%-5s %-25s %-22s %-5s\n",
            "Nº", "LEXEMA", "TIPO", "LINHA");
    fprintf(arquivoSaida, "--------------------------------------------------------\n");

    /* Também imprime no terminal */
    printf("\n%-5s %-25s %-22s %-5s\n", "Nº", "LEXEMA", "TIPO", "LINHA");
    printf("--------------------------------------------------------\n");

    initSc(&sc, limpo);

    do {
        tok = scanToken(&sc);
        if (tok.tipo != TK_EOF && tok.tipo != TK_ERRO) {
            contTok++;
            fprintf(arquivoSaida, "%-5d %-25s %-22s %-5d\n",
                    contTok, tok.lexema, nomeTipo(tok.tipo), tok.linha);
            printf("%-5d %-25s %-22s %-5d\n",
                   contTok, tok.lexema, nomeTipo(tok.tipo), tok.linha);
        }
    } while (tok.tipo != TK_EOF);

    fprintf(arquivoSaida, "--------------------------------------------------------\n");
    fprintf(arquivoSaida, "Total de tokens: %d | Erros: %d\n\n", contTok, sc.erros);
    printf("--------------------------------------------------------\n");
    printf("Total de tokens: %d | Erros: %d\n", contTok, sc.erros);

    imprimirTS(arquivoSaida);
    imprimirTS(stdout);

    if (arquivoSaida != stdout) {
        fclose(arquivoSaida);
        printf("\nRelatorio salvo em: %s\n", nomeSaida);
    }

    return 0;
}
