#include <stdio.h>

#include "arquivo.h"

int main(int quantidade_argumentos, char *argumentos[]) {
    Status status;

    if (quantidade_argumentos != 2) {
        fprintf(stderr, "Uso: %s <arquivo.txt>\n", argumentos[0]);
        return ARGUMENTO_INVALIDO;
    }

    status = receber_arquivo(argumentos[1]);
    if (status != SUCESSO) {
        fprintf(stderr, "Erro: %s.\n", mensagem_status(status));
        return status;
    }

    printf("Arquivo recebido: %s\n", argumentos[1]);
    printf("\nConteudo do arquivo:\n\n");

    status = exibir_conteudo(argumentos[1]);
    if (status != SUCESSO) {
        fprintf(stderr, "\nErro: %s.\n", mensagem_status(status));
        return status;
    }

    return SUCESSO;
}
