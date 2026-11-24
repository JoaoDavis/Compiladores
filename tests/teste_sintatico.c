#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexico.h"
#include "sintatico.h"

#define VERIFICAR(condicao) do { \
    if (!(condicao)) { \
        fprintf(stderr, "Falha na linha %d: %s\n", __LINE__, #condicao); \
        exit(1); \
    } \
} while (0)

static void verificar(const char *fonte, int valido, size_t erros_sintaticos,
                     size_t funcoes, int recuperado) {
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i, encontradas = 0;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.raiz);
    VERIFICAR(sintatico.raiz->tipo == NO_UNIDADE);
    VERIFICAR(sintatico.raiz->inicio == 0);
    VERIFICAR(sintatico.raiz->fim == strlen(fonte));
    VERIFICAR(sintatico.raiz->linha == 1);
    VERIFICAR(sintatico.valido == valido);
    VERIFICAR(sintatico.quantidade_erros == erros_sintaticos);
    VERIFICAR(sintatico.raiz->recuperado == recuperado);
    for (i = 0; i < sintatico.raiz->quantidade_filhos; ++i) {
        const NoSintatico *no = sintatico.raiz->filhos[i];
        if (no->tipo == NO_FUNCAO) {
            ++encontradas;
            VERIFICAR(no->inicio < no->fim);
            VERIFICAR(no->fim <= strlen(fonte));
            VERIFICAR(no->linha >= 1);
            VERIFICAR(no->quantidade_filhos >= 2);
            VERIFICAR(no->filhos[no->quantidade_filhos - 1]->tipo == NO_BLOCO);
        }
    }
    VERIFICAR(encontradas == funcoes);
    liberar_resultado_sintatico(&sintatico);
    VERIFICAR(!sintatico.raiz && !sintatico.erros);
    liberar_resultado_lexico(&lexico);
}

int main(void) {
    verificar("", 1, 0, 0, 0);
    verificar("void main() {}", 1, 0, 1, 0);
    verificar("main() { return; }", 1, 0, 1, 0);
    verificar("void a() {} void b() {}", 1, 0, 2, 0);
    verificar("void main( {}", 0, 1, 1, 1);
    verificar("void main( {} void ok() {}", 0, 1, 2, 1);
    verificar("void main() {", 0, 1, 1, 1);
    verificar("void main() { var x = ; }", 0, 1, 1, 1);
    verificar("\xc2\xa7 void main() {}", 0, 0, 1, 1);
    puts("API sintatica: OK");
    return 0;
}
