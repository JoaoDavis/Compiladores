#include "semantico.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const AMBIENTE_EMBUTIDO[] = {
    "void", "dynamic", "Object", "Null", "bool", "int", "double", "num",
    "String", "List", "Map", "Set", "Record", "print"
};

static void zerar(ResultadoSemantico *resultado) {
    resultado->simbolos = NULL;
    resultado->quantidade_simbolos = 0;
    resultado->erros = NULL;
    resultado->quantidade_erros = 0;
    resultado->valido = 0;
}

static int acrescentar_simbolo(ResultadoSemantico *resultado, const char *nome,
                               const char *categoria, const char *tipo,
                               size_t linha, size_t inicio, size_t tamanho) {
    EntradaSimbolo *novo;
    EntradaSimbolo *lista = realloc(resultado->simbolos,
        (resultado->quantidade_simbolos + 1) * sizeof *lista);
    if (!lista) return 0;
    resultado->simbolos = lista;
    novo = &lista[resultado->quantidade_simbolos];
    novo->nome = nome ? malloc(strlen(nome) + 1) : NULL;
    if (nome && !novo->nome) return 0;
    if (novo->nome) memcpy(novo->nome, nome, strlen(nome) + 1);
    novo->categoria = categoria;
    novo->tipo = NULL;
    if (tipo) {
        novo->tipo = malloc(strlen(tipo) + 1);
        if (!novo->tipo) {
            free(novo->nome);
            novo->nome = NULL;
            return 0;
        }
        memcpy(novo->tipo, tipo, strlen(tipo) + 1);
    }
    novo->linha = linha;
    novo->inicio = inicio;
    novo->tamanho = tamanho;
    ++resultado->quantidade_simbolos;
    return 1;
}

static int semear_ambiente_embutido(ResultadoSemantico *resultado) {
    size_t i;
    for (i = 0; i < sizeof AMBIENTE_EMBUTIDO / sizeof AMBIENTE_EMBUTIDO[0]; ++i) {
        if (!acrescentar_simbolo(resultado, AMBIENTE_EMBUTIDO[i], "embutido",
                                 NULL, 0, 0, 0))
            return 0;
    }
    return 1;
}

static void imprimir_numero(size_t numero) {
    printf("%zu", numero);
}

int analisar_semantico(const unsigned char *entrada, size_t tamanho,
                       const ResultadoLexico *lexico,
                       const ResultadoSintatico *sintatico,
                       ResultadoSemantico *resultado) {
    (void)entrada;
    (void)tamanho;
    (void)lexico;
    (void)sintatico;
    if (!resultado) return 0;
    zerar(resultado);
    if (!semear_ambiente_embutido(resultado)) {
        liberar_resultado_semantico(resultado);
        return 0;
    }
    resultado->valido = 1;
    return 1;
}

void liberar_resultado_semantico(ResultadoSemantico *resultado) {
    size_t i;
    if (!resultado) return;
    for (i = 0; i < resultado->quantidade_simbolos; ++i) {
        free(resultado->simbolos[i].nome);
        free(resultado->simbolos[i].tipo);
    }
    free(resultado->simbolos);
    free(resultado->erros);
    zerar(resultado);
}

void imprimir_resultado_semantico(const unsigned char *entrada,
                                  const ResultadoSemantico *resultado) {
    size_t i;
    puts("\nLinha | Codigo | Encontrado | Mensagem");
    if (!resultado->quantidade_erros) puts("Nenhum erro semantico");
    for (i = 0; i < resultado->quantidade_erros; ++i) {
        const ErroSemantico *e = &resultado->erros[i];
        imprimir_numero(e->linha);
        fputs(" | ", stdout);
        fputs(e->codigo ? e->codigo : "", stdout);
        fputs(" | ", stdout);
        if (e->tamanho) imprimir_lexema(entrada + e->inicio, e->tamanho);
        else fputs("-", stdout);
        printf(" | %s\n", e->mensagem ? e->mensagem : "");
    }
    printf("Resultado: %s\n",
           resultado->valido ? "semantica valida" : "semantica invalida");
}
