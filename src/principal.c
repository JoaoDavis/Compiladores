#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "lexico.h"
#include "semantico.h"
#include "sintatico.h"

int main(int quantidade_argumentos, char *argumentos[]) {
    Status status;
    unsigned char *conteudo;
    size_t tamanho;
    ResultadoLexico resultado;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    int mostrar_ast = quantidade_argumentos == 3 && strcmp(argumentos[1], "--ast") == 0;

    if (quantidade_argumentos != 2 && !mostrar_ast) {
        fprintf(stderr, "Uso: %s [--ast] <arquivo.dart>\n", argumentos[0]);
        return ARGUMENTO_INVALIDO;
    }

    const char *caminho = argumentos[1 + mostrar_ast];
    status = receber_arquivo(caminho);
    if (status != SUCESSO) {
        fprintf(stderr, "Erro: %s.\n", mensagem_status(status));
        return status;
    }

    status = ler_arquivo(caminho, &conteudo, &tamanho);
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
    if (mostrar_ast) imprimir_ast_sintatica(&sintatico);
    imprimir_resultado_sintatico(conteudo, &sintatico);
    if (!resultado.quantidade_erros && sintatico.valido) {
        if (!analisar_semantico(conteudo, tamanho, &resultado, &sintatico,
                                &semantico)) {
            liberar_resultado_sintatico(&sintatico);
            liberar_resultado_lexico(&resultado);
            free(conteudo);
            fprintf(stderr, "Erro: %s.\n", mensagem_status(ERRO_DE_MEMORIA));
            return ERRO_DE_MEMORIA;
        }
        imprimir_resultado_semantico(conteudo, &semantico);
        liberar_resultado_semantico(&semantico);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&resultado);
    free(conteudo);

    return SUCESSO;
}
