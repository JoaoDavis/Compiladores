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

static const EntradaSimbolo *buscar_simbolo(const ResultadoSemantico *r,
                                           const char *nome,
                                           const char *categoria) {
    size_t i;
    for (i = 0; i < r->quantidade_simbolos; ++i) {
        const EntradaSimbolo *e = &r->simbolos[i];
        if (e->nome && e->categoria &&
            strcmp(e->nome, nome) == 0 &&
            strcmp(e->categoria, categoria) == 0)
            return e;
    }
    return NULL;
}

static int simbolo_tem_tipo(const ResultadoSemantico *r, const char *nome,
                            const char *categoria, const char *tipo) {
    const EntradaSimbolo *e = buscar_simbolo(r, nome, categoria);
    if (!e || !e->tipo || !tipo) return 0;
    return strcmp(e->tipo, tipo) == 0;
}

static int simbolo_tem_dono(const ResultadoSemantico *r, const char *nome,
                            const char *categoria, const char *dono) {
    const EntradaSimbolo *e = buscar_simbolo(r, nome, categoria);
    if (!e || !e->dono || !dono) return 0;
    return strcmp(e->dono, dono) == 0;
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
    VERIFICAR(simbolo_tem_tipo(&semantico, "a", "parametro", "T"));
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
    VERIFICAR(simbolo_tem_tipo(&semantico, "x", "membro", "int"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "m", "membro", "void"));
    VERIFICAR(simbolo_tem_dono(&semantico, "x", "membro", "C"));
    VERIFICAR(simbolo_tem_dono(&semantico, "m", "membro", "C"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_membro_de_enum(void) {
    const char *fonte = "enum E { a, b } void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "E", "enum"));
    VERIFICAR(contem_simbolo(&semantico, "a", "membro"));
    VERIFICAR(contem_simbolo(&semantico, "b", "membro"));
    VERIFICAR(simbolo_tem_dono(&semantico, "a", "membro", "E"));
    VERIFICAR(simbolo_tem_dono(&semantico, "b", "membro", "E"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

/* A2 registra membros e resolve o receptor; nao emite membro_ausente nem arity. */
static void verificar_registra_membro_sem_checar_seletor(void) {
    const char *fonte =
        "class C { int x; void m() {} }\n"
        "void main() { C c; c.x; c.y; c.m(); c.m(1); }\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(semantico.quantidade_erros == 0);
    VERIFICAR(simbolo_tem_tipo(&semantico, "c", "variavel", "C"));
    VERIFICAR(simbolo_tem_dono(&semantico, "x", "membro", "C"));
    VERIFICAR(simbolo_tem_dono(&semantico, "m", "membro", "C"));
    VERIFICAR(!contem_erro(&semantico, "membro_ausente"));
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_seletor_receptor_nao_declarado(void) {
    const char *fonte = "class C { int x; } void main() { c.x; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "nao_declarado"));
    VERIFICAR(!contem_erro(&semantico, "membro_ausente"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_tipo_embutido_anotado(void) {
    const char *fonte = "void main() { int x = 1; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(simbolo_tem_tipo(&semantico, "x", "variavel", "int"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "main", "funcao", "void"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_tipo_nao_resolvido(void) {
    const char *fonte = "void main() { Foo x; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_nao_resolvido"));
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_identidade_anulavel_e_genericos(void) {
    const char *fonte =
        "void main() { int a; int? b; List<int> c; List<String> d; List e; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    const EntradaSimbolo *a, *b, *c, *d, *e;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    a = buscar_simbolo(&semantico, "a", "variavel");
    b = buscar_simbolo(&semantico, "b", "variavel");
    c = buscar_simbolo(&semantico, "c", "variavel");
    d = buscar_simbolo(&semantico, "d", "variavel");
    e = buscar_simbolo(&semantico, "e", "variavel");
    VERIFICAR(a && a->tipo && strcmp(a->tipo, "int") == 0);
    VERIFICAR(b && b->tipo && strcmp(b->tipo, "int?") == 0);
    VERIFICAR(c && c->tipo && strcmp(c->tipo, "List<int>") == 0);
    VERIFICAR(d && d->tipo && strcmp(d->tipo, "List<String>") == 0);
    VERIFICAR(e && e->tipo && strcmp(e->tipo, "List") == 0);
    VERIFICAR(strcmp(a->tipo, b->tipo) != 0);
    VERIFICAR(strcmp(c->tipo, d->tipo) != 0);
    VERIFICAR(strcmp(c->tipo, e->tipo) != 0);
    VERIFICAR(strcmp(d->tipo, e->tipo) != 0);
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_tipo_local_e_argumento_nao_resolvido(void) {
    const char *fonte =
        "class C {}\n"
        "void main() { C ok; List<Foo> bad; }\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(simbolo_tem_tipo(&semantico, "ok", "variavel", "C"));
    VERIFICAR(contem_erro(&semantico, "tipo_nao_resolvido"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_var_sem_anotacao_eh_dynamic(void) {
    const char *fonte = "void main() { var x = 1; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(simbolo_tem_tipo(&semantico, "x", "variavel", "dynamic"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_parametro_com_tipo_anotado(void) {
    const char *fonte = "void f(int p) {} void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(simbolo_tem_tipo(&semantico, "p", "parametro", "int"));
    VERIFICAR(simbolo_tem_dono(&semantico, "p", "parametro", "f"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_omite_analise_em_sintaxe_invalida(void) {
    const char *fonte = "void main( {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte),
                              &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                 &lexico, &sintatico));
    VERIFICAR(!sintatico.valido);
    VERIFICAR(analisar_semantico((const unsigned char *)fonte, strlen(fonte),
                                 &lexico, &sintatico, &semantico));
    VERIFICAR(!semantico.valido);
    VERIFICAR(semantico.quantidade_simbolos == 0);
    VERIFICAR(semantico.quantidade_erros == 0);
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_identidade_tipo_ignora_espacos(void) {
    const char *fonte =
        "void main() { List<int> a; List< int> b; a = b; }\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(!contem_erro(&semantico, "tipo_incompativel"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "a", "variavel", "List<int>"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "b", "variavel", "List<int>"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_limite_parametro_tipo_nao_resolvido(void) {
    const char *fonte = "void f<T extends Foo>() {} void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_nao_resolvido"));
    VERIFICAR(contem_simbolo(&semantico, "T", "parametro_tipo"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_atribuicao_int_vs_bool_incompativel(void) {
    const char *fonte = "void main() { int x = 1; x = true; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_incompativel"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_atribuicao_var_vs_bool_compativel(void) {
    const char *fonte = "void main() { var x = 1; x = true; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(!contem_erro(&semantico, "tipo_incompativel"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "x", "variavel", "dynamic"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_final_const_sem_anotacao_eh_dynamic(void) {
    const char *fonte = "void main() { final x = 1; const y = 2; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(simbolo_tem_tipo(&semantico, "x", "variavel", "dynamic"));
    VERIFICAR(simbolo_tem_tipo(&semantico, "y", "variavel", "dynamic"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_retorno_incompativel(void) {
    const char *fonte = "int f() { return true; } void main() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_incompativel"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_argumento_incompativel(void) {
    const char *fonte = "void g(int p) {} void main() { g(true); }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_incompativel"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_dynamic_compativel_nos_dois_sentidos(void) {
    const char *fonte =
        "void main() {\n"
        "  dynamic a = 1;\n"
        "  int b = a;\n"
        "  a = true;\n"
        "  void h(dynamic p) {}\n"
        "  h(1);\n"
        "}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(semantico.valido);
    VERIFICAR(!contem_erro(&semantico, "tipo_incompativel"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_sem_subtipagem_int_para_num(void) {
    const char *fonte = "void f(num p) {} void main() { f(1); }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_incompativel"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_as_registra_prefixo_e_nome_externo(void) {
    const char *fonte = "import 'a.dart' as a; void main() { a.foo(); }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "a", "prefixo_import"));
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "nome_externo"));
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_show_nome_externo(void) {
    const char *fonte = "import 'a.dart' show Foo; void main() { Foo x; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "Foo", "nome_importado"));
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "nome_externo"));
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
    VERIFICAR(!contem_erro(&semantico, "tipo_nao_resolvido"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_sem_as_nem_show_nao_cria_bindings(void) {
    const char *fonte = "import 'a.dart'; void main() { Foo x; y = 1; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!contem_simbolo(&semantico, "Foo", "nome_importado"));
    VERIFICAR(!contem_simbolo(&semantico, "Foo", "prefixo_import"));
    VERIFICAR(!semantico.valido);
    VERIFICAR(contem_erro(&semantico, "tipo_nao_resolvido") ||
              contem_erro(&semantico, "nao_declarado"));
    VERIFICAR(contem_erro(&semantico, "nao_declarado"));
    VERIFICAR(!contem_erro(&semantico, "nome_externo"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_as_e_show_juntos(void) {
    const char *fonte =
        "import 'a.dart' as a show Item; void main() { a.x; Item y; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "a", "prefixo_import"));
    VERIFICAR(contem_simbolo(&semantico, "Item", "nome_importado"));
    VERIFICAR(!semantico.valido);
    VERIFICAR(contar_erros(&semantico, "nome_externo") >= 2);
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_hide_nao_cria_nome_importado(void) {
    const char *fonte = "import 'a.dart' hide Foo; void main() { Foo x; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(!contem_simbolo(&semantico, "Foo", "nome_importado"));
    VERIFICAR(contem_erro(&semantico, "tipo_nao_resolvido"));
    VERIFICAR(!contem_erro(&semantico, "nome_externo"));
    liberar_resultado_semantico(&semantico);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_anotado_registra_prefixo(void) {
    const char *fonte =
        "@deprecated\nimport 'a.dart' as a; void main() { a.foo(); }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    ResultadoSemantico semantico;
    analisar_fonte(fonte, &lexico, &sintatico, &semantico);
    VERIFICAR(contem_simbolo(&semantico, "a", "prefixo_import"));
    VERIFICAR(contem_erro(&semantico, "nome_externo"));
    VERIFICAR(!contem_erro(&semantico, "nao_declarado"));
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
    verificar_membro_de_enum();
    verificar_registra_membro_sem_checar_seletor();
    verificar_seletor_receptor_nao_declarado();
    verificar_tipo_embutido_anotado();
    verificar_tipo_nao_resolvido();
    verificar_identidade_anulavel_e_genericos();
    verificar_tipo_local_e_argumento_nao_resolvido();
    verificar_var_sem_anotacao_eh_dynamic();
    verificar_parametro_com_tipo_anotado();
    verificar_omite_analise_em_sintaxe_invalida();
    verificar_identidade_tipo_ignora_espacos();
    verificar_limite_parametro_tipo_nao_resolvido();
    verificar_atribuicao_int_vs_bool_incompativel();
    verificar_atribuicao_var_vs_bool_compativel();
    verificar_final_const_sem_anotacao_eh_dynamic();
    verificar_retorno_incompativel();
    verificar_argumento_incompativel();
    verificar_dynamic_compativel_nos_dois_sentidos();
    verificar_sem_subtipagem_int_para_num();
    verificar_import_as_registra_prefixo_e_nome_externo();
    verificar_import_show_nome_externo();
    verificar_import_sem_as_nem_show_nao_cria_bindings();
    verificar_import_as_e_show_juntos();
    verificar_import_hide_nao_cria_nome_importado();
    verificar_import_anotado_registra_prefixo();
    puts("API semantica: OK");
    return 0;
}
