#ifndef ARQUIVO_H
#define ARQUIVO_H

#include <stddef.h>

typedef enum {
    SUCESSO = 0,
    ARGUMENTO_INVALIDO,
    EXTENSAO_INVALIDA,
    ERRO_AO_ABRIR,
    ERRO_AO_LER,
    ERRO_DE_MEMORIA
} Status;

Status receber_arquivo(const char *caminho);
Status ler_arquivo(const char *caminho, unsigned char **conteudo, size_t *tamanho);
const char *mensagem_status(Status status);

#endif
