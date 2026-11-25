#include <stdio.h>
#include <string.h>
#include "lexico.h"
#include "sintatico.h"
int main(void) {
    char linha[4096], fonte[4200];
    while (fgets(linha, sizeof(linha), stdin)) {
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        size_t fim = strcspn(linha, "\r\n");
        if (!linha[fim] && !feof(stdin)) {
            fputs("Expressao excede o limite do comparador\n", stderr);
            return 1;
        }
        linha[fim] = 0;
        snprintf(fonte, sizeof(fonte), "void f() { var result = %s; }", linha);
        if (!analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico)) return 1;
        if (!analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico)) {
            liberar_resultado_lexico(&lexico);
            return 1;
        }
        puts(sintatico.valido ? "1" : "0");
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
    return 0;
}
