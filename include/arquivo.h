#ifndef ARQUIVO_H
#define ARQUIVO_H

typedef enum {
    SUCESSO = 0,
    ARGUMENTO_INVALIDO,
    EXTENSAO_INVALIDA,
    ERRO_AO_ABRIR,
    ERRO_AO_LER
} Status;

Status receber_arquivo(const char *caminho);
Status exibir_conteudo(const char *caminho);
const char *mensagem_status(Status status);

#endif
