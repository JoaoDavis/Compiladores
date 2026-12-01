#ifndef SEMANTICO_H
#define SEMANTICO_H

#include <stddef.h>
#include "lexico.h"
#include "sintatico.h"

typedef struct {
    size_t linha;
    size_t inicio, tamanho;
    const char *codigo;
    const char *mensagem;
} ErroSemantico;

typedef struct {
    char *nome;
    const char *categoria;
    char *tipo;
    char *dono; /* nome do tipo dono quando categoria e membro (ou NULL) */
    size_t linha;
    size_t inicio, tamanho;
} EntradaSimbolo;

typedef struct {
    EntradaSimbolo *simbolos;
    size_t quantidade_simbolos;
    ErroSemantico *erros;
    size_t quantidade_erros;
    int valido;
} ResultadoSemantico;

/* Retorna zero apenas em falha de memória. A entrada, o resultado léxico e o
   sintático devem permanecer vivos durante a análise e a impressão. */
int analisar_semantico(const unsigned char *entrada, size_t tamanho,
                       const ResultadoLexico *lexico,
                       const ResultadoSintatico *sintatico,
                       ResultadoSemantico *resultado);
void liberar_resultado_semantico(ResultadoSemantico *resultado);
void imprimir_resultado_semantico(const unsigned char *entrada,
                                  const ResultadoSemantico *resultado);

#endif
