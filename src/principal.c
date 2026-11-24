#include <stdio.h>
#include <stdlib.h>

#include "arquivo.h"
#include "lexico.h"
#include "sintatico.h"

int main(int quantidade_argumentos, char *argumentos[]) {
    Status status;
    unsigned char *conteudo;
    size_t tamanho;
    ResultadoLexico resultado;
    ResultadoSintatico sintatico;

    if (quantidade_argumentos != 2) {
        fprintf(stderr, "Uso: %s <arquivo.dart>\n", argumentos[0]);
        return ARGUMENTO_INVALIDO;
    }

    status = receber_arquivo(argumentos[1]);
    if (status != SUCESSO) {
        fprintf(stderr, "Erro: %s.\n", mensagem_status(status));
        return status;
    }

    status = ler_arquivo(argumentos[1], &conteudo, &tamanho);
    if (status != SUCESSO) {
        fprintf(stderr, "Erro: %s.\n", mensagem_status(status));
        return status;
    }

    if (!analisar_lexico(conteudo, tamanho, &resultado)) {
        free(conteudo);
        fprintf(stderr, "Erro: %s.\n", mensagem_status(ERRO_DE_MEMORIA));
        return ERRO_DE_MEMORIA;
    }
    imprimir_resultado_lexico(conteudo, &resultado);
    if (!analisar_sintatico(conteudo, tamanho, &resultado, &sintatico)) {
        liberar_resultado_lexico(&resultado);
        free(conteudo);
        fprintf(stderr, "Erro: %s.\n", mensagem_status(ERRO_DE_MEMORIA));
        return ERRO_DE_MEMORIA;
    }
    imprimir_resultado_sintatico(conteudo, &sintatico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&resultado);
    free(conteudo);

    return SUCESSO;
}
