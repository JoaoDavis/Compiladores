#ifndef LEXICO_H
#define LEXICO_H

#include <stddef.h>

typedef struct {
    const char *tipo;
    size_t inicio, tamanho, linha;
} Token;

typedef struct {
    const char *codigo, *mensagem;
    size_t inicio, tamanho, linha;
} ErroLexico;

typedef struct {
    Token *tokens;
    size_t quantidade_tokens, capacidade_tokens;
    ErroLexico *erros;
    size_t quantidade_erros, capacidade_erros;
} ResultadoLexico;

/* Os lexemas apontam para fatias da entrada, que deve continuar viva até a impressão. */
int analisar_lexico(const unsigned char *entrada, size_t tamanho, ResultadoLexico *resultado);
void liberar_resultado_lexico(ResultadoLexico *resultado);
void imprimir_resultado_lexico(const unsigned char *entrada, const ResultadoLexico *resultado);
void imprimir_lexema(const unsigned char *entrada, size_t tamanho);

#endif
