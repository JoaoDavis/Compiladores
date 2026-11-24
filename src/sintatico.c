#include "sintatico.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const unsigned char *entrada;
    size_t tamanho;
    const ResultadoLexico *lexico;
    ResultadoSintatico *resultado;
    size_t posicao;
    int sem_memoria;
} Parser;

static const Token *atual(const Parser *p) {
    return &p->lexico->tokens[p->posicao];
}

static int lexema_igual(const Parser *p, const Token *t, const char *texto) {
    size_t n = strlen(texto);
    return p->entrada && t->tamanho == n && t->inicio <= p->tamanho &&
           n <= p->tamanho - t->inicio &&
           memcmp(p->entrada + t->inicio, texto, n) == 0;
}

static int aceita(const Parser *p, const char *texto) {
    return lexema_igual(p, atual(p), texto);
}

static int fim(const Parser *p) {
    return strcmp(atual(p)->tipo, "EOF") == 0;
}

static int nome(const Parser *p) {
    return strcmp(atual(p)->tipo, "IDENTIFICADOR") == 0;
}

static const Token *consumir(Parser *p) {
    const Token *t = atual(p);
    if (!fim(p)) ++p->posicao;
    return t;
}

static NoSintatico *novo_no(Parser *p, TipoNoSintatico tipo,
                           size_t inicio, size_t fim_no, size_t linha) {
    NoSintatico *no = calloc(1, sizeof(*no));
    if (!no) { p->sem_memoria = 1; return NULL; }
    no->tipo = tipo;
    no->inicio = inicio;
    no->fim = fim_no;
    no->linha = linha;
    return no;
}

static void liberar_no(NoSintatico *no) {
    size_t i;
    if (!no) return;
    for (i = 0; i < no->quantidade_filhos; ++i) liberar_no(no->filhos[i]);
    free(no->filhos);
    free(no);
}

static void filho(Parser *p, NoSintatico *pai, NoSintatico *crianca) {
    NoSintatico **novos;
    if (!crianca || !pai) { liberar_no(crianca); return; }
    if (pai->quantidade_filhos == (size_t)-1 / sizeof(*novos)) {
        p->sem_memoria = 1;
        liberar_no(crianca);
        return;
    }
    novos = realloc(pai->filhos, (pai->quantidade_filhos + 1) * sizeof(*novos));
    if (!novos) { p->sem_memoria = 1; liberar_no(crianca); return; }
    pai->filhos = novos;
    pai->filhos[pai->quantidade_filhos++] = crianca;
    if (crianca->recuperado) pai->recuperado = 1;
}

static void erro(Parser *p, const char *esperado, const char *mensagem) {
    ErroSintatico *novos;
    ResultadoSintatico *r = p->resultado;
    const Token *t = atual(p);
    if (r->quantidade_erros == (size_t)-1 / sizeof(*novos)) {
        p->sem_memoria = 1;
        return;
    }
    novos = realloc(r->erros, (r->quantidade_erros + 1) * sizeof(*novos));
    if (!novos) { p->sem_memoria = 1; return; }
    r->erros = novos;
    r->erros[r->quantidade_erros++] = (ErroSintatico){
        t->inicio, t->tamanho, t->linha, esperado, mensagem
    };
    r->valido = 0;
}

static int exigir(Parser *p, const char *texto, NoSintatico *no) {
    if (aceita(p, texto)) { consumir(p); return 1; }
    erro(p, texto, "Token esperado ausente");
    if (no) no->recuperado = 1;
    return 0;
}

static NoSintatico *no_token(Parser *p, TipoNoSintatico tipo) {
    const Token *t = consumir(p);
    return novo_no(p, tipo, t->inicio, t->inicio + t->tamanho, t->linha);
}

static NoSintatico *bloco(Parser *p) {
    const Token *abertura = atual(p);
    NoSintatico *no = novo_no(p, NO_BLOCO, abertura->inicio,
                             abertura->inicio, abertura->linha);
    if (!no) return NULL;
    if (!exigir(p, "{", no)) return no;
    while (!fim(p) && !aceita(p, "}") && !p->sem_memoria) {
        size_t antes = p->posicao;
        if (aceita(p, "{")) {
            filho(p, no, bloco(p));
        } else if (aceita(p, "return")) {
            const Token *inicio = consumir(p);
            NoSintatico *retorno = novo_no(p, NO_RETORNO, inicio->inicio,
                                            inicio->inicio + inicio->tamanho,
                                            inicio->linha);
            if (aceita(p, ";")) {
                const Token *ponto = consumir(p);
                if (retorno) retorno->fim = ponto->inicio + ponto->tamanho;
            } else {
                erro(p, ";", "Esta etapa aceita apenas retorno sem expressao");
                if (retorno) retorno->recuperado = 1;
                while (!fim(p) && !aceita(p, ";") && !aceita(p, "}")) consumir(p);
                if (aceita(p, ";")) consumir(p);
            }
            filho(p, no, retorno);
        } else if (aceita(p, ";")) {
            consumir(p);
        } else {
            erro(p, "comando suportado", "Comando ainda nao implementado");
            no->recuperado = 1;
            while (!fim(p) && !aceita(p, ";") && !aceita(p, "}")) consumir(p);
            if (aceita(p, ";")) consumir(p);
        }
        if (p->posicao == antes && !fim(p)) consumir(p);
    }
    if (aceita(p, "}")) {
        const Token *fechamento = consumir(p);
        no->fim = fechamento->inicio + fechamento->tamanho;
    } else {
        erro(p, "}", "Bloco nao terminado");
        no->recuperado = 1;
        no->fim = atual(p)->inicio;
    }
    return no;
}

