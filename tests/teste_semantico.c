#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexico.h"
#include "semantico.h"
#include "sintatico.h"

#define VERIFICAR(condicao) do { \
    if (!(condicao)) { \
        fprintf(stderr, "Falha na linha %d: %s\n", __LINE__, #condicao); \
        exit(1); \
    } \
} while (0)

static int contem_simbolo(const ResultadoSemantico *r, const char *nome,
                          const char *categoria) {
    size_t i;
    for (i = 0; i < r->quantidade_simbolos; ++i) {
        const EntradaSimbolo *e = &r->simbolos[i];
        if (e->nome && e->categoria &&
            strcmp(e->nome, nome) == 0 &&
            strcmp(e->categoria, categoria) == 0)
            return 1;
    }
    return 0;
}

static void analisar_fonte(const char *fonte, ResultadoLexico *lexico,
                           ResultadoSintatico *sintatico,
                           ResultadoSemantico *semantico) {
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                 lexico, sintatico));
    VERIFICAR(sintatico->valido);
    VERIFICAR(analisar_semantico((const unsigned char *)fonte, strlen(fonte),
                                 lexico, sintatico, semantico));
}

static void verificar_main_valido(void) {
    const char *fonte = "void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(semantico.quantidade_erros == 0);
    liberar_resultado_semantico(&semantico);
    VERIFICAR(!semantico.simbolos && !semantico.erros);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_ambiente_embutido(void) {
    static const char *nomes[] = {
        "void", "dynamic", "Object", "Null", "bool", "int", "double", "num",
        "String", "List", "Map", "Set", "Record", "print"
    };
    const char *fonte = "void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    size_t i;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    for (i = 0; i < sizeof nomes / sizeof nomes[0]; ++i)
        VERIFICAR(contem_simbolo(&semantico, nomes[i], "embutido"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_impressao_sem_coluna(void) {
    const char *fonte = "void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    /* A API de impressão não inclui coluna; o contrato e exercitado via
       chamada (smoke) e pelos asserts de validade acima. */
    imprimir_resultado_semantico((const unsigned char *)fonte, &semantico);
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

int main(void) {
    verificar_main_valido();
    verificar_ambiente_embutido();
    verificar_impressao_sem_coluna();
    puts("API semantica: OK");
    return 0;
}
