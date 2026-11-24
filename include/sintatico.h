#ifndef SINTATICO_H
#define SINTATICO_H

#include <stddef.h>
#include "lexico.h"

typedef enum {
    NO_UNIDADE,
    NO_FUNCAO,
    NO_TIPO,
    NO_NOME,
    NO_BLOCO,
    NO_RETORNO,
    NO_RECUPERADO
} TipoNoSintatico;

typedef struct NoSintatico {
    TipoNoSintatico tipo;
    size_t inicio, fim, linha;
    int recuperado;
    struct NoSintatico **filhos;
    size_t quantidade_filhos;
} NoSintatico;

typedef struct {
    size_t inicio, tamanho, linha;
    const char *esperado, *mensagem;
} ErroSintatico;

typedef struct {
    NoSintatico *raiz;
    ErroSintatico *erros;
    size_t quantidade_erros;
    int valido;
} ResultadoSintatico;

/* Retorna zero apenas em falha de memória. A entrada e o resultado léxico
   devem permanecer vivos durante a análise e a impressão. */
int analisar_sintatico(const unsigned char *entrada, size_t tamanho,
                      const ResultadoLexico *lexico, ResultadoSintatico *resultado);
void liberar_resultado_sintatico(ResultadoSintatico *resultado);
void imprimir_resultado_sintatico(const unsigned char *entrada,
                                 const ResultadoSintatico *resultado);

#endif