static NoSintatico *funcao(Parser *p) {
    const Token *inicio = atual(p);
    NoSintatico *no = novo_no(p, NO_FUNCAO, inicio->inicio,
                             inicio->inicio, inicio->linha);
    if (!no) return NULL;
    if (aceita(p, "void")) {
        filho(p, no, no_token(p, NO_TIPO));
    } else if (nome(p) && p->posicao + 1 < p->lexico->quantidade_tokens &&
               strcmp(p->lexico->tokens[p->posicao + 1].tipo, "IDENTIFICADOR") == 0) {
        filho(p, no, no_token(p, NO_TIPO));
    }
    if (nome(p)) filho(p, no, no_token(p, NO_NOME));
    else { erro(p, "nome da funcao", "Nome de funcao esperado"); no->recuperado = 1; }
    if (!exigir(p, "(", no)) {
        while (!fim(p) && !aceita(p, "(") && !aceita(p, "{") && !aceita(p, ";")) consumir(p);
        if (aceita(p, "(")) consumir(p);
    }
    if (!aceita(p, ")") && !aceita(p, "{") && !fim(p)) {
        erro(p, ")", "Parametros ainda nao implementados");
        no->recuperado = 1;
        while (!fim(p) && !aceita(p, ")") && !aceita(p, "{")) consumir(p);
    }
    exigir(p, ")", no);
    filho(p, no, bloco(p));
    if (no->quantidade_filhos) no->fim = no->filhos[no->quantidade_filhos - 1]->fim;
    if (no->quantidade_filhos && no->filhos[no->quantidade_filhos - 1]->recuperado)
        no->recuperado = 1;
    return no;
}

int analisar_sintatico(const unsigned char *entrada, size_t tamanho,
                      const ResultadoLexico *lexico, ResultadoSintatico *resultado) {
    Parser p;
    if (!resultado || !lexico || !lexico->quantidade_tokens || (!entrada && tamanho))
        return 0;
    memset(resultado, 0, sizeof(*resultado));
    p = (Parser){entrada, tamanho, lexico, resultado, 0, 0};
    resultado->valido = lexico->quantidade_erros == 0;
    while (strcmp(atual(&p)->tipo, "BOM") == 0 ||
           strcmp(atual(&p)->tipo, "SCRIPT_TAG") == 0) consumir(&p);
    resultado->raiz = novo_no(&p, NO_UNIDADE, 0, tamanho, 1);
    if (!resultado->raiz) return 0;
    if (lexico->quantidade_erros) resultado->raiz->recuperado = 1;
    while (!fim(&p) && !p.sem_memoria) {
        size_t antes = p.posicao;
        if (nome(&p) || aceita(&p, "void")) {
            filho(&p, resultado->raiz, funcao(&p));
        } else {
            const Token *t = atual(&p);
            erro(&p, "declaracao superior", "Declaracao ainda nao implementada");
            resultado->raiz->recuperado = 1;
            filho(&p, resultado->raiz, novo_no(&p, NO_RECUPERADO,
                  t->inicio, t->inicio + t->tamanho, t->linha));
            consumir(&p);
        }
        if (p.posicao == antes && !fim(&p)) consumir(&p);
    }
    if (p.sem_memoria) { liberar_resultado_sintatico(resultado); return 0; }
    return 1;
}

void liberar_resultado_sintatico(ResultadoSintatico *resultado) {
    if (!resultado) return;
    liberar_no(resultado->raiz);
    free(resultado->erros);
    memset(resultado, 0, sizeof(*resultado));
}

static void imprimir_linha(size_t linha) {
    char digitos[3 * sizeof(size_t) + 1];
    size_t n = 0;
    do { digitos[n++] = (char)('0' + linha % 10); linha /= 10; } while (linha);
    while (n) putchar(digitos[--n]);
}

void imprimir_resultado_sintatico(const unsigned char *entrada,
                                 const ResultadoSintatico *resultado) {
    size_t i;
    puts("\nLinha | Encontrado | Esperado | Mensagem");
    if (!resultado->quantidade_erros) puts("Nenhum erro sintatico");
    for (i = 0; i < resultado->quantidade_erros; ++i) {
        const ErroSintatico *e = &resultado->erros[i];
        imprimir_linha(e->linha);
        fputs(" | ", stdout);
        if (e->tamanho) imprimir_lexema(entrada + e->inicio, e->tamanho);
        else fputs("EOF", stdout);
        printf(" | %s | %s\n", e->esperado, e->mensagem);
    }
    printf("Resultado: %s\n", resultado->valido ? "sintaxe valida" : "sintaxe invalida");
}
