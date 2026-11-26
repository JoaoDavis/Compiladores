#include <stdio.h>
#include <string.h>
#include "lexico.h"
#include "sintatico.h"

static int estrutura_valida(const NoSintatico *no, size_t tamanho) {
    size_t i;
    if (!no || no->recuperado || no->inicio > no->fim || no->fim > tamanho || !no->linha)
        return 0;
    if ((no->tipo == NO_OPERACAO || no->tipo == NO_ATRIBUICAO ||
         no->tipo == NO_CONDICIONAL || no->tipo == NO_ACESSO ||
         no->tipo == NO_CHAMADA || no->tipo == NO_CASCATA) &&
        no->operador_inicio == no->operador_fim) return 0;
    if (no->operador_inicio || no->operador_fim) {
        if (no->operador_inicio < no->inicio || no->operador_inicio >= no->operador_fim ||
            no->operador_fim > no->fim) return 0;
    }
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (!filho || filho->inicio < no->inicio || filho->fim > no->fim ||
            !estrutura_valida(filho, tamanho)) return 0;
    }
    return 1;
}

int main(void) {
    char linha[4096], fonte[4200];
    while (fgets(linha, sizeof(linha), stdin)) {
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        size_t fim = strcspn(linha, "\r\n");
        if (!linha[fim] && !feof(stdin)) {
            fputs("Expressao excede o limite do comparador\n", stderr);
            return 1;
        }
        linha[fim] = 0;
        snprintf(fonte, sizeof(fonte), "void f() { var result = %s; }", linha);
        if (!analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico)) return 1;
        if (!analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico)) {
            liberar_resultado_lexico(&lexico);
            return 1;
        }
        if (sintatico.valido && !estrutura_valida(sintatico.raiz, strlen(fonte))) {
            fprintf(stderr, "AST com faixas invalidas: %s\n", linha);
            liberar_resultado_sintatico(&sintatico);
            liberar_resultado_lexico(&lexico);
            return 1;
        }
        puts(sintatico.valido ? "1" : "0");
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
    return 0;
}
