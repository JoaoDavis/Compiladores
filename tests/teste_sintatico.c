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

static int contem_tipo(const NoSintatico *no, TipoNoSintatico tipo) {
    size_t i;
    if (!no) return 0;
    if (no->tipo == tipo) return 1;
    for (i = 0; i < no->quantidade_filhos; ++i)
        if (contem_tipo(no->filhos[i], tipo)) return 1;
    return 0;
}

static void verificar_familia(const char *fonte, int valido,
                             TipoNoSintatico categoria) {
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.raiz && sintatico.raiz->fim == strlen(fonte));
    if (sintatico.valido != valido)
        fprintf(stderr, "Caso: %s (obtido %d, esperado %d)\n",
                fonte, sintatico.valido, valido);
    VERIFICAR(sintatico.valido == valido);
    VERIFICAR(contem_tipo(sintatico.raiz, categoria));
    if (!valido) {
        VERIFICAR(sintatico.quantidade_erros > 0);
        VERIFICAR(sintatico.raiz->recuperado);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_diretiva_estruturada(void) {
    const char *fonte = "@deprecated\nimport 'a.dart' if (dart.library.io) 'b.dart' show C;\nvoid ok() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *diretiva;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 2);
    diretiva = sintatico.raiz->filhos[0];
    VERIFICAR(diretiva->tipo == NO_DIRETIVA && !diretiva->recuperado);
    VERIFICAR(diretiva->inicio == 0 && diretiva->linha == 1);
    VERIFICAR(diretiva->fim == (size_t)(strstr(fonte, ";\n") - fonte + 1));
    VERIFICAR(diretiva->quantidade_filhos >= 5);
    VERIFICAR(diretiva->filhos[0]->tipo == NO_ANOTACAO);
    VERIFICAR(diretiva->filhos[0]->inicio == 0);
    VERIFICAR(sintatico.raiz->filhos[1]->tipo == NO_FUNCAO);
    VERIFICAR(sintatico.raiz->filhos[1]->linha == 3);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

int main(void) {
    verificar_diretiva_estruturada();
    verificar("", 1, 0, 0, 0);
    verificar("void main() {}", 1, 0, 1, 0);
    verificar("main() { return; }", 1, 0, 1, 0);
    verificar("void a() {} void b() {}", 1, 0, 2, 0);
    verificar("void main( {}", 0, 1, 1, 1);
    verificar("void main( {} void ok() {}", 0, 1, 2, 1);
    verificar("void main() {", 0, 1, 1, 1);
    verificar("void main() { var x = ; }", 0, 1, 1, 1);
    verificar("\xc2\xa7 void main() {}", 0, 0, 1, 1);
    verificar_familia("import 'a.dart' as a show Item;", 1, NO_DIRETIVA);
    verificar_familia("library a; import 'b.dart'; part 'c.dart'; class C {}",
                     1, NO_DIRETIVA);
    verificar_familia("part of 'pacote.dart';", 1, NO_DIRETIVA);
    verificar_familia("part of pacote.nome;", 0, NO_DIRETIVA);
    verificar_familia("part of ; void ok() {}", 0, NO_DIRETIVA);
    verificar_familia("part 'a.dart' if (dart.library.io) 'b.dart';",
                     1, NO_DIRETIVA);
    verificar_familia("augment library 'a.dart'; import augment 'b.dart';",
                     1, NO_DIRETIVA);
    verificar_familia("import augment 'b.dart' show C;", 0, NO_DIRETIVA);
    verificar_familia("@A<int>.named() class C {}", 1, NO_ANOTACAO);
    verificar_familia("@A<int> class C {}", 0, NO_ANOTACAO);
    verificar_familia("import 'a.dart' if (dart.library.io) 'b.dart' deferred as p show C;",
                     1, NO_DIRETIVA);
    verificar_familia("export 'a.dart' if (dart.library.io == 'true') 'b.dart' hide X;",
                     1, NO_DIRETIVA);
    verificar_familia("import 'a.dart' if (dart..io) 'b.dart'; void ok() {}",
                     0, NO_DIRETIVA);
    verificar_familia("import 'a.dart' if (dart.library.io 'true') 'b.dart';",
                     0, NO_DIRETIVA);
    verificar_familia("class C { final int x; C(this.x); int f(int a) => a + x; }",
                     1, NO_CLASSE);
    verificar_familia("enum E { a, b; String get name => 'x'; }", 1, NO_ENUM);
    verificar_familia("enum E { a, b.named() }", 1, NO_ENUM);
    verificar_familia("class C { final int x; const C(this.x); }", 1, NO_MEMBRO);
    verificar_familia("class C = B with M implements I;", 1, NO_CLASSE);
    verificar_familia("class C<T>=B with M;", 1, NO_CLASSE);
    verificar_familia("extension type Id(int value) {}", 1, NO_EXTENSAO);
    verificar_familia("extension type const Id(int value) {}", 1, NO_EXTENSAO);
    verificar_familia("extension type Id.named(int value) {}", 1, NO_EXTENSAO);
    verificar_familia("typedef F = int Function(String x);", 1, NO_TYPEDEF);
    verificar_familia("void f(@deprecated final int x, {required void callback(int y)}) {}",
                     1, NO_PARAMETRO);
    verificar_familia("void f(void callback<T>(T value)) {}", 1, NO_PARAMETRO);
    verificar_familia("void main() { var get = 1; var set = get; }",
                     1, NO_VARIAVEL);
    verificar_familia("int get() => 1; int set() => 2;",
                     1, NO_FUNCAO);
    verificar_familia("int get; int set;", 1, NO_VARIAVEL);
    verificar_familia("int late;", 1, NO_VARIAVEL);
    verificar_familia("void main() { Map<String, List<int>> x = {}; var y = a >> b; }",
                     1, NO_OPERACAO);
    verificar_familia("void main() { a >>= b; }", 1, NO_ATRIBUICAO);
    verificar_familia("void main() { final s = 'a ${f({'x': 1})} b'; }",
                     1, NO_INTERPOLACAO);
    verificar_familia("void main() { if (obj case [int x, ...]) print(x); }",
                     1, NO_PADRAO);
    verificar_familia("void main() { for (int i = 0; i < 3; i++) print(i); }",
                     1, NO_FOR);
    verificar_familia("void main() { for (var [a, b] in pairs) print(a); }",
                     1, NO_PADRAO);
    verificar_familia("void main() { if (x case Foo(a: var a)) print(a); }",
                     1, NO_PADRAO);
    verificar_familia("void main() { if (x case <int>[var a]) print(a); }",
                     1, NO_PADRAO);
    verificar_familia("void main() { (int, String) r = (1, 'a'); }",
                     1, NO_REGISTRO);
    verificar_familia("void main() { var x = switch (v) { 1 => 'one', _ => 'other' }; }",
                     1, NO_SWITCH);
    verificar_familia("void main() { var m = {if (ok) 'a': 1 else 'b': 2}; }",
                     1, NO_IF);
    verificar_familia("void main() { var xs = [for (int i = 0; i < 3; i++) i]; }",
                     1, NO_FOR);
    verificar_familia("void main() { var f = (int x) => x + 1; }", 1, NO_FUNCAO);
    verificar_familia("void main() { var f = <T>(T x) => x; }", 1, NO_FUNCAO);
    verificar_familia("void main() { var s = #name; }", 1, NO_LITERAL);
    verificar_familia("void main() { loop: while (ok) break loop; }",
                     1, NO_WHILE);
    verificar_familia("void main() { [a, b] = pair; }", 1, NO_PADRAO);
    verificar_familia("void main() { var x = f<Map<String, int>>(1); }",
                     1, NO_CHAMADA);
    verificar_familia("void main() { var f = identity<int>; var c = C.new; }",
                     1, NO_ACESSO);
    verificar_familia("void main() { var x = obj?..items[0]..save(); }",
                     1, NO_ACESSO);
    verificar_familia("void main() { final s = 'ola $nome'; }",
                     1, NO_INTERPOLACAO);
    verificar_familia("void main() { final s = 'a' '${x}' 'b'; }",
                     1, NO_INTERPOLACAO);
    verificar_familia("void main() { var x = ; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void main() { 1 = 2; }", 0, NO_ATRIBUICAO);
    verificar_familia("import ;", 0, NO_DIRETIVA);
    verificar_familia("import foo;", 0, NO_DIRETIVA);
    verificar_familia("part 'a.dart' show C;", 0, NO_DIRETIVA);
    verificar_familia("class C {} import 'a.dart';", 0, NO_DIRETIVA);
    verificar_familia("enum E {}", 0, NO_ENUM);
    verificar_familia("class C;", 0, NO_CLASSE);
    verificar_familia("sealed base class C {}", 0, NO_CLASSE);
    verificar_familia("interface final class C {}", 0, NO_CLASSE);
    verificar_familia("extension E {}", 0, NO_EXTENSAO);
    verificar_familia("if (true) {}", 0, NO_RECUPERADO);
    puts("API sintatica: OK");
    return 0;
}
