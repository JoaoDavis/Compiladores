#include "arquivo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int possui_extensao_dart(const char *caminho) {
    const char *extensao = strrchr(caminho, '.');

    if (extensao == NULL) {
        return 0;
    }

    if (strlen(extensao) != 5) {
        return 0;
    }

    return (extensao[1] == 'd' || extensao[1] == 'D') &&
           (extensao[2] == 'a' || extensao[2] == 'A') &&
           (extensao[3] == 'r' || extensao[3] == 'R') &&
           (extensao[4] == 't' || extensao[4] == 'T') &&
           extensao[5] == '\0';
}

const char *mensagem_status(Status status) {
    switch (status) {
        case SUCESSO:
            return "operacao concluida";
        case ARGUMENTO_INVALIDO:
            return "quantidade de argumentos invalida";
        case EXTENSAO_INVALIDA:
            return "o arquivo deve ter extensao .dart";
        case ERRO_AO_ABRIR:
            return "nao foi possivel abrir o arquivo";
        case ERRO_AO_LER:
            return "nao foi possivel ler o arquivo";
        case ERRO_DE_MEMORIA:
            return "memoria insuficiente";
        default:
            return "erro desconhecido";
    }
}

Status receber_arquivo(const char *caminho) {
    if (caminho == NULL) {
        return ARGUMENTO_INVALIDO;
    }

    if (!possui_extensao_dart(caminho)) {
        return EXTENSAO_INVALIDA;
    }

    return SUCESSO;
}

Status ler_arquivo(const char *caminho, unsigned char **conteudo, size_t *tamanho) {
    FILE *arquivo;
    unsigned char *dados = NULL;
    size_t usados = 0, capacidade = 0;

    *conteudo = NULL;
    *tamanho = 0;
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return ERRO_AO_ABRIR;
    }

    for (;;) {
        size_t lidos;
        unsigned char *novo;
        if (usados == capacidade) {
            size_t proxima = capacidade ? capacidade * 2 : 4096;
            if (proxima <= capacidade) { free(dados); fclose(arquivo); return ERRO_DE_MEMORIA; }
            novo = realloc(dados, proxima);
            if (!novo) { free(dados); fclose(arquivo); return ERRO_DE_MEMORIA; }
            dados = novo;
            capacidade = proxima;
        }
        lidos = fread(dados + usados, 1, capacidade - usados, arquivo);
        usados += lidos;
        if (lidos == 0) break;
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        free(dados);
        return ERRO_AO_LER;
    }

    fclose(arquivo);
    *conteudo = dados;
    *tamanho = usados;
    return SUCESSO;
}
