#include "arquivo.h"

#include <stdio.h>
#include <string.h>

static int possui_extensao_txt(const char *caminho) {
    const char *extensao = strrchr(caminho, '.');

    if (extensao == NULL) {
        return 0;
    }

    return (extensao[1] == 't' || extensao[1] == 'T') &&
           (extensao[2] == 'x' || extensao[2] == 'X') &&
           (extensao[3] == 't' || extensao[3] == 'T') &&
           extensao[4] == '\0';
}

const char *mensagem_status(Status status) {
    switch (status) {
        case SUCESSO:
            return "operacao concluida";
        case ARGUMENTO_INVALIDO:
            return "quantidade de argumentos invalida";
        case EXTENSAO_INVALIDA:
            return "o arquivo deve ter extensao .txt";
        case ERRO_AO_ABRIR:
            return "nao foi possivel abrir o arquivo";
        case ERRO_AO_LER:
            return "nao foi possivel ler o arquivo";
        default:
            return "erro desconhecido";
    }
}

Status receber_arquivo(const char *caminho) {
    if (caminho == NULL) {
        return ARGUMENTO_INVALIDO;
    }

    if (!possui_extensao_txt(caminho)) {
        return EXTENSAO_INVALIDA;
    }

    return SUCESSO;
}

Status exibir_conteudo(const char *caminho) {
    FILE *arquivo;
    int caractere;

    arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        return ERRO_AO_ABRIR;
    }

    while ((caractere = fgetc(arquivo)) != EOF) {
        putchar(caractere);
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        return ERRO_AO_LER;
    }

    fclose(arquivo);
    return SUCESSO;
}
