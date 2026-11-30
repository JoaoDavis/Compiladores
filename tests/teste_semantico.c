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

static int contem_erro(const ResultadoSemantico *r, const char *codigo) {
    size_t i;
    for (i = 0; i < r->quantidade_erros; ++i) {
        if (r->erros[i].codigo && strcmp(r->erros[i].codigo, codigo) == 0)
            return 1;
    }
    return 0;
}

static size_t contar_erros(const ResultadoSemantico *r, const char *codigo) {
    size_t i, n = 0;
    for (i = 0; i < r->quantidade_erros; ++i) {
        if (r->erros[i].codigo && strcmp(r->erros[i].codigo, codigo) == 0)
            ++n;
    }
    return n;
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

static void verificar_declaracoes_na_tabela(void) {
    const char *fonte =
        "typedef T = int;\n"
        "enum E { a }\n"
        "mixin M {}\n"
        "extension Ext on int {}\n"
        "class C {}\n"
        "int get g => 1;\n"
        "void set s(int v) {}\n"
        "void f(int p) { var x = 1; }\n"
        "void main() {}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "T", "typedef"));
    VERIFICAR(contem_simbolo(&semantico, "E", "enum"));
    VERIFICAR(contem_simbolo(&semantico, "M", "mixin"));
    VERIFICAR(contem_simbolo(&semantico, "Ext", "extensao"));
    VERIFICAR(contem_simbolo(&semantico, "C", "classe"));
    VERIFICAR(contem_simbolo(&semantico, "g", "getter"));
    VERIFICAR(contem_simbolo(&semantico, "s", "setter"));
    VERIFICAR(contem_simbolo(&semantico, "f", "funcao"));
    VERIFICAR(contem_simbolo(&semantico, "p", "parametro"));
    VERIFICAR(contem_simbolo(&semantico, "x", "variavel"));
    VERIFICAR(contem_simbolo(&semantico, "main", "funcao"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_nao_declarado(void) {
    const char *fonte = "void main() { y = 1; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "nao_declarado"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_redeclaracao(void) {
    const char *fonte = "void main() { int x = 1; int x = 2; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "redeclaracao"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_multiplos_erros_de_nome(void) {
    const char *fonte = "void main() { y = 1; int x = 1; int x = 2; z = 3; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contar_erros(&semantico, "nao_declarado") >= 2);
    VERIFICAR(contem_erro(&semantico, "redeclaracao"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_sombra_em_escopos_distintos(void) {
    const char *fonte = "void main() { int x = 1; if (true) { int x = 2; } }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(semantico.quantidade_erros == 0);
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_parametro_tipo(void) {
    const char *fonte = "void f<T>(T a) { } void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "T", "parametro_tipo"));
    VERIFICAR(contem_simbolo(&semantico, "a", "parametro"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_membro_de_classe(void) {
    const char *fonte = "class C { int x; void m() {} } void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "C", "classe"));
    VERIFICAR(contem_simbolo(&semantico, "x", "membro"));
    VERIFICAR(contem_simbolo(&semantico, "m", "membro"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

int main(void) {
    verificar_main_valido();
    verificar_ambiente_embutido();
    verificar_impressao_sem_coluna();
    verificar_declaracoes_na_tabela();
    verificar_nao_declarado();
    verificar_redeclaracao();
    verificar_multiplos_erros_de_nome();
    verificar_sombra_em_escopos_distintos();
    verificar_parametro_tipo();
    verificar_membro_de_classe();
    puts("API semantica: OK");
    return 0;
}
