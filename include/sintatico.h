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
    NO_RECUPERADO,
    NO_DIRETIVA,
    NO_ANOTACAO,
    NO_VARIAVEL,
    NO_PARAMETRO,
    NO_CLASSE,
    NO_MIXIN,
    NO_ENUM,
    NO_EXTENSAO,
    NO_TYPEDEF,
    NO_MEMBRO,
    NO_COMANDO,
    NO_IF,
    NO_FOR,
    NO_WHILE,
    NO_SWITCH,
    NO_CASE,
    NO_TRY,
    NO_EXPRESSAO,
    NO_LITERAL,
    NO_CHAMADA,
    NO_ACESSO,
    NO_OPERACAO,
    NO_ATRIBUICAO,
    NO_CONDICIONAL,
    NO_CASCATA,
    NO_COLECAO,
    NO_REGISTRO,
    NO_STRING,
    NO_INTERPOLACAO,
    NO_PADRAO,
    NO_EXTENSAO_TIPO,
    NO_APLICACAO_MIXIN,
    NO_ENTRADA_ENUM,
    NO_REPRESENTACAO,
    NO_CONSTRUTOR,
    NO_FACTORY,
    NO_OPERADOR,
    NO_INICIALIZADOR,
    NO_REDIRECIONAMENTO,
    NO_GUARDA,
    NO_MODIFICADOR_FUNCAO
} TipoNoSintatico;

typedef struct NoSintatico {
    TipoNoSintatico tipo;
    size_t inicio, fim, linha;
    /* Faixa [inicio, fim) do operador; zero quando o no nao tem operador. */
    size_t operador_inicio, operador_fim;
    int recuperado;
    struct NoSintatico **filhos;
    size_t quantidade_filhos;
} NoSintatico;

/* Em uma chamada, a lista de argumentos e um NO_PARAMETRO. Um argumento
   nomeado e outro NO_PARAMETRO dentro dessa lista, com o nome e o valor como
   filhos, nessa ordem; argumentos posicionais sao filhos diretos da lista.
   Em NO_REGISTRO, um campo nomeado e um NO_EXPRESSAO com nome e valor como
   filhos; campos posicionais sao filhos diretos do registro.
   Em NO_COLECAO, elementos simples, entradas de mapa e expansoes sao
   NO_EXPRESSAO. Entradas tem chave e valor nessa ordem. A faixa do operador
   identifica ':', '...', '...?' ou '?'. Chaves e valores precedidos de '?'
   usam um NO_EXPRESSAO cuja faixa de operador aponta para o prefixo e
   cujo unico filho e a expressao.
   Em NO_TIPO, campos de registro e parametros de tipos de funcao sao
   NO_PARAMETRO, com anotacoes, tipo e nome (quando presente) como filhos.
   A lista de uma cauda Function e os grupos delimitados por [] ou {}
   tambem sao NO_PARAMETRO, com a faixa incluindo os delimitadores.
   NO_EXTENSAO_TIPO agrupa nome, parametros de tipo opcionais,
   NO_REPRESENTACAO quando presente, interfaces e membros. A representacao
   agrupa o nome opcional do construtor, anotacoes, tipo e nome do campo.
   NO_APLICACAO_MIXIN agrupa nome, parametros de tipo opcionais, tipo base,
   tipos dos mixins e interfaces. NO_ENUM tem filhos NO_ENTRADA_ENUM
   antes dos membros. NO_CONSTRUTOR e NO_FACTORY incluem a lista de
   parametros e, conforme a forma, NO_INICIALIZADOR ou NO_REDIRECIONAMENTO.
   Em NO_OPERADOR, a faixa do operador cobre o simbolo da assinatura.
   NO_GUARDA inclui o 'when' na faixa do no e na faixa do operador.
   Seu unico filho e a expressao, e a guarda segue o NO_PADRAO.
   NO_MODIFICADOR_FUNCAO e um filho sem descendentes antes do corpo;
   sua faixa cobre 'async', 'async*' ou 'sync*'.
   Em NO_FOR, a faixa do operador identifica 'await' quando presente.
   Em um NO_COMANDO de yield, a faixa do operador cobre 'yield' ou
   'yield*' e o filho e a expressao emitida. */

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
void imprimir_ast_sintatica(const ResultadoSintatico *resultado);
void imprimir_resultado_sintatico(const unsigned char *entrada,
                                 const ResultadoSintatico *resultado);

#endif
