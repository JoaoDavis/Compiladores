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

static size_t contar_tipo(const NoSintatico *no, TipoNoSintatico tipo) {
    size_t i, total = no->tipo == tipo;
    for (i = 0; i < no->quantidade_filhos; ++i)
        total += contar_tipo(no->filhos[i], tipo);
    return total;
}

static const NoSintatico *procurar_faixa(const NoSintatico *no,
                                         TipoNoSintatico tipo,
                                         size_t inicio, size_t fim);

static void verificar_interpolacoes_mistas(void) {
    const char *fonte = "void f() { var s = 'a $x ${y} b $z'; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && contar_tipo(sintatico.raiz, NO_INTERPOLACAO) == 3);
    {
        const char *trechos[] = {"$x", "${y}", "$z"};
        size_t i;
        for (i = 0; i < sizeof(trechos) / sizeof(trechos[0]); ++i) {
            const char *inicio = strstr(fonte, trechos[i]);
            const NoSintatico *inter = procurar_faixa(sintatico.raiz, NO_INTERPOLACAO,
                (size_t)(inicio - fonte), (size_t)(inicio - fonte) + strlen(trechos[i]));
            VERIFICAR(inter && inter->quantidade_filhos == 1 && inter->filhos[0]->tipo == NO_NOME);
        }
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_texto_de_strings(void) {
    const char *fonte = "void f() { var a = 'abc'; var b = r'def'; var c = 'ghi${x}'; var d = '''jkl\nmno'''; }";
    const char *textos[] = {"abc", "def", "ghi", "jkl\nmno"};
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    for (i = 0; i < sizeof(textos) / sizeof(textos[0]); ++i) {
        const char *inicio = strstr(fonte, textos[i]);
        VERIFICAR(inicio && procurar_faixa(sintatico.raiz, NO_LITERAL, (size_t)(inicio - fonte),
                                           (size_t)(inicio - fonte) + strlen(textos[i])));
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_formas_de_interpolacao(void) {
    const char *fonte =
        "var a = '$nome';\n"
        "var b = '${nome}';\n"
        "var c = r'$nome ${nome}';\n"
        "var d = '${\n"
        "  f({'chave': \"interno ${'}'}\"}) /* } */\n"
        "}';";
    const char *trechos[] = {"'$nome'", "'${nome}'", "r'$nome ${nome}'", "'${\n"};
    const NoSintatico *strings[4];
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    for (i = 0; i < sizeof trechos / sizeof trechos[0]; ++i) {
        size_t inicio = (size_t)(strstr(fonte, trechos[i]) - fonte);
        size_t fim = i == 3 ? strlen(fonte) - 1 : inicio + strlen(trechos[i]);
        strings[i] = procurar_faixa(sintatico.raiz, NO_STRING, inicio, fim);
        VERIFICAR(strings[i] && strings[i]->linha == i + 1);
        VERIFICAR(strings[i]->quantidade_filhos == 1 && !strings[i]->recuperado);
    }
    for (i = 0; i < 2; ++i) {
        const NoSintatico *inter = strings[i]->filhos[0];
        VERIFICAR(inter->tipo == NO_INTERPOLACAO && inter->quantidade_filhos == 1);
        VERIFICAR(inter->inicio == strings[i]->inicio + 1 && inter->fim == strings[i]->fim - 1);
        VERIFICAR(inter->filhos[0]->tipo == NO_NOME);
        VERIFICAR(inter->filhos[0]->inicio == inter->inicio + i + 1);
        VERIFICAR(inter->filhos[0]->fim - inter->filhos[0]->inicio == 4);
    }
    VERIFICAR(strings[2]->filhos[0]->tipo == NO_LITERAL);
    VERIFICAR(strings[2]->filhos[0]->inicio == strings[2]->inicio + 2);
    VERIFICAR(strings[2]->filhos[0]->fim == strings[2]->fim - 1);
    VERIFICAR(strings[3]->filhos[0]->tipo == NO_INTERPOLACAO);
    VERIFICAR(strings[3]->filhos[0]->filhos[0]->tipo == NO_CHAMADA);
    VERIFICAR(strings[3]->filhos[0]->filhos[0]->linha == 5);
    VERIFICAR(contar_tipo(strings[3], NO_INTERPOLACAO) == 2);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_de_strings(void) {
    const char *fonte =
        "var a = '${1; f(\"${nome}\")}';\n"
        "var b = '${\n nome\n}${';\n"
        "var c = '$1';\n"
        "var d = r'${} $$';\n"
        "var e = continua(1);";
    const char *chamada = strstr(fonte, "continua(1)");
    const char *interpolacao = strstr(fonte, "${1;");
    const char *fechamento = strstr(interpolacao, ")}'") + 2;
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
    VERIFICAR(lexico.quantidade_erros == 2 && sintatico.quantidade_erros == 2);
    VERIFICAR(lexico.erros[0].linha == 4 && lexico.erros[1].linha == 5);
    VERIFICAR(lexico.erros[1].inicio == (size_t)(strstr(fonte, "$1") - fonte));
    VERIFICAR(lexico.erros[1].tamanho == 1);
    VERIFICAR(sintatico.erros[0].linha == 1 && sintatico.erros[1].linha == 5);
    {
        size_t inicio = (size_t)(strstr(fonte, "'$1'") - fonte);
        no = procurar_faixa(sintatico.raiz, NO_STRING, inicio, inicio + 4);
        VERIFICAR(no && no->recuperado);
    }
    no = procurar_faixa(sintatico.raiz, NO_INTERPOLACAO,
                        (size_t)(interpolacao - fonte), (size_t)(fechamento - fonte));
    VERIFICAR(no && no->recuperado && no->quantidade_filhos == 1);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(chamada - fonte),
                        (size_t)(chamada - fonte) + strlen("continua(1)"));
    VERIFICAR(no && !no->recuperado && no->linha == 7);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_strings_adjacentes_com_aspas_iguais(void) {
    const char *casos[] = {"''''", "\"\"\"\"", "r''''", "r\"\"\"\"", "'''texto'"};
    size_t i;
    for (i = 0; i < sizeof casos / sizeof casos[0]; ++i) {
        char fonte[32];
        size_t inicio = strlen("var x = ");
        const NoSintatico *no;
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        snprintf(fonte, sizeof fonte, "var x = %s;", casos[i]);
        VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
        VERIFICAR(sintatico.valido);
        no = procurar_faixa(sintatico.raiz, NO_STRING, inicio, strlen(fonte) - 1);
        VERIFICAR(no && no->quantidade_filhos == 1 && no->filhos[0]->tipo == NO_STRING);
        VERIFICAR(no->filhos[0]->inicio == inicio + (casos[i][0] == 'r' ? 3 : 2));
        VERIFICAR(no->filhos[0]->fim == no->fim);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static const NoSintatico *procurar_faixa(const NoSintatico *no,
                                         TipoNoSintatico tipo,
                                         size_t inicio, size_t fim) {
    size_t i;
    if (!no) return NULL;
    if (no->tipo == tipo && no->inicio == inicio && no->fim == fim) return no;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *achado = procurar_faixa(no->filhos[i], tipo, inicio, fim);
        if (achado) return achado;
    }
    return NULL;
}

static int texto_no(const NoSintatico *no, const char *fonte, const char *trecho) {
    size_t tamanho;
    if (!no || !trecho || no->recuperado) return 0;
    tamanho = strlen(trecho);
    return no->fim >= no->inicio && no->fim - no->inicio == tamanho &&
           memcmp(fonte + no->inicio, trecho, tamanho) == 0;
}

static void verificar_faixas_tipos_declarados(void) {
    const char *fonte =
        "typedef F = int Function(String x, {required int count});\n"
        "typedef R = (@A int x, {String name});\n"
        "Map<List<Box<T>>>? make<T>(T input, [F? callback]) { return input; }";
    const struct {
        TipoNoSintatico categoria;
        const char *trecho;
        size_t linha;
    } casos[] = {
        {NO_TIPO, "int Function(String x, {required int count})", 1},
        {NO_PARAMETRO, "(String x, {required int count})", 1},
        {NO_PARAMETRO, "required int count", 1},
        {NO_TIPO, "(@A int x, {String name})", 2},
        {NO_PARAMETRO, "@A int x", 2},
        {NO_PARAMETRO, "String name", 2},
        {NO_TIPO, "Map<List<Box<T>>>?", 3},
        {NO_TIPO, "List<Box<T>>", 3},
        {NO_TIPO, "Box<T>", 3},
        {NO_PARAMETRO, "(T input, [F? callback])", 3},
        {NO_PARAMETRO, "F? callback", 3},
        {NO_BLOCO, "{ return input; }", 3}
    };
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i;
    const NoSintatico *typedef_moderno, *funcao;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.raiz->quantidade_filhos == 3);
    for (i = 0; i < sizeof(casos) / sizeof(casos[0]); ++i) {
        size_t inicio = (size_t)(strstr(fonte, casos[i].trecho) - fonte);
        const NoSintatico *declaracao = sintatico.raiz->filhos[casos[i].linha - 1];
        const NoSintatico *no = procurar_faixa(declaracao, casos[i].categoria, inicio,
                                             inicio + strlen(casos[i].trecho));
        VERIFICAR(no && no->linha == casos[i].linha && !no->recuperado);
    }
    typedef_moderno = sintatico.raiz->filhos[0];
    VERIFICAR(typedef_moderno->tipo == NO_TYPEDEF && typedef_moderno->quantidade_filhos == 2);
    VERIFICAR(texto_no(typedef_moderno->filhos[0], fonte, "F"));
    VERIFICAR(typedef_moderno->filhos[0]->tipo == NO_NOME);
    VERIFICAR(texto_no(typedef_moderno->filhos[1], fonte,
                       "int Function(String x, {required int count})"));
    funcao = sintatico.raiz->filhos[2];
    VERIFICAR(funcao->tipo == NO_FUNCAO && funcao->quantidade_filhos == 5);
    VERIFICAR(texto_no(funcao->filhos[0], fonte, "Map<List<Box<T>>>?"));
    VERIFICAR(texto_no(funcao->filhos[1], fonte, "make"));
    VERIFICAR(texto_no(funcao->filhos[2], fonte, "<T>"));
    VERIFICAR(texto_no(funcao->filhos[3], fonte, "(T input, [F? callback])"));
    VERIFICAR(texto_no(funcao->filhos[4], fonte, "{ return input; }"));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_tipos_declarados(void) {
    const char *fonte = "typedef F = int Function({required int});\n"
                        "typedef R = ({});\n"
                        "void ok() { var x = a >>> b; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i, inicio = (size_t)(strstr(fonte, "void ok") - fonte);
    const NoSintatico *funcao, *deslocamento;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
    VERIFICAR(sintatico.quantidade_erros == 2 && sintatico.raiz->quantidade_filhos == 3);
    for (i = 0; i < 2; ++i) {
        VERIFICAR(sintatico.erros[i].linha == i + 1);
        VERIFICAR(sintatico.raiz->filhos[i]->tipo == NO_TYPEDEF);
        VERIFICAR(sintatico.raiz->filhos[i]->recuperado);
    }
    VERIFICAR(strcmp(sintatico.erros[0].esperado, "nome") == 0);
    VERIFICAR(strcmp(sintatico.erros[1].mensagem, "Grupo de tipos vazio") == 0);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, strlen(fonte));
    VERIFICAR(funcao && funcao->linha == 3 && !funcao->recuperado);
    inicio = (size_t)(strstr(fonte, "a >>> b") - fonte);
    deslocamento = procurar_faixa(funcao, NO_OPERACAO, inicio, inicio + 7);
    VERIFICAR(deslocamento && deslocamento->operador_fim - deslocamento->operador_inicio == 3);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_lacunas_matriz_tipos(void) {
    const char *fonte =
        "typedef int G(int x);\n"
        "typedef pkg.Result<List<Box<T>>>? Legacy<T>(T x);\n"
        "typedef Empty = ();\n"
        "typedef Named = ({int x, String name});\n"
        "typedef Nested = void Function({int Function() nested});\n"
        "Map<String, List<Box<int>>> cache;\n"
        "final List<T> Function()? handler = other;\n"
        "pkg.T get item => x;\n"
        "set item(T x) {}\n"
        "external void f<T extends num>(T x);\n"
        "void g() { Map<String, List<Box<int>>> local; var y = a >> b; var z = a >>> c; }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *antigo, *hibrido, *vazio, *nomeado, *aninhado;
    const NoSintatico *variavel, *handler, *getter, *setter, *externa, *corpo;
    const NoSintatico *tipo_cache, *tipo_local, *op_shift, *op_ushift;
    size_t inicio;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.raiz->quantidade_filhos == 11);

    antigo = sintatico.raiz->filhos[0];
    VERIFICAR(antigo->tipo == NO_TYPEDEF && antigo->quantidade_filhos == 3);
    VERIFICAR(texto_no(antigo->filhos[0], fonte, "int"));
    VERIFICAR(texto_no(antigo->filhos[1], fonte, "G"));
    VERIFICAR(texto_no(antigo->filhos[2], fonte, "(int x)"));

    hibrido = sintatico.raiz->filhos[1];
    VERIFICAR(hibrido->tipo == NO_TYPEDEF && hibrido->quantidade_filhos == 4);
    VERIFICAR(texto_no(hibrido->filhos[0], fonte, "pkg.Result<List<Box<T>>>?"));
    VERIFICAR(texto_no(hibrido->filhos[1], fonte, "Legacy"));
    VERIFICAR(texto_no(hibrido->filhos[2], fonte, "<T>"));
    VERIFICAR(texto_no(hibrido->filhos[3], fonte, "(T x)"));
    inicio = (size_t)(strstr(fonte, "List<Box<T>>") - fonte);
    VERIFICAR(procurar_faixa(hibrido, NO_TIPO, inicio, inicio + strlen("List<Box<T>>")));

    vazio = sintatico.raiz->filhos[2];
    VERIFICAR(vazio->tipo == NO_TYPEDEF && texto_no(vazio->filhos[1], fonte, "()"));
    VERIFICAR(vazio->filhos[1]->tipo == NO_TIPO && vazio->filhos[1]->quantidade_filhos == 0);

    nomeado = sintatico.raiz->filhos[3];
    VERIFICAR(nomeado->tipo == NO_TYPEDEF);
    VERIFICAR(texto_no(nomeado->filhos[1], fonte, "({int x, String name})"));
    VERIFICAR(nomeado->filhos[1]->quantidade_filhos == 1);
    VERIFICAR(nomeado->filhos[1]->filhos[0]->tipo == NO_PARAMETRO);

    aninhado = sintatico.raiz->filhos[4];
    VERIFICAR(aninhado->tipo == NO_TYPEDEF);
    VERIFICAR(texto_no(aninhado->filhos[1], fonte, "void Function({int Function() nested})"));
    inicio = (size_t)(strstr(fonte, "int Function()") - fonte);
    VERIFICAR(procurar_faixa(aninhado, NO_TIPO, inicio, inicio + strlen("int Function()")));

    variavel = sintatico.raiz->filhos[5];
    VERIFICAR(variavel->tipo == NO_VARIAVEL && variavel->quantidade_filhos == 2);
    tipo_cache = variavel->filhos[0];
    VERIFICAR(texto_no(tipo_cache, fonte, "Map<String, List<Box<int>>>"));
    inicio = tipo_cache->inicio + (size_t)(strstr(fonte + tipo_cache->inicio, "List<Box<int>>") -
                                          (fonte + tipo_cache->inicio));
    VERIFICAR(procurar_faixa(tipo_cache, NO_TIPO, inicio, inicio + strlen("List<Box<int>>")));
    VERIFICAR(!contem_tipo(tipo_cache, NO_OPERACAO));

    handler = sintatico.raiz->filhos[6];
    VERIFICAR(handler->tipo == NO_VARIAVEL);
    VERIFICAR(texto_no(handler->filhos[0], fonte, "List<T> Function()?"));

    getter = sintatico.raiz->filhos[7];
    VERIFICAR(getter->tipo == NO_FUNCAO && getter->quantidade_filhos == 3);
    VERIFICAR(texto_no(getter->filhos[0], fonte, "pkg.T"));
    VERIFICAR(texto_no(getter->filhos[1], fonte, "item"));
    VERIFICAR(texto_no(getter->filhos[2], fonte, "x"));
    VERIFICAR(getter->filhos[2]->tipo == NO_NOME && getter->filhos[2]->linha == 8);

    setter = sintatico.raiz->filhos[8];
    VERIFICAR(setter->tipo == NO_FUNCAO && setter->quantidade_filhos == 3);
    VERIFICAR(texto_no(setter->filhos[0], fonte, "item"));
    VERIFICAR(texto_no(setter->filhos[1], fonte, "(T x)"));
    VERIFICAR(texto_no(setter->filhos[1]->filhos[0]->filhos[0], fonte, "T"));
    VERIFICAR(texto_no(setter->filhos[2], fonte, "{}"));
    VERIFICAR(setter->filhos[2]->tipo == NO_BLOCO && setter->filhos[2]->linha == 9);

    externa = sintatico.raiz->filhos[9];
    VERIFICAR(externa->tipo == NO_FUNCAO && externa->quantidade_filhos == 4);
    VERIFICAR(texto_no(externa->filhos[0], fonte, "void"));
    VERIFICAR(texto_no(externa->filhos[1], fonte, "f"));
    VERIFICAR(texto_no(externa->filhos[2], fonte, "<T extends num>"));
    VERIFICAR(texto_no(externa->filhos[3], fonte, "(T x)"));

    corpo = sintatico.raiz->filhos[10];
    VERIFICAR(corpo->tipo == NO_FUNCAO);
    inicio = (size_t)(strstr(fonte, "Map<String, List<Box<int>>> local") - fonte);
    tipo_local = procurar_faixa(corpo, NO_TIPO, inicio, inicio + strlen("Map<String, List<Box<int>>>"));
    VERIFICAR(tipo_local && !contem_tipo(tipo_local, NO_OPERACAO));
    inicio = (size_t)(strstr(fonte, "a >> b") - fonte);
    op_shift = procurar_faixa(corpo, NO_OPERACAO, inicio, inicio + 6);
    VERIFICAR(op_shift && op_shift->operador_fim - op_shift->operador_inicio == 2);
    inicio = (size_t)(strstr(fonte, "a >>> c") - fonte);
    op_ushift = procurar_faixa(corpo, NO_OPERACAO, inicio, inicio + 7);
    VERIFICAR(op_ushift && op_ushift->operador_fim - op_ushift->operador_inicio == 3);

    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "typedef Missing;\n"
            "typedef J = void Function(int, [String], {int x});\n"
            "void ok() {}";
        size_t inicio_ok = (size_t)(strstr(malformados, "void ok") - malformados);
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
        VERIFICAR(sintatico.quantidade_erros > 0);
        VERIFICAR(sintatico.erros[0].linha == 1);
        VERIFICAR(sintatico.raiz->filhos[0]->tipo == NO_TYPEDEF);
        VERIFICAR(sintatico.raiz->filhos[0]->recuperado);
        VERIFICAR(procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio_ok, strlen(malformados)));
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }

}

static void verificar_expressao(const char *fonte, const char *trecho,
                               TipoNoSintatico raiz, TipoNoSintatico esquerda,
                               TipoNoSintatico direita, const char *operador) {
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    VERIFICAR(inicio);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    if (!sintatico.valido) fprintf(stderr, "Expressao invalida: %s\n", fonte);
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, raiz, (size_t)(inicio - fonte),
                       (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == esquerda);
    VERIFICAR(no->filhos[1]->tipo == direita);
    if (operador) {
        VERIFICAR(no->operador_fim - no->operador_inicio == strlen(operador));
        VERIFICAR(memcmp(fonte + no->operador_inicio, operador,
                        strlen(operador)) == 0);
    } else {
        VERIFICAR(no->operador_inicio == 0 && no->operador_fim == 0);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_unario(const char *fonte, const char *trecho,
                             TipoNoSintatico operando, const char *operador) {
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(inicio);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_OPERACAO, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 1 && no->filhos[0]->tipo == operando);
    VERIFICAR(no->operador_fim - no->operador_inicio == strlen(operador));
    VERIFICAR(memcmp(fonte + no->operador_inicio, operador, strlen(operador)) == 0);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_condicional_associativo(void) {
    const char *fonte = "void f() { a ? b : c ? d : e; }";
    const char *trecho = "a ? b : c ? d : e";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    size_t inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_CONDICIONAL,
                       inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME);
    VERIFICAR(no->filhos[1]->tipo == NO_NOME);
    VERIFICAR(no->filhos[2]->tipo == NO_CONDICIONAL);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_condicional_com_lista(void) {
    const char *fonte = "void f() { var x = flag ? a?[i] : b ? [c, d] : e; }";
    const char *trecho = "flag ? a?[i] : b ? [c, d] : e";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    size_t inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_CONDICIONAL, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[1]->tipo == NO_ACESSO);
    no = no->filhos[2];
    VERIFICAR(no->tipo == NO_CONDICIONAL && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[1]->tipo == NO_COLECAO);
    VERIFICAR(no->filhos[1]->fim - no->filhos[1]->inicio == strlen("[c, d]"));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_linha_interpolacao_multilinha(void) {
    const char *fonte = "void f() { var s = '''texto\n$nome'''; }";
    const char *trecho = strstr(fonte, "$nome");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_INTERPOLACAO, (size_t)(trecho - fonte),
                        (size_t)(trecho - fonte) + strlen("$nome"));
    VERIFICAR(no && no->linha == 2 && no->quantidade_filhos == 1);
    VERIFICAR(no->filhos[0]->linha == 2);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_aspas_de_string(void) {
    static const char *const delimitadores[] = {"'", "\"", "'''", "\"\"\""};
    size_t i;
    for (i = 0; i < sizeof(delimitadores) / sizeof(delimitadores[0]); ++i) {
        const char *aspas = delimitadores[i];
        char fonte[128];
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        const NoSintatico *bruta, *interpolada, *primeira, *segunda;
        size_t inicio, fim;

        snprintf(fonte, sizeof(fonte), "var x = r%s${r.}%s; var y = %sa${x}b${y}c%s;",
                 aspas, aspas, aspas, aspas);
        VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                    &lexico, &sintatico));
        VERIFICAR(sintatico.valido);
        inicio = strlen("var x = ");
        fim = (size_t)(strchr(fonte, ';') - fonte);
        bruta = procurar_faixa(sintatico.raiz, NO_STRING, inicio, fim);
        VERIFICAR(bruta && bruta->quantidade_filhos == 1);
        VERIFICAR(bruta->filhos[0]->tipo == NO_LITERAL);
        inicio = fim + strlen("; var y = ");
        fim = strlen(fonte) - 1;
        interpolada = procurar_faixa(sintatico.raiz, NO_STRING, inicio, fim);
        VERIFICAR(interpolada && interpolada->quantidade_filhos == 5);
        inicio = (size_t)(strstr(fonte, "${x}") - fonte);
        primeira = procurar_faixa(interpolada, NO_INTERPOLACAO, inicio, inicio + 4);
        inicio = (size_t)(strstr(fonte, "${y}") - fonte);
        segunda = procurar_faixa(interpolada, NO_INTERPOLACAO, inicio, inicio + 4);
        VERIFICAR(primeira && primeira->quantidade_filhos == 1);
        VERIFICAR(segunda && segunda->quantidade_filhos == 1);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_string_com_escape_invalido(void) {
    const char *fonte = "var x = '\\xQ'; void ok() {}";
    const NoSintatico *string;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(lexico.quantidade_erros == 1);
    VERIFICAR(strcmp(lexico.erros[0].codigo, "ESCAPE_INVALIDO") == 0);
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 0);
    string = procurar_faixa(sintatico.raiz, NO_STRING, 8, 13);
    VERIFICAR(string && string->recuperado);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 2);
    VERIFICAR(sintatico.raiz->filhos[1]->tipo == NO_FUNCAO);
    VERIFICAR(!sintatico.raiz->filhos[1]->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_escape_unicode(void) {
    const char *casos[] = {"var x = '\\u{0}\\u{01}\\u{012}\\u{0123}\\u{01234}\\u{FFFFFF}';",
                           "var x = '\\u{1234567}';"};
    size_t i;
    for (i = 0; i < sizeof(casos) / sizeof(casos[0]); ++i) {
        const char *fonte = casos[i];
        int invalido = i != 0;
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        const NoSintatico *string;

        VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(lexico.quantidade_erros == (size_t)invalido);
        if (invalido) VERIFICAR(strcmp(lexico.erros[0].codigo, "ESCAPE_INVALIDO") == 0);
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                    &lexico, &sintatico));
        VERIFICAR(sintatico.valido == !invalido && sintatico.quantidade_erros == 0);
        string = procurar_faixa(sintatico.raiz, NO_STRING, 8, strlen(fonte) - 1);
        VERIFICAR(string && string->recuperado == invalido);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_bom_no_cabecalho(void) {
    const char *fonte = "// cabecalho\n" "\xef\xbb\xbf" "library a;";
    const char *invalidos[] = {"\xef\xbb\xbf" "\xef\xbb\xbf" "library a;",
                               "part " "\xef\xbb\xbf" "of 'a.dart';"};
    const size_t inicios_diretiva[] = {6, 0};
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *diretiva;
    size_t i;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(lexico.quantidade_erros == 0);
    VERIFICAR(strcmp(lexico.tokens[0].tipo, "BOM") == 0);
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    diretiva = procurar_faixa(sintatico.raiz, NO_DIRETIVA, 16, strlen(fonte));
    VERIFICAR(diretiva && diretiva->linha == 2 && !diretiva->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    for (i = 0; i < sizeof(invalidos) / sizeof(invalidos[0]); ++i) {
        fonte = invalidos[i];
        VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(lexico.quantidade_erros == 1);
        VERIFICAR(strcmp(lexico.erros[0].codigo, "CARACTERE_INVALIDO") == 0);
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 0);
        VERIFICAR(sintatico.raiz->recuperado);
        diretiva = procurar_faixa(sintatico.raiz, NO_DIRETIVA, inicios_diretiva[i], strlen(fonte));
        VERIFICAR(diretiva);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_genericos_e_deslocamento(void) {
    const char *fonte = "void f() { Map<String, List<Box<int>>> x = {}; "
                        "var y = a >> b; var z = a >>> b; }";
    const char *expressoes[] = {"a >> b", "a >>> b"};
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i, inicio_tipo;
    const NoSintatico *tipo_mapa, *tipo_lista;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    inicio_tipo = (size_t)(strstr(fonte, "Map<String, List<Box<int>>>") - fonte);
    tipo_mapa = procurar_faixa(sintatico.raiz, NO_TIPO, inicio_tipo,
                               inicio_tipo + strlen("Map<String, List<Box<int>>>"));
    VERIFICAR(tipo_mapa && !contem_tipo(tipo_mapa, NO_OPERACAO));
    inicio_tipo = (size_t)(strstr(fonte, "List<Box<int>>") - fonte);
    tipo_lista = procurar_faixa(tipo_mapa, NO_TIPO, inicio_tipo,
                                inicio_tipo + strlen("List<Box<int>>"));
    VERIFICAR(tipo_lista && texto_no(tipo_lista, fonte, "List<Box<int>>"));
    for (i = 0; i < sizeof(expressoes) / sizeof(expressoes[0]); ++i) {
        size_t inicio = (size_t)(strstr(fonte, expressoes[i]) - fonte);
        const NoSintatico *operacao = procurar_faixa(sintatico.raiz, NO_OPERACAO, inicio,
                                                    inicio + strlen(expressoes[i]));
        VERIFICAR(operacao && operacao->quantidade_filhos == 2);
        VERIFICAR(operacao->operador_inicio == inicio + 2);
        VERIFICAR(operacao->operador_fim == inicio + strlen(expressoes[i]) - 2);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_guarda_em_colecao(void) {
    const char *fonte = "void f() { var xs = [if (obj case int x when x > 0) x]; }";
    const char *trecho = "if (obj case int x when x > 0) x";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_IF, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 4);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME && no->filhos[1]->tipo == NO_PADRAO);
    VERIFICAR(no->filhos[2]->tipo == NO_GUARDA && no->filhos[3]->tipo == NO_EXPRESSAO);
    VERIFICAR(no->filhos[2]->quantidade_filhos == 1);
    VERIFICAR(no->filhos[2]->filhos[0]->tipo == NO_OPERACAO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_guarda_com_funcao(void) {
    const char *fonte = "void f() { var x = switch (v) { _ when (a) => (b) => c }; }";
    const char *trecho = "_ when (a) => (b) => c";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *item;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    item = procurar_faixa(sintatico.raiz, NO_CASE, (size_t)(inicio - fonte),
                          (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(item && item->quantidade_filhos == 3);
    VERIFICAR(item->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(item->filhos[1]->tipo == NO_GUARDA);
    VERIFICAR(item->filhos[1]->inicio == (size_t)(strstr(fonte, "when") - fonte));
    VERIFICAR(item->filhos[1]->operador_inicio == item->filhos[1]->inicio);
    VERIFICAR(item->filhos[1]->operador_fim == item->filhos[1]->inicio + 4);
    VERIFICAR(item->filhos[1]->quantidade_filhos == 1);
    VERIFICAR(item->filhos[1]->filhos[0]->tipo == NO_FUNCAO);
    VERIFICAR(item->filhos[1]->fim == item->filhos[1]->filhos[0]->fim);
    VERIFICAR(item->filhos[2]->tipo == NO_NOME);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_familia(const char *fonte, int valido, TipoNoSintatico categoria);

static void verificar_guardas_aninhadas(void) {
    char atual[4096] = "true", proximo[4096], fonte[4200];
    int i;
    for (i = 0; i < 20; ++i) {
        int n = snprintf(proximo, sizeof(proximo), "switch (v) { _ when (%s) => x }", atual);
        VERIFICAR(n >= 0 && (size_t)n < sizeof(proximo));
        memcpy(atual, proximo, (size_t)n + 1);
    }
    VERIFICAR(snprintf(fonte, sizeof(fonte), "void f() { var x = %s; }", atual) > 0);
    verificar_familia(fonte, 1, NO_SWITCH);
}

static void verificar_padrao_constante_negativo(void) {
    const char *fonte = "void f() { [-1] = value; }";
    const char *trecho = strstr(fonte, "-1");
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, (size_t)(trecho - fonte),
                        (size_t)(trecho - fonte) + 2);
    VERIFICAR(no && no->quantidade_filhos == 1 && no->filhos[0]->tipo == NO_OPERACAO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_estrutura_padrao(const char *expressao, const char *subexpressao,
                                      size_t indice) {
    char fonte[128];
    const char *inicio, *subinicio;
    const NoSintatico *no, *sub;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    snprintf(fonte, sizeof(fonte), "void f() { [%s] = v; }", expressao);
    inicio = strstr(fonte, expressao);
    subinicio = strstr(inicio, subexpressao);
    VERIFICAR(subinicio);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(expressao));
    sub = procurar_faixa(sintatico.raiz, NO_PADRAO, (size_t)(subinicio - fonte),
                         (size_t)(subinicio - fonte) + strlen(subexpressao));
    VERIFICAR(no && sub && no->quantidade_filhos == 2 && no->filhos[indice] == sub);
    VERIFICAR(no->operador_fim - no->operador_inicio == 2);
    VERIFICAR(sub->operador_fim - sub->operador_inicio == 2);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_condicional_com_atribuicao(void) {
    const char *fonte = "void f() { var x = a ? b : c = d; }";
    const char *trecho = strstr(fonte, "a ? b : c = d");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_CONDICIONAL, (size_t)(trecho - fonte),
                        (size_t)(trecho - fonte) + strlen("a ? b : c = d"));
    VERIFICAR(no && no->quantidade_filhos == 3 && no->filhos[2]->tipo == NO_ATRIBUICAO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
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

static void verificar_dynamic_local(void) {
    const char *fonte = "void f() { dynamic<T>() {} dynamic(); dynamic = x; dynamic value; "
                        "for (dynamic = x;;) {} dynamic = ; return; }";
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    no = procurar_faixa(sintatico.raiz, NO_FUNCAO, 11, 26);
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 4);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME);
    VERIFICAR(no->filhos[0]->inicio == 11 && no->filhos[0]->fim == 18);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, 27, 36);
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME);
    VERIFICAR(no->filhos[0]->inicio == 27 && no->filhos[0]->fim == 34);
    no = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, 38, 49);
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME);
    VERIFICAR(no->filhos[0]->inicio == 38 && no->filhos[0]->fim == 45);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, 51, 65);
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO);
    VERIFICAR(no->filhos[0]->inicio == 51 && no->filhos[0]->fim == 58);
    no = procurar_faixa(sintatico.raiz, NO_FOR, 66, 88);
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_ATRIBUICAO);
    VERIFICAR(no->filhos[0]->inicio == 71 && no->filhos[0]->fim == 82);
    no = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, 89, 99);
    VERIFICAR(no && no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[1]->tipo == NO_RECUPERADO);
    no = procurar_faixa(sintatico.raiz, NO_RETORNO, 101, 108);
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_atribuicao_padrao_mapa(void) {
    const char *fonte = "void f() { {1: x, ...} = dados; {} = ; { x(); } return; }";
    const char *padrao = "{1: x, ...}";
    const char *atribuicao = "{1: x, ...} = dados";
    const char *erro = strstr(fonte, "{} = ;");
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t inicio = (size_t)(strstr(fonte, padrao) - fonte);

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    no = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, inicio,
                        inicio + strlen(atribuicao));
    VERIFICAR(no && !no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_PADRAO && no->filhos[0]->inicio == inicio);
    VERIFICAR(no->filhos[0]->fim == inicio + strlen(padrao));
    VERIFICAR(no->operador_inicio == inicio + strlen(padrao) + 1);
    no = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, (size_t)(erro - fonte),
                        (size_t)(erro - fonte) + strlen("{} = "));
    VERIFICAR(no && no->recuperado && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[1]->tipo == NO_RECUPERADO);
    inicio = (size_t)(strstr(fonte, "{ x(); }") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_BLOCO, inicio, inicio + strlen("{ x(); }"));
    VERIFICAR(no && !no->recuperado && contem_tipo(no, NO_CHAMADA));
    inicio = (size_t)(strstr(fonte, "return;") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_RETORNO, inicio, inicio + strlen("return;"));
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_colecao_como_comando(void) {
    const char *fonte =
        "void f() { {1: 2}.; {if (x) {}}; {'${x}{': y}.f(); return; }";
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t inicio;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    inicio = (size_t)(strstr(fonte, "{1: 2}.") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_ACESSO, inicio, inicio + strlen("{1: 2}."));
    VERIFICAR(no && no->recuperado && contem_tipo(no, NO_COLECAO));
    inicio = (size_t)(strstr(fonte, "{if (x) {}}") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_BLOCO, inicio, inicio + strlen("{if (x) {}}"));
    VERIFICAR(no && !no->recuperado && contem_tipo(no, NO_IF));
    inicio = (size_t)(strstr(fonte, "{'${x}{': y}.f()") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, inicio,
                        inicio + strlen("{'${x}{': y}.f()"));
    VERIFICAR(no && !no->recuperado && contem_tipo(no, NO_INTERPOLACAO));
    VERIFICAR(contem_tipo(sintatico.raiz, NO_RETORNO));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_membros_estruturados(void) {
    const char *fonte =
        "extension type Id.new(@A int value) {"
        " Id.named(int v) : this.new(v);"
        " bool operator <(Id other) => true;"
        " Id.bad() : value = ;"
        " int get ok => value;"
        "} enum E { a, b<int>.new(1) }";
    const char *trecho = ".new(@A int value)";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 2);
    no = sintatico.raiz->filhos[0];
    VERIFICAR(no->tipo == NO_EXTENSAO_TIPO && no->recuperado);
    VERIFICAR(no->quantidade_filhos == 6);
    VERIFICAR(no->filhos[1]->tipo == NO_REPRESENTACAO);
    VERIFICAR(no->filhos[1]->inicio == (size_t)(inicio - fonte));
    VERIFICAR(no->filhos[1]->fim == (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no->filhos[1]->quantidade_filhos == 4);
    VERIFICAR(no->filhos[1]->filhos[1]->tipo == NO_ANOTACAO);
    VERIFICAR(no->filhos[2]->tipo == NO_CONSTRUTOR && !no->filhos[2]->recuperado);
    VERIFICAR(no->filhos[2]->filhos[3]->tipo == NO_REDIRECIONAMENTO);
    VERIFICAR(no->filhos[3]->tipo == NO_OPERADOR && !no->filhos[3]->recuperado);
    VERIFICAR(fonte[no->filhos[3]->operador_inicio] == '<');
    VERIFICAR(no->filhos[3]->operador_fim == no->filhos[3]->operador_inicio + 1);
    VERIFICAR(no->filhos[4]->tipo == NO_CONSTRUTOR && no->filhos[4]->recuperado);
    VERIFICAR(no->filhos[4]->filhos[3]->tipo == NO_INICIALIZADOR);
    VERIFICAR(no->filhos[4]->filhos[3]->recuperado);
    VERIFICAR(no->filhos[5]->tipo == NO_MEMBRO && !no->filhos[5]->recuperado);
    VERIFICAR(no->filhos[4]->fim <= no->filhos[5]->inicio);
    no = sintatico.raiz->filhos[1];
    VERIFICAR(no->tipo == NO_ENUM && !no->recuperado);
    VERIFICAR(no->quantidade_filhos == 3 && no->filhos[2]->tipo == NO_ENTRADA_ENUM);
    VERIFICAR(no->fim == strlen(fonte));
    liberar_resultado_sintatico(&sintatico);
    VERIFICAR(!sintatico.raiz && !sintatico.erros && sintatico.quantidade_erros == 0);
    liberar_resultado_lexico(&lexico);
}

static void verificar_lacunas_matriz_membros(void) {
    const char *fonte =
        "base mixin M<T> on B<T> implements I {}\n"
        "abstract base mixin class MC {}\n"
        "class C<T> = B<T> with M<T>;\n"
        "enum E<T> { a, b<int>.new(1); const E.new(int v); }\n"
        "extension <T> on List<T> { T get first => this[0]; }\n"
        "extension Named on num { set scale(int v) {} int operator ~() => 0; }\n"
        "extension type const Id.new(@A int value) implements I {\n"
        "  Id.zero() : this.new(0);\n"
        "  factory Id.copy(int v) = Other<int>.new;\n"
        "  bool operator <(Id other) => value < other.value;\n"
        "  int get ok => value;\n"
        "}\n"
        "class D extends B with M implements I {\n"
        "  D(this.x, {required this.y}) : this.x = x, assert(x > 0), super.new();\n"
        "  final int x;\n"
        "  late final int y;\n"
        "  void f(int a, [int b = 1]) {}\n"
        "  int operator [](int i) => i;\n"
        "  void operator []=(int i, int v) {}\n"
        "}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *mixin, *classe_mixin, *aplicacao, *enumeracao;
    const NoSintatico *extensao, *extensao_nomeada, *extensao_tipo, *classe;
    const NoSintatico *construtor, *factory, *operador, *membro, *campo;
    const NoSintatico *inicializador, *parametros, *entrada, *representacao;
    size_t inicio;
    const char *trecho_mixin = "base mixin M<T> on B<T> implements I {}";
    const char *trecho_aplicacao = "class C<T> = B<T> with M<T>;";
    const char *trecho_enum = "enum E<T> { a, b<int>.new(1); const E.new(int v); }";
    const char *trecho_ext = "extension <T> on List<T> { T get first => this[0]; }";
    const char *trecho_named = "extension Named on num { set scale(int v) {} int operator ~() => 0; }";
    const char *trecho_id =
        "extension type const Id.new(@A int value) implements I {\n"
        "  Id.zero() : this.new(0);\n"
        "  factory Id.copy(int v) = Other<int>.new;\n"
        "  bool operator <(Id other) => value < other.value;\n"
        "  int get ok => value;\n"
        "}";
    const char *trecho_d =
        "class D extends B with M implements I {\n"
        "  D(this.x, {required this.y}) : this.x = x, assert(x > 0), super.new();\n"
        "  final int x;\n"
        "  late final int y;\n"
        "  void f(int a, [int b = 1]) {}\n"
        "  int operator [](int i) => i;\n"
        "  void operator []=(int i, int v) {}\n"
        "}";

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 8);

    inicio = (size_t)(strstr(fonte, trecho_mixin) - fonte);
    mixin = procurar_faixa(sintatico.raiz, NO_MIXIN, inicio, inicio + strlen(trecho_mixin));
    VERIFICAR(mixin && mixin->quantidade_filhos == 4);
    VERIFICAR(texto_no(mixin->filhos[0], fonte, "M"));
    VERIFICAR(texto_no(mixin->filhos[1], fonte, "<T>"));
    VERIFICAR(texto_no(mixin->filhos[2], fonte, "B<T>"));
    VERIFICAR(texto_no(mixin->filhos[3], fonte, "I"));

    classe_mixin = sintatico.raiz->filhos[1];
    VERIFICAR(classe_mixin->tipo == NO_CLASSE && classe_mixin->quantidade_filhos == 1);
    VERIFICAR(texto_no(classe_mixin->filhos[0], fonte, "MC"));

    inicio = (size_t)(strstr(fonte, trecho_aplicacao) - fonte);
    aplicacao = procurar_faixa(sintatico.raiz, NO_APLICACAO_MIXIN, inicio,
                               inicio + strlen(trecho_aplicacao));
    VERIFICAR(aplicacao && aplicacao->quantidade_filhos == 4);
    VERIFICAR(texto_no(aplicacao->filhos[0], fonte, "C"));
    VERIFICAR(texto_no(aplicacao->filhos[1], fonte, "<T>"));
    VERIFICAR(texto_no(aplicacao->filhos[2], fonte, "B<T>"));
    VERIFICAR(texto_no(aplicacao->filhos[3], fonte, "M<T>"));

    inicio = (size_t)(strstr(fonte, trecho_enum) - fonte);
    enumeracao = procurar_faixa(sintatico.raiz, NO_ENUM, inicio, inicio + strlen(trecho_enum));
    VERIFICAR(enumeracao && enumeracao->quantidade_filhos == 5);
    VERIFICAR(texto_no(enumeracao->filhos[0], fonte, "E"));
    VERIFICAR(texto_no(enumeracao->filhos[1], fonte, "<T>"));
    VERIFICAR(enumeracao->filhos[2]->tipo == NO_ENTRADA_ENUM);
    VERIFICAR(texto_no(enumeracao->filhos[2]->filhos[0], fonte, "a"));
    entrada = enumeracao->filhos[3];
    VERIFICAR(entrada->tipo == NO_ENTRADA_ENUM && entrada->quantidade_filhos == 4);
    VERIFICAR(texto_no(entrada->filhos[0], fonte, "b"));
    VERIFICAR(texto_no(entrada->filhos[1], fonte, "<int>"));
    VERIFICAR(texto_no(entrada->filhos[2], fonte, "new"));
    VERIFICAR(entrada->filhos[3]->tipo == NO_PARAMETRO);
    construtor = enumeracao->filhos[4];
    VERIFICAR(construtor->tipo == NO_CONSTRUTOR && construtor->quantidade_filhos == 3);
    VERIFICAR(texto_no(construtor->filhos[0], fonte, "E"));
    VERIFICAR(texto_no(construtor->filhos[1], fonte, "new"));
    VERIFICAR(texto_no(construtor->filhos[2], fonte, "(int v)"));

    inicio = (size_t)(strstr(fonte, trecho_ext) - fonte);
    extensao = procurar_faixa(sintatico.raiz, NO_EXTENSAO, inicio, inicio + strlen(trecho_ext));
    VERIFICAR(extensao && extensao->quantidade_filhos == 3);
    VERIFICAR(texto_no(extensao->filhos[0], fonte, "<T>"));
    VERIFICAR(texto_no(extensao->filhos[1], fonte, "List<T>"));
    membro = extensao->filhos[2];
    VERIFICAR(membro->tipo == NO_MEMBRO && membro->quantidade_filhos == 3);
    VERIFICAR(texto_no(membro->filhos[0], fonte, "T"));
    VERIFICAR(texto_no(membro->filhos[1], fonte, "first"));

    inicio = (size_t)(strstr(fonte, trecho_named) - fonte);
    extensao_nomeada = procurar_faixa(sintatico.raiz, NO_EXTENSAO, inicio,
                                      inicio + strlen(trecho_named));
    VERIFICAR(extensao_nomeada && extensao_nomeada->quantidade_filhos == 4);
    VERIFICAR(texto_no(extensao_nomeada->filhos[0], fonte, "Named"));
    VERIFICAR(texto_no(extensao_nomeada->filhos[1], fonte, "num"));
    membro = extensao_nomeada->filhos[2];
    VERIFICAR(membro->tipo == NO_MEMBRO && texto_no(membro->filhos[0], fonte, "scale"));
    VERIFICAR(texto_no(membro->filhos[1], fonte, "(int v)"));
    operador = extensao_nomeada->filhos[3];
    VERIFICAR(operador->tipo == NO_OPERADOR && fonte[operador->operador_inicio] == '~');
    VERIFICAR(operador->operador_fim == operador->operador_inicio + 1);

    inicio = (size_t)(strstr(fonte, trecho_id) - fonte);
    extensao_tipo = procurar_faixa(sintatico.raiz, NO_EXTENSAO_TIPO, inicio,
                                   inicio + strlen(trecho_id));
    VERIFICAR(extensao_tipo && !extensao_tipo->recuperado);
    VERIFICAR(extensao_tipo->quantidade_filhos == 7);
    VERIFICAR(texto_no(extensao_tipo->filhos[0], fonte, "Id"));
    representacao = extensao_tipo->filhos[1];
    VERIFICAR(representacao->tipo == NO_REPRESENTACAO);
    VERIFICAR(texto_no(representacao, fonte, ".new(@A int value)"));
    VERIFICAR(representacao->filhos[1]->tipo == NO_ANOTACAO);
    VERIFICAR(texto_no(extensao_tipo->filhos[2], fonte, "I"));
    construtor = extensao_tipo->filhos[3];
    VERIFICAR(construtor->tipo == NO_CONSTRUTOR && construtor->quantidade_filhos == 4);
    VERIFICAR(texto_no(construtor->filhos[0], fonte, "Id"));
    VERIFICAR(texto_no(construtor->filhos[1], fonte, "zero"));
    VERIFICAR(construtor->filhos[3]->tipo == NO_REDIRECIONAMENTO);
    VERIFICAR(texto_no(construtor->filhos[3], fonte, "this.new(0)"));
    factory = extensao_tipo->filhos[4];
    VERIFICAR(factory->tipo == NO_FACTORY && factory->quantidade_filhos == 4);
    VERIFICAR(texto_no(factory->filhos[0], fonte, "Id"));
    VERIFICAR(texto_no(factory->filhos[1], fonte, "copy"));
    VERIFICAR(texto_no(factory->filhos[2], fonte, "(int v)"));
    VERIFICAR(factory->filhos[3]->tipo == NO_REDIRECIONAMENTO);
    VERIFICAR(texto_no(factory->filhos[3]->filhos[0], fonte, "Other<int>"));
    VERIFICAR(texto_no(factory->filhos[3]->filhos[1], fonte, "new"));
    operador = extensao_tipo->filhos[5];
    VERIFICAR(operador->tipo == NO_OPERADOR && operador->quantidade_filhos == 3);
    VERIFICAR(fonte[operador->operador_inicio] == '<');
    VERIFICAR(operador->operador_fim == operador->operador_inicio + 1);
    VERIFICAR(texto_no(operador->filhos[0], fonte, "bool"));
    VERIFICAR(texto_no(operador->filhos[1], fonte, "(Id other)"));
    membro = extensao_tipo->filhos[6];
    VERIFICAR(membro->tipo == NO_MEMBRO && !membro->recuperado);
    VERIFICAR(texto_no(membro->filhos[0], fonte, "int"));
    VERIFICAR(texto_no(membro->filhos[1], fonte, "ok"));
    VERIFICAR(texto_no(membro->filhos[2], fonte, "value"));

    inicio = (size_t)(strstr(fonte, trecho_d) - fonte);
    classe = procurar_faixa(sintatico.raiz, NO_CLASSE, inicio, inicio + strlen(trecho_d));
    VERIFICAR(classe && classe->quantidade_filhos == 10);
    VERIFICAR(texto_no(classe->filhos[0], fonte, "D"));
    VERIFICAR(texto_no(classe->filhos[1], fonte, "B"));
    VERIFICAR(texto_no(classe->filhos[2], fonte, "M"));
    VERIFICAR(texto_no(classe->filhos[3], fonte, "I"));
    construtor = classe->filhos[4];
    VERIFICAR(construtor->tipo == NO_CONSTRUTOR && construtor->quantidade_filhos == 5);
    VERIFICAR(texto_no(construtor->filhos[0], fonte, "D"));
    parametros = construtor->filhos[1];
    VERIFICAR(parametros->tipo == NO_PARAMETRO && parametros->quantidade_filhos == 2);
    VERIFICAR(texto_no(parametros->filhos[0], fonte, "this.x"));
    VERIFICAR(texto_no(parametros->filhos[1], fonte, "{required this.y}"));
    inicializador = construtor->filhos[2];
    VERIFICAR(inicializador->tipo == NO_INICIALIZADOR);
    VERIFICAR(texto_no(inicializador, fonte, "this.x = x"));
    VERIFICAR(inicializador->operador_fim == inicializador->operador_inicio + 1);
    VERIFICAR(fonte[inicializador->operador_inicio] == '=');
    inicializador = construtor->filhos[3];
    VERIFICAR(inicializador->tipo == NO_INICIALIZADOR);
    VERIFICAR(texto_no(inicializador, fonte, "assert(x > 0)"));
    inicializador = construtor->filhos[4];
    VERIFICAR(inicializador->tipo == NO_INICIALIZADOR);
    VERIFICAR(texto_no(inicializador, fonte, "super.new()"));
    campo = classe->filhos[5];
    VERIFICAR(campo->tipo == NO_VARIAVEL && texto_no(campo->filhos[0], fonte, "int"));
    VERIFICAR(texto_no(campo->filhos[1], fonte, "x"));
    campo = classe->filhos[6];
    VERIFICAR(campo->tipo == NO_VARIAVEL && texto_no(campo->filhos[1], fonte, "y"));
    membro = classe->filhos[7];
    VERIFICAR(membro->tipo == NO_MEMBRO && membro->quantidade_filhos == 4);
    VERIFICAR(texto_no(membro->filhos[0], fonte, "void"));
    VERIFICAR(texto_no(membro->filhos[1], fonte, "f"));
    parametros = membro->filhos[2];
    VERIFICAR(parametros->tipo == NO_PARAMETRO && parametros->quantidade_filhos == 2);
    VERIFICAR(texto_no(parametros->filhos[0], fonte, "int a"));
    VERIFICAR(texto_no(parametros->filhos[1], fonte, "[int b = 1]"));
    VERIFICAR(membro->filhos[3]->tipo == NO_BLOCO);
    operador = classe->filhos[8];
    VERIFICAR(operador->tipo == NO_OPERADOR);
    VERIFICAR(operador->operador_fim - operador->operador_inicio == 2);
    VERIFICAR(memcmp(fonte + operador->operador_inicio, "[]", 2) == 0);
    operador = classe->filhos[9];
    VERIFICAR(operador->tipo == NO_OPERADOR);
    VERIFICAR(operador->operador_fim - operador->operador_inicio == 3);
    VERIFICAR(memcmp(fonte + operador->operador_inicio, "[]=", 3) == 0);

    liberar_resultado_sintatico(&sintatico);
    VERIFICAR(!sintatico.raiz && !sintatico.erros && sintatico.quantidade_erros == 0);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "class C {\n"
            "  C() : x = ;\n"
            "  int get ok => 1;\n"
            "}\n"
            "class D { int operator ++(int n) => n; }\n"
            "mixin M on A {}\n";
        size_t inicio_ok = (size_t)(strstr(malformados, "int get ok") - malformados);
        const char *trecho_mixin = "mixin M on A {}";
        size_t inicio_mixin = (size_t)(strstr(malformados, trecho_mixin) - malformados);
        const NoSintatico *classe_c, *classe_d, *mixin_ok, *getter, *op_invalido;
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados),
                                  &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
        VERIFICAR(sintatico.quantidade_erros == 2);
        VERIFICAR(sintatico.erros[0].linha == 2);
        VERIFICAR(strcmp(sintatico.erros[0].esperado, "expressao") == 0);
        VERIFICAR(sintatico.erros[1].linha == 5);
        VERIFICAR(strcmp(sintatico.erros[1].esperado, "operador declaravel") == 0);
        VERIFICAR(sintatico.raiz->quantidade_filhos == 3);
        classe_c = sintatico.raiz->filhos[0];
        VERIFICAR(classe_c->tipo == NO_CLASSE && classe_c->recuperado);
        construtor = classe_c->filhos[1];
        VERIFICAR(construtor->tipo == NO_CONSTRUTOR && construtor->recuperado);
        VERIFICAR(construtor->filhos[construtor->quantidade_filhos - 1]->tipo ==
                  NO_INICIALIZADOR);
        VERIFICAR(construtor->filhos[construtor->quantidade_filhos - 1]->recuperado);
        getter = procurar_faixa(classe_c, NO_MEMBRO, inicio_ok,
                                inicio_ok + strlen("int get ok => 1;"));
        VERIFICAR(getter && !getter->recuperado);
        VERIFICAR(texto_no(getter->filhos[1], malformados, "ok"));
        classe_d = sintatico.raiz->filhos[1];
        VERIFICAR(classe_d->tipo == NO_CLASSE && classe_d->recuperado);
        inicio = (size_t)(strstr(malformados, "int operator ++(int n) => n;") - malformados);
        op_invalido = procurar_faixa(classe_d, NO_OPERADOR, inicio,
                                     inicio + strlen("int operator ++(int n) => n;"));
        VERIFICAR(op_invalido && op_invalido->recuperado);
        mixin_ok = procurar_faixa(sintatico.raiz, NO_MIXIN, inicio_mixin,
                                  inicio_mixin + strlen(trecho_mixin));
        VERIFICAR(mixin_ok && !mixin_ok->recuperado);
        VERIFICAR(texto_no(mixin_ok->filhos[0], malformados, "M"));
        liberar_resultado_sintatico(&sintatico);
        VERIFICAR(!sintatico.raiz && !sintatico.erros && sintatico.quantidade_erros == 0);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_recuperacao_entre_tipos(void) {
    const char *fonte =
        "class A { int x; mixin(); extension(); "
        "@A base mixin M {} extension E on T {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *classe, *mixin;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 3);
    classe = sintatico.raiz->filhos[0];
    mixin = sintatico.raiz->filhos[1];
    VERIFICAR(classe->tipo == NO_CLASSE && classe->recuperado);
    VERIFICAR(classe->quantidade_filhos == 4);
    VERIFICAR(classe->filhos[2]->tipo == NO_MEMBRO && !classe->filhos[2]->recuperado);
    VERIFICAR(classe->filhos[3]->tipo == NO_MEMBRO && !classe->filhos[3]->recuperado);
    VERIFICAR(mixin->tipo == NO_MIXIN && !mixin->recuperado);
    VERIFICAR(mixin->filhos[0]->tipo == NO_ANOTACAO);
    VERIFICAR(sintatico.raiz->filhos[2]->tipo == NO_EXTENSAO);
    VERIFICAR(!sintatico.raiz->filhos[2]->recuperado);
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

static void verificar_instanciacao(void) {
    const char *fonte = "void f() { var x = new C(); }";
    const char *trecho = strstr(fonte, "new C()");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(trecho - fonte),
                        (size_t)(trecho - fonte) + strlen("new C()"));
    VERIFICAR(no && no->operador_inicio == (size_t)(strstr(trecho, "(") - fonte));
    VERIFICAR(no->operador_fim == no->operador_inicio + 1);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "void f() { new C; print(1); }";
    trecho = strstr(fonte, "print(1)");
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros > 0);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(trecho - fonte),
                             (size_t)(trecho - fonte) + strlen("print(1)")));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_construtor_new_generico(void) {
    const char *fonte = "void f() { var x = new C<int>.new(name: 1); }";
    const char *trecho = "new C<int>.new(name: 1)";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO && no->filhos[1]->tipo == NO_NOME);
    VERIFICAR(no->filhos[2]->tipo == NO_PARAMETRO);
    VERIFICAR(no->filhos[1]->fim - no->filhos[1]->inicio == 3);
    VERIFICAR(memcmp(fonte + no->filhos[1]->inicio, "new", 3) == 0);
    VERIFICAR(no->operador_inicio == (size_t)(strstr(inicio, "(name") - fonte));
    VERIFICAR(no->operador_fim == no->operador_inicio + 1);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_cadeia_de_cascatas(void) {
    const char *fonte = "void f() { var x = obj?..items[0]..save(); }";
    const char *trecho = "obj?..items[0]..save()";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *raiz, *primeira, *acesso, *chamada;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    raiz = procurar_faixa(sintatico.raiz, NO_CASCATA, (size_t)(inicio - fonte),
                          (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(raiz && raiz->quantidade_filhos == 2);
    primeira = raiz->filhos[0];
    chamada = raiz->filhos[1];
    VERIFICAR(primeira->tipo == NO_CASCATA && primeira->quantidade_filhos == 2);
    VERIFICAR(primeira->filhos[0]->tipo == NO_NOME);
    acesso = primeira->filhos[1];
    VERIFICAR(acesso->tipo == NO_ACESSO && acesso->quantidade_filhos == 2);
    VERIFICAR(acesso->filhos[0]->tipo == NO_NOME && acesso->filhos[1]->tipo == NO_LITERAL);
    VERIFICAR(chamada->tipo == NO_CHAMADA && chamada->quantidade_filhos == 2);
    VERIFICAR(chamada->filhos[0]->tipo == NO_NOME && chamada->filhos[1]->tipo == NO_PARAMETRO);
    VERIFICAR(primeira->operador_inicio == (size_t)(strstr(inicio, "?..") - fonte));
    VERIFICAR(primeira->operador_fim == primeira->operador_inicio + 3);
    VERIFICAR(raiz->operador_inicio == (size_t)(strstr(inicio, "..save") - fonte));
    VERIFICAR(raiz->operador_fim == raiz->operador_inicio + 2);
    VERIFICAR(acesso->operador_inicio == (size_t)(strstr(inicio, "[0]") - fonte));
    VERIFICAR(chamada->operador_inicio == (size_t)(strstr(inicio, "()") - fonte));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_construtor_e_throw(void) {
    const char *fonte = "void f() { var a = p.get<int>.new(); print(1); "
                        "var b = g(throw value++.member, print(2)); }";
    const char *acesso = "p.get<int>.new";
    const char *chamadas[] = {"print(1)", "print(2)"};
    size_t inicio = (size_t)(strstr(fonte, acesso) - fonte);
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros >= 2);
    no = procurar_faixa(sintatico.raiz, NO_ACESSO, inicio, inicio + strlen(acesso));
    VERIFICAR(no && no->recuperado);
    for (size_t i = 0; i < sizeof(chamadas) / sizeof(chamadas[0]); ++i) {
        inicio = (size_t)(strstr(fonte, chamadas[i]) - fonte);
        no = procurar_faixa(sintatico.raiz, NO_CHAMADA, inicio,
                           inicio + strlen(chamadas[i]));
        VERIFICAR(no && !no->recuperado);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_designacoes_instanciacao(void) {
    const char *fonte;
    const char *trecho;
    const char *inicio;
    const NoSintatico *no;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;

    fonte = "void f() { var x = new p.C(); }";
    trecho = "new p.C()";
    inicio = strstr(fonte, trecho);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO && no->filhos[1]->tipo == NO_PARAMETRO);
    VERIFICAR(no->filhos[0]->quantidade_filhos == 2);
    VERIFICAR(no->operador_inicio == (size_t)(strchr(inicio, '(') - fonte));
    VERIFICAR(no->operador_fim == no->operador_inicio + 1);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "void f() { var x = new p.C.named(a, b: c); }";
    trecho = "new p.C.named(a, b: c)";
    inicio = strstr(fonte, trecho);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO && no->filhos[1]->tipo == NO_PARAMETRO);
    VERIFICAR(no->filhos[0]->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->filhos[2]->tipo == NO_NOME);
    VERIFICAR(no->filhos[0]->filhos[2]->fim - no->filhos[0]->filhos[2]->inicio == 5);
    VERIFICAR(memcmp(fonte + no->filhos[0]->filhos[2]->inicio, "named", 5) == 0);
    VERIFICAR(no->filhos[1]->quantidade_filhos == 2);
    VERIFICAR(no->operador_inicio == (size_t)(strchr(inicio, '(') - fonte));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "void f() { var x = const C<int>.new(x: 1); }";
    trecho = "const C<int>.new(x: 1)";
    inicio = strstr(fonte, trecho);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO && no->filhos[1]->tipo == NO_NOME);
    VERIFICAR(no->filhos[2]->tipo == NO_PARAMETRO);
    VERIFICAR(no->filhos[1]->fim - no->filhos[1]->inicio == 3);
    VERIFICAR(memcmp(fonte + no->filhos[1]->inicio, "new", 3) == 0);
    VERIFICAR(no->operador_inicio == (size_t)(strstr(inicio, "(x") - fonte));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "void f() { var x = p.C<int>.new; }";
    trecho = "p.C<int>.new";
    inicio = strstr(fonte, trecho);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    no = procurar_faixa(sintatico.raiz, NO_ACESSO, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_ACESSO && no->filhos[1]->tipo == NO_NOME);
    VERIFICAR(no->operador_inicio == (size_t)(strstr(inicio, ".new") - fonte));
    VERIFICAR(no->operador_fim == no->operador_inicio + 1);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_seletores_em_cascata(void) {
    const char *fonte = "void f() { var x = obj..[0]..f().x += a; }";
    const char *trecho = "obj..[0]..f().x += a";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *raiz, *primeira, *indice, *atribuicao, *acesso, *chamada;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(inicio);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    raiz = procurar_faixa(sintatico.raiz, NO_CASCATA, (size_t)(inicio - fonte),
                          (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(raiz && raiz->quantidade_filhos == 2);
    primeira = raiz->filhos[0];
    atribuicao = raiz->filhos[1];
    VERIFICAR(primeira->tipo == NO_CASCATA && primeira->quantidade_filhos == 2);
    VERIFICAR(primeira->filhos[0]->tipo == NO_NOME);
    indice = primeira->filhos[1];
    VERIFICAR(indice->tipo == NO_ACESSO && indice->quantidade_filhos == 1);
    VERIFICAR(indice->filhos[0]->tipo == NO_LITERAL);
    VERIFICAR(atribuicao->tipo == NO_ATRIBUICAO && atribuicao->quantidade_filhos == 2);
    VERIFICAR(atribuicao->filhos[1]->tipo == NO_NOME);
    acesso = atribuicao->filhos[0];
    VERIFICAR(acesso->tipo == NO_ACESSO && acesso->quantidade_filhos == 2);
    chamada = acesso->filhos[0];
    VERIFICAR(chamada->tipo == NO_CHAMADA && chamada->quantidade_filhos == 2);
    VERIFICAR(chamada->filhos[0]->tipo == NO_NOME && chamada->filhos[1]->tipo == NO_PARAMETRO);
    VERIFICAR(primeira->operador_inicio == (size_t)(strstr(inicio, "..[") - fonte));
    VERIFICAR(primeira->operador_fim == primeira->operador_inicio + 2);
    VERIFICAR(raiz->operador_inicio == (size_t)(strstr(inicio, "..f") - fonte));
    VERIFICAR(raiz->operador_fim == raiz->operador_inicio + 2);
    VERIFICAR(indice->operador_inicio == (size_t)(strstr(inicio, "[0]") - fonte));
    VERIFICAR(atribuicao->operador_inicio == (size_t)(strstr(inicio, "+=") - fonte));
    VERIFICAR(atribuicao->operador_fim == atribuicao->operador_inicio + 2);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_cascata_e_atribuicao(void) {
    static const char *const fontes[] = {
        "void f() { obj..x! = v; continua(1); }",
        "void f() { obj..x++; continua(1); }",
        "void f() { f(x + 1) = value; continua(1); }",
        "void f() { f(name:); continua(1); }"
    };
    size_t i;
    for (i = 0; i < sizeof(fontes) / sizeof(fontes[0]); ++i) {
        const char *seguinte = strstr(fontes[i], "continua(1)");
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        VERIFICAR(seguinte);
        VERIFICAR(analisar_lexico((const unsigned char *)fontes[i], strlen(fontes[i]),
                                  &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)fontes[i], strlen(fontes[i]),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.quantidade_erros > 0);
        VERIFICAR(sintatico.raiz->recuperado);
        VERIFICAR(procurar_faixa(sintatico.raiz, NO_CHAMADA,
                                 (size_t)(seguinte - fontes[i]),
                                 (size_t)(seguinte - fontes[i]) + strlen("continua(1)")));
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_lacunas_matriz_expressoes(void) {
    verificar_expressao("void f() { a.x += b; }", "a.x += b",
                       NO_ATRIBUICAO, NO_ACESSO, NO_NOME, "+=");
    verificar_expressao("void f() { obj?.campo[i] += v; }", "obj?.campo[i] += v",
                       NO_ATRIBUICAO, NO_ACESSO, NO_NOME, "+=");
    verificar_expressao("void f() { obj?.campo[i] += v; }", "obj?.campo[i]",
                       NO_ACESSO, NO_ACESSO, NO_NOME, "[");
    verificar_expressao("void f() { obj?.campo[i] += v; }", "obj?.campo",
                       NO_ACESSO, NO_NOME, NO_NOME, "?.");
    verificar_unario("void f() { ++super.x; }", "++super.x", NO_ACESSO, "++");
    verificar_unario("void f() { a[0]++; }", "a[0]++", NO_ACESSO, "++");
    verificar_unario("void f() { -super.x; }", "-super.x", NO_ACESSO, "-");
    verificar_expressao("void f() { super.f(); }", "super.f()",
                       NO_CHAMADA, NO_ACESSO, NO_PARAMETRO, "(");
    verificar_unario("void f() { throw a ? b : c; }", "throw a ? b : c",
                     NO_CONDICIONAL, "throw");
    verificar_expressao("void f() { await.C<int>.new(); }", "await.C<int>.new()",
                       NO_CHAMADA, NO_ACESSO, NO_PARAMETRO, "(");
    verificar_unario("void f() async { await f<T>[0]; }", "await f<T>[0]", NO_ACESSO, "await");
    verificar_expressao("void f() async { await f<T>[0]; }", "f<T>[0]",
                       NO_ACESSO, NO_ACESSO, NO_LITERAL, "[");
    verificar_designacoes_instanciacao();
    verificar_seletores_em_cascata();
    verificar_recuperacao_cascata_e_atribuicao();
}

static void verificar_argumento_nomeado(void) {
    const char *fonte = "void f() { var x = g(a, name: b + c); }";
    const char *trecho = "name: b + c";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *argumento, *chamada, *lista;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    argumento = procurar_faixa(sintatico.raiz, NO_PARAMETRO, (size_t)(inicio - fonte),
                               (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(argumento && argumento->quantidade_filhos == 2);
    VERIFICAR(argumento->filhos[0]->tipo == NO_NOME);
    VERIFICAR(argumento->filhos[1]->tipo == NO_OPERACAO);
    VERIFICAR(argumento->filhos[0]->inicio == (size_t)(inicio - fonte));
    VERIFICAR(argumento->filhos[0]->fim == argumento->filhos[0]->inicio + 4);
    {
        const char *chamada_texto = "g(a, name: b + c)";
        const char *chamada_inicio = strstr(fonte, chamada_texto);
        VERIFICAR(chamada_inicio);
        chamada = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(chamada_inicio - fonte),
                                 (size_t)(chamada_inicio - fonte) + strlen(chamada_texto));
    }
    VERIFICAR(chamada && chamada->quantidade_filhos == 2);
    lista = chamada->filhos[1];
    VERIFICAR(lista->tipo == NO_PARAMETRO && lista->quantidade_filhos == 2);
    VERIFICAR(lista->filhos[0]->tipo == NO_NOME && lista->filhos[1] == argumento);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_chamada_generica(void) {
    const char *fonte = "void f() { var x = g<List<int>>(a, name: b); }";
    const char *trecho = "g<List<int>>(a, name: b)";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *chamada, *argumentos, *nomeado;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    chamada = procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(inicio - fonte),
                             (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(chamada && chamada->quantidade_filhos == 3);
    VERIFICAR(chamada->filhos[0]->tipo == NO_NOME && chamada->filhos[1]->tipo == NO_TIPO);
    argumentos = chamada->filhos[2];
    VERIFICAR(argumentos->tipo == NO_PARAMETRO && argumentos->quantidade_filhos == 2);
    VERIFICAR(argumentos->filhos[0]->tipo == NO_NOME);
    nomeado = argumentos->filhos[1];
    VERIFICAR(nomeado->tipo == NO_PARAMETRO && nomeado->quantidade_filhos == 2);
    VERIFICAR(nomeado->filhos[0]->tipo == NO_NOME && nomeado->filhos[1]->tipo == NO_NOME);
    VERIFICAR(chamada->operador_inicio == (size_t)(strstr(inicio, "(a,") - fonte));
    VERIFICAR(chamada->operador_fim == chamada->operador_inicio + 1);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_campo_nomeado_registro(void) {
    const char *fonte = "void f() { var r = (a, name: b + c); }";
    const char *registro_texto = "(a, name: b + c)";
    const char *registro_inicio = strstr(fonte, registro_texto);
    const char *campo_inicio = strstr(fonte, "name: b + c");
    const NoSintatico *registro, *campo;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && registro_inicio && campo_inicio);
    registro = procurar_faixa(sintatico.raiz, NO_REGISTRO, (size_t)(registro_inicio - fonte),
                               (size_t)(registro_inicio - fonte) + strlen(registro_texto));
    campo = procurar_faixa(sintatico.raiz, NO_EXPRESSAO, (size_t)(campo_inicio - fonte),
                            (size_t)(campo_inicio - fonte) + strlen("name: b + c"));
    VERIFICAR(registro && registro->quantidade_filhos == 2 && campo == registro->filhos[1]);
    VERIFICAR(registro->filhos[0]->tipo == NO_NOME && campo->quantidade_filhos == 2);
    VERIFICAR(campo->filhos[0]->tipo == NO_NOME && campo->filhos[1]->tipo == NO_OPERACAO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_campo_nomeado_registro_constante(void) {
    const char *fonte = "void f() { var r = const (a, name: b); }";
    const char *trecho = "const (a, name: b)";
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *registro;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido && inicio);
    registro = procurar_faixa(sintatico.raiz, NO_REGISTRO, (size_t)(inicio - fonte),
                               (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(registro && registro->quantidade_filhos == 2);
    VERIFICAR(registro->filhos[0]->tipo == NO_NOME && registro->filhos[1]->tipo == NO_EXPRESSAO);
    VERIFICAR(registro->filhos[1]->quantidade_filhos == 2);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_argumento_nomeado(void) {
    const char *fonte = "void f() { g(name:); print(1); }";
    const char *nome = strstr(fonte, "name:");
    const char *seguinte = strstr(fonte, "print(1)");
    const NoSintatico *argumento;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros && sintatico.raiz->recuperado);
    VERIFICAR(nome && seguinte);
    argumento = procurar_faixa(sintatico.raiz, NO_PARAMETRO, (size_t)(nome - fonte),
                               (size_t)(nome - fonte) + strlen("name:"));
    VERIFICAR(argumento && argumento->recuperado && argumento->quantidade_filhos == 2);
    VERIFICAR(argumento->filhos[1]->tipo == NO_RECUPERADO && argumento->filhos[1]->recuperado);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_CHAMADA, (size_t)(seguinte - fonte),
                             (size_t)(seguinte - fonte) + strlen("print(1)")));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_throw(void) {
    const char *fonte = "void f() { var x = throw a + b; }";
    const char *trecho = strstr(fonte, "throw a + b");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_OPERACAO, (size_t)(trecho - fonte),
                        (size_t)(trecho - fonte) + strlen("throw a + b"));
    VERIFICAR(no && no->quantidade_filhos == 1 && no->filhos[0]->tipo == NO_OPERACAO);
    VERIFICAR(no->operador_fim - no->operador_inicio == 5);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_operadores_binarios(void) {
    static const char *const operadores[] = {
        "*", "/", "~/", "%", "+", "-", "<<", ">>", ">>>",
        "&", "^", "|", "<", ">", "<=", ">=", "==", "!=",
        "&&", "||", "??", "=", "*=", "/=", "~/=", "%=", "+=",
        "-=", "<<=", ">>=", ">>>=", "&=", "^=", "|=", "?" "?="
    };
    size_t i;
    for (i = 0; i < sizeof(operadores) / sizeof(operadores[0]); ++i) {
        char fonte[128], trecho[64];
        TipoNoSintatico tipo = i >= 21 ? NO_ATRIBUICAO : NO_OPERACAO;
        snprintf(trecho, sizeof(trecho), "a %s b", operadores[i]);
        snprintf(fonte, sizeof(fonte), "void f() { %s; }", trecho);
        verificar_expressao(fonte, trecho, tipo, NO_NOME, NO_NOME, operadores[i]);
        snprintf(fonte, sizeof(fonte), "void f() { a %s ; print(1); }", operadores[i]);
        verificar_familia(fonte, 0, NO_CHAMADA);
    }
}

static void verificar_par_operadores(const char *fonte, const char *trecho,
                                    TipoNoSintatico tipo, const char *raiz_operador,
                                    const char *interno_operador, size_t indice_interno) {
    const char *inicio = strstr(fonte, trecho);
    const char *meio;
    const NoSintatico *raiz, *interno;
    const NoSintatico *folhas[3];
    const char *posicoes[3];
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i;
    VERIFICAR(inicio && indice_interno < 2);
    meio = strstr(inicio, " b ");
    VERIFICAR(meio);
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    raiz = procurar_faixa(sintatico.raiz, tipo, (size_t)(inicio - fonte),
                          (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(raiz && raiz->quantidade_filhos == 2);
    VERIFICAR(raiz->operador_fim - raiz->operador_inicio == strlen(raiz_operador));
    VERIFICAR(memcmp(fonte + raiz->operador_inicio, raiz_operador, strlen(raiz_operador)) == 0);
    interno = raiz->filhos[indice_interno];
    VERIFICAR(interno->tipo == tipo && interno->quantidade_filhos == 2);
    VERIFICAR(interno->filhos[0]->tipo == NO_NOME && interno->filhos[1]->tipo == NO_NOME);
    VERIFICAR(raiz->filhos[1 - indice_interno]->tipo == NO_NOME);
    VERIFICAR(interno->operador_fim - interno->operador_inicio == strlen(interno_operador));
    VERIFICAR(memcmp(fonte + interno->operador_inicio, interno_operador, strlen(interno_operador)) == 0);
    folhas[0] = indice_interno == 0 ? interno->filhos[0] : raiz->filhos[0];
    folhas[1] = interno->filhos[indice_interno == 0 ? 1 : 0];
    folhas[2] = indice_interno == 0 ? raiz->filhos[1] : interno->filhos[1];
    posicoes[0] = inicio;
    posicoes[1] = meio + 1;
    posicoes[2] = inicio + strlen(trecho) - 1;
    for (i = 0; i < 3; ++i) {
        VERIFICAR(folhas[i]->inicio == (size_t)(posicoes[i] - fonte));
        VERIFICAR(folhas[i]->fim == folhas[i]->inicio + 1);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_matriz_precedencia(void) {
    static const struct { const char *texto; int nivel; } operadores[] = {
        {"??", 0}, {"||", 1}, {"&&", 2}, {"==", 3}, {"!=", 3},
        {"<", 4}, {">", 4}, {"<=", 4}, {">=", 4}, {"|", 5},
        {"^", 6}, {"&", 7}, {"<<", 8}, {">>", 8}, {">>>", 8},
        {"+", 9}, {"-", 9}, {"*", 10}, {"/", 10}, {"~/", 10}, {"%", 10}
    };
    size_t i, j;
    for (i = 0; i < sizeof(operadores) / sizeof(operadores[0]); ++i) {
        for (j = 0; j < sizeof(operadores) / sizeof(operadores[0]); ++j) {
            char fonte[128], trecho[64];
            if (operadores[i].nivel == operadores[j].nivel &&
                (operadores[i].nivel == 3 || operadores[i].nivel == 4)) continue;
            snprintf(trecho, sizeof(trecho), "a %s b %s c", operadores[i].texto, operadores[j].texto);
            snprintf(fonte, sizeof(fonte), "void f() { var x = %s; }", trecho);
            if (strcmp(operadores[i].texto, "<") == 0 &&
                (strcmp(operadores[j].texto, ">>") == 0 ||
                 strcmp(operadores[j].texto, ">>>") == 0))
                verificar_expressao(fonte, trecho, NO_OPERACAO, NO_ACESSO, NO_NOME,
                                    operadores[j].texto + 1);
            else if (operadores[i].nivel < operadores[j].nivel)
                verificar_par_operadores(fonte, trecho, NO_OPERACAO, operadores[i].texto, operadores[j].texto, 1);
            else
                verificar_par_operadores(fonte, trecho, NO_OPERACAO, operadores[j].texto, operadores[i].texto, 0);
        }
    }
}

static void verificar_operadores_nao_associativos(void) {
    static const char *const grupos[][4] = {
        {"==", "!=", NULL, NULL}, {"<", ">", "<=", ">="}
    };
    size_t g, i, j;
    for (g = 0; g < 2; ++g)
        for (i = 0; i < 4 && grupos[g][i]; ++i)
            for (j = 0; j < 4 && grupos[g][j]; ++j) {
                char fonte[128];
                snprintf(fonte, sizeof(fonte), "void f() { var x = a %s b %s c; print(1); }",
                         grupos[g][i], grupos[g][j]);
                verificar_familia(fonte, 0, NO_CHAMADA);
            }
}

static void verificar_associatividade_atribuicoes(void) {
    static const char *const ops[] = {
        "=", "*=", "/=", "~/=", "%=", "+=", "-=", "<<=", ">>=",
        ">>>=", "&=", "^=", "|=", "?" "?="
    };
    size_t i, j;
    for (i = 0; i < sizeof(ops) / sizeof(ops[0]); ++i)
        for (j = 0; j < sizeof(ops) / sizeof(ops[0]); ++j) {
            char fonte[128], trecho[64];
            snprintf(trecho, sizeof(trecho), "a %s b %s c", ops[i], ops[j]);
            snprintf(fonte, sizeof(fonte), "void f() { %s; }", trecho);
            verificar_par_operadores(fonte, trecho, NO_ATRIBUICAO, ops[i], ops[j], 1);
        }
}

static void verificar_unarios_incompletos(void) {
    static const char *const operadores[] = {"!", "~", "-", "++", "--", "await", "throw"};
    size_t i;
    for (i = 0; i < sizeof(operadores) / sizeof(operadores[0]); ++i) {
        char fonte[96];
        snprintf(fonte, sizeof(fonte), "void f() %s{ var x = %s ; print(1); }",
                 strcmp(operadores[i], "await") == 0 ? "async " : "", operadores[i]);
        verificar_familia(fonte, 0, NO_CHAMADA);
    }
}

static void verificar_faixas_literais(void) {
    static const struct { const char *texto; TipoNoSintatico tipo; } casos[] = {
        {"null", NO_LITERAL}, {"true", NO_LITERAL}, {"false", NO_LITERAL},
        {"42", NO_LITERAL}, {"0xFF_01", NO_LITERAL}, {".5", NO_LITERAL},
        {"1.2e-3", NO_LITERAL}, {"#foo.bar", NO_LITERAL}, {"#[]=", NO_LITERAL},
        {"'texto'", NO_STRING}, {"r'crua'", NO_STRING}, {"[1, 2]", NO_COLECAO},
        {"{'a': 1}", NO_COLECAO}, {"(1,)", NO_REGISTRO}, {"(nome: 1)", NO_REGISTRO}
    };
    size_t i;
    for (i = 0; i < sizeof(casos) / sizeof(casos[0]); ++i) {
        char fonte[128];
        const char *inicio;
        const NoSintatico *no;
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        snprintf(fonte, sizeof(fonte), "void f() {\n var x = %s; }", casos[i].texto);
        inicio = strstr(fonte, casos[i].texto);
        VERIFICAR(inicio && analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
        VERIFICAR(sintatico.valido);
        no = procurar_faixa(sintatico.raiz, casos[i].tipo, (size_t)(inicio - fonte),
                            (size_t)(inicio - fonte) + strlen(casos[i].texto));
        VERIFICAR(no && no->linha == 2 && !no->recuperado);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_operadores_maior_separados(void) {
    verificar_expressao("void f() { var x = a > /* separador */ > b + c; }",
                        "a > /* separador */ > b + c", NO_OPERACAO, NO_NOME,
                        NO_OPERACAO, "> /* separador */ >");
    verificar_expressao("void f() { var x = a > = b; }", "a > = b",
                        NO_OPERACAO, NO_NOME, NO_NOME, "> =");
    verificar_expressao("void f() { var x = a > >> = b; }", "a > >> = b",
                        NO_ATRIBUICAO, NO_NOME, NO_NOME, "> >> =");
    verificar_expressao("void f() { var x = super<T> > a; }", "super<T> > a",
                        NO_OPERACAO, NO_NOME, NO_OPERACAO, "<");
    verificar_expressao("void f() { var x = super<T> > a; }", "T> > a",
                        NO_OPERACAO, NO_NOME, NO_NOME, "> >");
    verificar_expressao("void f() { var x = obj..x >> = a; }", "obj..x >> = a",
                        NO_CASCATA, NO_NOME, NO_ATRIBUICAO, "..");
    verificar_expressao("void f() { var x = obj..x >> = a; }", "x >> = a",
                        NO_ATRIBUICAO, NO_NOME, NO_NOME, ">> =");
    verificar_familia("void f() { var x = a > = b < c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a > > ; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a is /* tipo */ ! T > = b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a is T? ?; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a is p.q.T; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<void? Function()>(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<Function<T>(T), await, yield>(); }", 1, NO_CHAMADA);
    verificar_familia("void f() { var x = f<p.get>(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = #> > >; }", 1, NO_LITERAL);
    verificar_familia("void f() { var x = switch (v) { > = 0 => 1 }; }", 1, NO_PADRAO);
    verificar_expressao("void f() { var x = f<T>> b; }", "f<T>> b",
                        NO_OPERACAO, NO_ACESSO, NO_NOME, ">");
    verificar_expressao("void f() { var x = f<T>> b; }", "f<T>",
                        NO_ACESSO, NO_NOME, NO_TIPO, "<");
    verificar_expressao("void f() { var x = f<T>>>> b; }", "f<T>>>> b",
                        NO_OPERACAO, NO_ACESSO, NO_NOME, ">>>");
}

static void verificar_estrutura_for_em_colecao(void) {
    const char *fonte = "void f() {\nvar v = [for (@A final int? x in itens) x];\n}";
    const char *trecho = "for (@A final int? x in itens) x";
    size_t inicio = (size_t)(strstr(fonte, trecho) - fonte);
    size_t tipo_inicio = (size_t)(strstr(fonte, "int?") - fonte);
    size_t iteravel_inicio = (size_t)(strstr(fonte, "itens") - fonte);
    const NoSintatico *laco, *declaracao;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    laco = procurar_faixa(sintatico.raiz, NO_FOR, inicio, inicio + strlen(trecho));
    VERIFICAR(laco && laco->linha == 2 && laco->quantidade_filhos == 3);
    declaracao = laco->filhos[0];
    VERIFICAR(declaracao->tipo == NO_VARIAVEL && declaracao->quantidade_filhos == 3);
    VERIFICAR(declaracao->filhos[0]->tipo == NO_ANOTACAO);
    VERIFICAR(procurar_faixa(declaracao, NO_TIPO, tipo_inicio, tipo_inicio + 4));
    VERIFICAR(declaracao->filhos[2]->tipo == NO_NOME);
    VERIFICAR(laco->filhos[1]->tipo == NO_NOME && laco->filhos[1]->inicio == iteravel_inicio);
    VERIFICAR(laco->filhos[2]->tipo == NO_EXPRESSAO && laco->filhos[2]->fim == laco->fim);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_formas_de_colecao(void) {
    const char *fonte =
        "var lista = const <int>[0, ?valor, ...itens, ...?outros, "
        "if (ok) 1 else 2, for (;;) 3];\n"
        "var conjunto = <int>{4};\n"
        "var mapa = <String, int>{'a': 5, ?chave: 6, 'b': ?v, ?k: ?w, "
        "await for (x in xs) x: 7};\n"
        "var vazio = (); var unico = (8,); var nomeado = (nome: 9); "
        "var misto = const (10, campo: <int>[]);";
    const struct {
        const char *trecho;
        TipoNoSintatico tipo;
        size_t filhos;
        const char *operador;
    } formas[] = {
        {"const <int>[0, ?valor, ...itens, ...?outros, if (ok) 1 else 2, for (;;) 3]",
         NO_COLECAO, 2, NULL},
        {"[0, ?valor, ...itens, ...?outros, if (ok) 1 else 2, for (;;) 3]",
         NO_COLECAO, 6, NULL},
        {"?valor", NO_EXPRESSAO, 1, "?"},
        {"...itens", NO_EXPRESSAO, 1, "..."},
        {"...?outros", NO_EXPRESSAO, 1, "...?"},
        {"if (ok) 1 else 2", NO_IF, 3, NULL},
        {"for (;;) 3", NO_FOR, 1, NULL},
        {"{4}", NO_COLECAO, 1, NULL},
        {"{'a': 5, ?chave: 6, 'b': ?v, ?k: ?w, await for (x in xs) x: 7}",
         NO_COLECAO, 5, NULL},
        {"'a': 5", NO_EXPRESSAO, 2, ":"},
        {"?chave: 6", NO_EXPRESSAO, 2, ":"},
        {"'b': ?v", NO_EXPRESSAO, 2, ":"},
        {"?k: ?w", NO_EXPRESSAO, 2, ":"},
        {"await for (x in xs) x: 7", NO_FOR, 3, NULL},
        {"()", NO_REGISTRO, 0, NULL},
        {"(8,)", NO_REGISTRO, 1, NULL},
        {"(nome: 9)", NO_REGISTRO, 1, NULL},
        {"const (10, campo: <int>[])", NO_REGISTRO, 2, NULL}
    };
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    size_t i;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    for (i = 0; i < sizeof formas / sizeof formas[0]; ++i) {
        const char *trecho = strstr(fonte, formas[i].trecho);
        const NoSintatico *no;
        VERIFICAR(trecho);
        no = procurar_faixa(sintatico.raiz, formas[i].tipo,
                            (size_t)(trecho - fonte),
                            (size_t)(trecho - fonte) + strlen(formas[i].trecho));
        VERIFICAR(no && no->quantidade_filhos == formas[i].filhos && !no->recuperado);
        if (formas[i].operador) {
            size_t inicio = (size_t)(strstr(trecho, formas[i].operador) - fonte);
            VERIFICAR(no->operador_inicio == inicio);
            VERIFICAR(no->operador_fim == inicio + strlen(formas[i].operador));
            if (formas[i].operador[0] == ':') {
                const NoSintatico *chave = no->filhos[0], *valor = no->filhos[1];
                if (trecho[0] == '?') {
                    VERIFICAR(chave->tipo == NO_EXPRESSAO && chave->quantidade_filhos == 1);
                    VERIFICAR(chave->operador_inicio == no->inicio && chave->operador_fim == no->inicio + 1);
                    VERIFICAR(chave->filhos[0]->tipo == NO_NOME && chave->fim == chave->filhos[0]->fim);
                }
                if (fonte[inicio + 2] == '?') {
                    VERIFICAR(valor->tipo == NO_EXPRESSAO && valor->quantidade_filhos == 1);
                    VERIFICAR(valor->operador_inicio == inicio + 2 && valor->operador_fim == inicio + 3);
                    VERIFICAR(valor->filhos[0]->tipo == NO_NOME && valor->fim == valor->filhos[0]->fim);
                }
            }
        }
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_elementos_colecao(void) {
    const char *casos[] = {
        "[... ]",
        "{chave: }",
        "(campo: )",
        "[if (ok) , 2]",
        "[for (obj.item in itens) item]",
        "[for ((a,b) in itens) a]",
        "[for (var item = outro in itens) item]",
        "[for (var a, b in itens) a]",
        "[for (var (x) as T in itens) x]",
        "[for (var P(x) || y in itens) x]",
        "[if (v case {...var x}) x]",
        "switch (v) { (...x,) => x }",
        "switch (v) { [x: y] => x }",
        "switch (v) { [var [x]] => x }",
        "switch (v) { final 1 => x }",
        "switch (v) { void(:x) => x }",
        "switch (v) { p.get.new => x }"
    };
    size_t i;
    for (i = 0; i < sizeof casos / sizeof casos[0]; ++i) {
        char fonte[160];
        const char *chamada;
        const NoSintatico *retomada;
        ResultadoLexico lexico;
        ResultadoSintatico sintatico;
        snprintf(fonte, sizeof fonte, "void f() {\nvar x = %s;\ncontinua(1);\n}", casos[i]);
        chamada = strstr(fonte, "continua(1)");
        VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
        VERIFICAR(sintatico.quantidade_erros == 1 && sintatico.erros[0].linha == 2);
        if (strcmp(casos[i], "[... ]") == 0) {
            size_t inicio = (size_t)(strstr(fonte, "... ") - fonte);
            const NoSintatico *item = procurar_faixa(sintatico.raiz, NO_EXPRESSAO, inicio, inicio + 4);
            VERIFICAR(item && item->recuperado && item->quantidade_filhos == 1);
            VERIFICAR(item->filhos[0]->tipo == NO_RECUPERADO);
            VERIFICAR(item->filhos[0]->inicio == item->fim && item->filhos[0]->fim == item->fim);
        }
        retomada = procurar_faixa(sintatico.raiz, NO_CHAMADA,
                                  (size_t)(chamada - fonte),
                                  (size_t)(chamada - fonte) + strlen("continua(1)"));
        VERIFICAR(retomada && !retomada->recuperado && retomada->linha == 3);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
    verificar_familia("void f() { var v = [for (final (a,b) in itens) a]; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var v = [for (var p.Ponto<int>(:x) in itens) x]; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var v = [for (final <int>[a] in itens) a]; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var v = [for (@A('${f()}') final (int,int) await in itens) x]; }",
                      1, NO_INTERPOLACAO);
    verificar_familia("void f() { var v = [for (final (int,int) Function() x in itens) x]; }",
                      1, NO_TIPO);
    verificar_familia("void f() { var v = [for (item in itens) item]; }",
                      1, NO_FOR);
    verificar_familia("void f() { var v = [for (@A p.T x = item; ok; next()) x]; }",
                      1, NO_ANOTACAO);
    verificar_familia("void f() { var v = [for (var p.Ponto<int>(:x) = ponto; ok; next()) x]; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var v = [if (x case {...}) x]; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var v = [if (x case [...var y]) y]; }",
                      1, NO_PADRAO);
    verificar_expressao("void f() { var v = switch (val) { {items?[i]: x} => x }; }",
                        "items?[i]", NO_ACESSO, NO_NOME, NO_NOME, "?[");
    verificar_expressao("void f() { var v = switch (val) { {a = b: x} => x }; }",
                        "a = b", NO_ATRIBUICAO, NO_NOME, NO_NOME, "=");
}

static void verificar_lacunas_matriz_colecoes(void) {
    const char *fonte =
        "void f() {\n"
        "var lista = const <int>[?v, ...xs, ...?ys, if (ok) 1 else 2, for (;;) 3];\n"
        "var conjunto = <int>{4};\n"
        "var mapa = {?k: ?w, 'a': 1};\n"
        "var r = const (1, nome: (2,));\n"
        "var curta = '$nome';\n"
        "var longa = '${nome}';\n"
        "var bruta = r'$nome ${nome}';\n"
        "var nested = '${f({'chave': 1})}';\n"
        "}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *lista, *elementos, *conjunto, *mapa, *registro;
    const NoSintatico *curta, *longa, *bruta, *nested, *inter, *chamada, *interno;
    size_t inicio;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte), &lexico, &sintatico));
    VERIFICAR(sintatico.valido);

    {
        const char *trecho_lista =
            "const <int>[?v, ...xs, ...?ys, if (ok) 1 else 2, for (;;) 3]";
        inicio = (size_t)(strstr(fonte, trecho_lista) - fonte);
        lista = procurar_faixa(sintatico.raiz, NO_COLECAO, inicio,
                               inicio + strlen(trecho_lista));
        VERIFICAR(lista && lista->quantidade_filhos == 2 && lista->filhos[0]->tipo == NO_TIPO);
    }
    elementos = lista->filhos[1];
    VERIFICAR(elementos->tipo == NO_COLECAO && elementos->quantidade_filhos == 5);
    VERIFICAR(elementos->filhos[0]->tipo == NO_EXPRESSAO);
    VERIFICAR(elementos->filhos[0]->operador_fim - elementos->filhos[0]->operador_inicio == 1);
    VERIFICAR(elementos->filhos[1]->tipo == NO_EXPRESSAO);
    VERIFICAR(elementos->filhos[1]->operador_fim - elementos->filhos[1]->operador_inicio == 3);
    VERIFICAR(elementos->filhos[2]->tipo == NO_EXPRESSAO);
    VERIFICAR(elementos->filhos[2]->operador_fim - elementos->filhos[2]->operador_inicio == 4);
    VERIFICAR(elementos->filhos[3]->tipo == NO_IF && elementos->filhos[3]->quantidade_filhos == 3);
    VERIFICAR(elementos->filhos[4]->tipo == NO_FOR);

    inicio = (size_t)(strstr(fonte, "<int>{4}") - fonte);
    conjunto = procurar_faixa(sintatico.raiz, NO_COLECAO, inicio, inicio + strlen("<int>{4}"));
    VERIFICAR(conjunto && conjunto->quantidade_filhos == 2);
    VERIFICAR(conjunto->filhos[0]->tipo == NO_TIPO);
    VERIFICAR(conjunto->filhos[1]->tipo == NO_COLECAO && conjunto->filhos[1]->quantidade_filhos == 1);

    inicio = (size_t)(strstr(fonte, "{?k: ?w, 'a': 1}") - fonte);
    mapa = procurar_faixa(sintatico.raiz, NO_COLECAO, inicio, inicio + strlen("{?k: ?w, 'a': 1}"));
    VERIFICAR(mapa && mapa->quantidade_filhos == 2);
    VERIFICAR(mapa->filhos[0]->tipo == NO_EXPRESSAO && mapa->filhos[0]->quantidade_filhos == 2);
    VERIFICAR(mapa->filhos[0]->filhos[0]->tipo == NO_EXPRESSAO);
    VERIFICAR(mapa->filhos[0]->filhos[0]->operador_fim - mapa->filhos[0]->filhos[0]->operador_inicio == 1);
    VERIFICAR(mapa->filhos[0]->filhos[1]->tipo == NO_EXPRESSAO);
    VERIFICAR(mapa->filhos[0]->filhos[1]->operador_fim - mapa->filhos[0]->filhos[1]->operador_inicio == 1);

    inicio = (size_t)(strstr(fonte, "const (1, nome: (2,))") - fonte);
    registro = procurar_faixa(sintatico.raiz, NO_REGISTRO, inicio,
                              inicio + strlen("const (1, nome: (2,))"));
    VERIFICAR(registro && registro->quantidade_filhos == 2);
    VERIFICAR(registro->filhos[0]->tipo == NO_LITERAL);
    VERIFICAR(registro->filhos[1]->tipo == NO_EXPRESSAO && registro->filhos[1]->quantidade_filhos == 2);
    VERIFICAR(texto_no(registro->filhos[1]->filhos[0], fonte, "nome"));
    VERIFICAR(registro->filhos[1]->filhos[1]->tipo == NO_REGISTRO);

    inicio = (size_t)(strstr(fonte, "'$nome'") - fonte);
    curta = procurar_faixa(sintatico.raiz, NO_STRING, inicio, inicio + strlen("'$nome'"));
    VERIFICAR(curta && curta->quantidade_filhos == 1);
    VERIFICAR(curta->filhos[0]->tipo == NO_INTERPOLACAO && curta->filhos[0]->quantidade_filhos == 1);
    VERIFICAR(curta->filhos[0]->filhos[0]->tipo == NO_NOME);
    VERIFICAR(texto_no(curta->filhos[0]->filhos[0], fonte, "nome"));

    inicio = (size_t)(strstr(fonte, "'${nome}'") - fonte);
    longa = procurar_faixa(sintatico.raiz, NO_STRING, inicio, inicio + strlen("'${nome}'"));
    VERIFICAR(longa && longa->quantidade_filhos == 1);
    VERIFICAR(longa->filhos[0]->tipo == NO_INTERPOLACAO && longa->filhos[0]->quantidade_filhos == 1);
    VERIFICAR(longa->filhos[0]->filhos[0]->tipo == NO_NOME);
    VERIFICAR(texto_no(longa->filhos[0]->filhos[0], fonte, "nome"));

    inicio = (size_t)(strstr(fonte, "r'$nome ${nome}'") - fonte);
    bruta = procurar_faixa(sintatico.raiz, NO_STRING, inicio, inicio + strlen("r'$nome ${nome}'"));
    VERIFICAR(bruta && bruta->quantidade_filhos == 1);
    VERIFICAR(bruta->filhos[0]->tipo == NO_LITERAL);
    VERIFICAR(!contem_tipo(bruta, NO_INTERPOLACAO));

    inicio = (size_t)(strstr(fonte, "'${f({'chave': 1})}'") - fonte);
    nested = procurar_faixa(sintatico.raiz, NO_STRING, inicio,
                            inicio + strlen("'${f({'chave': 1})}'"));
    VERIFICAR(nested && nested->quantidade_filhos == 1);
    inter = nested->filhos[0];
    VERIFICAR(inter->tipo == NO_INTERPOLACAO && inter->quantidade_filhos == 1);
    chamada = inter->filhos[0];
    VERIFICAR(chamada->tipo == NO_CHAMADA);
    interno = procurar_faixa(chamada, NO_COLECAO,
                             (size_t)(strstr(fonte, "{'chave': 1}") - fonte),
                             (size_t)(strstr(fonte, "{'chave': 1}") - fonte) + strlen("{'chave': 1}"));
    VERIFICAR(interno && interno->quantidade_filhos == 1);

    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "var x = [... ];\n"
            "var y = (campo: );\n"
            "var z = '${';\n"
            "void ok() {}";
        const char *trecho_lista = "[... ]";
        const char *trecho_registro = "(campo: )";
        const char *trecho_string = "'${";
        size_t inicio_ok = (size_t)(strstr(malformados, "void ok") - malformados);
        const NoSintatico *ok, *colecao, *reg, *string;
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados), &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
        VERIFICAR(sintatico.quantidade_erros >= 2);
        VERIFICAR(sintatico.erros[0].linha == 1);
        VERIFICAR(sintatico.erros[1].linha == 2);
        inicio = (size_t)(strstr(malformados, trecho_lista) - malformados);
        colecao = procurar_faixa(sintatico.raiz, NO_COLECAO, inicio,
                                 inicio + strlen(trecho_lista));
        VERIFICAR(colecao && colecao->recuperado);
        VERIFICAR(contem_tipo(colecao, NO_RECUPERADO));
        inicio = (size_t)(strstr(malformados, trecho_registro) - malformados);
        reg = procurar_faixa(sintatico.raiz, NO_REGISTRO, inicio,
                             inicio + strlen(trecho_registro));
        VERIFICAR(reg && reg->recuperado);
        inicio = (size_t)(strstr(malformados, trecho_string) - malformados);
        string = procurar_faixa(sintatico.raiz, NO_STRING, inicio, inicio + 5);
        VERIFICAR(string && string->recuperado && string->linha == 3);
        ok = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio_ok, strlen(malformados));
        VERIFICAR(ok && !ok->recuperado);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }
}

static void verificar_tipos_em_padroes(void) {
    verificar_expressao("void f() { var r = switch (v) { x as void => x }; }",
                        "x as void", NO_PADRAO, NO_NOME, NO_TIPO, "as");
    verificar_expressao("void f() { var r = switch (v) { x as void Function()? => x }; }",
                        "x as void Function()?", NO_PADRAO, NO_NOME, NO_TIPO, "as");
    verificar_expressao("void f() { var r = switch (v) { T? x => x, (int,int) y => y }; }",
                        "T? x", NO_PADRAO, NO_TIPO, NO_NOME, NULL);
    verificar_expressao("void f() { var r = switch (v) { T? x => x, (int,int) y => y }; }",
                        "(int,int) y", NO_PADRAO, NO_TIPO, NO_NOME, NULL);
    verificar_familia("void f() { var r = switch (v) {"
                      "x? when ok => x, (x,y) when ok => y, C.x when ok => v,"
                      "T when when ok => v, T as => v, T as when ok => v,"
                      "x when when => v }; }", 1, NO_SWITCH);
}

static void verificar_assinaturas_anonimas(void) {
    const char *fonte = "void f() { var g = (@A p.T a, T? b, (int,int) c) => a; }";
    const char *assinatura = strstr(fonte, "(@A");
    const char *tipos[] = {"p.T", "T?", "(int,int)"};
    const NoSintatico *funcao, *lista;
    size_t i;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, (size_t)(assinatura - fonte),
                           (size_t)(strchr(assinatura, ';') - fonte));
    VERIFICAR(funcao && funcao->quantidade_filhos == 2);
    lista = funcao->filhos[0];
    VERIFICAR(lista->tipo == NO_PARAMETRO && lista->quantidade_filhos == 3);
    for (i = 0; i < 3; ++i) {
        const NoSintatico *parametro = lista->filhos[i];
        const NoSintatico *tipo;
        size_t indice_tipo = i == 0 ? 1 : 0;
        VERIFICAR(parametro->tipo == NO_PARAMETRO &&
                  parametro->quantidade_filhos == indice_tipo + 2);
        if (indice_tipo) VERIFICAR(parametro->filhos[0]->tipo == NO_ANOTACAO);
        tipo = parametro->filhos[indice_tipo];
        VERIFICAR(tipo->tipo == NO_TIPO && tipo->fim - tipo->inicio == strlen(tipos[i]));
        VERIFICAR(memcmp(fonte + tipo->inicio, tipos[i], strlen(tipos[i])) == 0);
        VERIFICAR(parametro->filhos[parametro->quantidade_filhos - 1]->tipo == NO_NOME);
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
    verificar_familia("void f() { var g = <@A T extends num>(T x) => x; }",
                      1, NO_FUNCAO);
    verificar("void f() { var g = (required a) => a; }", 0, 1, 1, 1);
    verificar("void f() { var g = ({x: 1}) => x; }", 0, 1, 1, 1);
    verificar("void f() { var g = (var T x) => x; }", 0, 1, 1, 1);
    verificar("void f() { var g = <T extends void>() => x; }", 0, 1, 1, 1);
}

static void verificar_comandos_no_corpo(void) {
    const char *fonte =
        "void f() async* {\n"
        "{ var local = 1; }\n"
        "final [a, b] = pares;\n"
        "if (v case int n when n > 0) f(); else g();\n"
        "for (int i = 0; i < 3; i++) f();\n"
        "await for (var x in xs) continue;\n"
        "while (ok) break;\n"
        "do { f(); } while (ok);\n"
        "switch (v) { case 1: break; outro: case 2 when ok: continue outro; default: ; }\n"
        "try { throw erro; } on Erro catch (e, pilha) { rethrow; } finally { f(); }\n"
        "assert(ok, mensagem);\n"
        "yield 1;\n"
        "yield* xs;\n"
        "return;\n"
        "}\n"
        "void g() { break ausente; continue; rethrow; return 1; }";
    const struct {
        TipoNoSintatico tipo;
        const char *trecho;
    } comandos[] = {
        {NO_BLOCO, "{ var local = 1; }"},
        {NO_VARIAVEL, "final [a, b] = pares;"},
        {NO_IF, "if (v case int n when n > 0) f(); else g();"},
        {NO_FOR, "for (int i = 0; i < 3; i++) f();"},
        {NO_FOR, "await for (var x in xs) continue;"},
        {NO_WHILE, "while (ok) break;"},
        {NO_WHILE, "do { f(); } while (ok);"},
        {NO_SWITCH, "switch (v) { case 1: break; outro: case 2 when ok: continue outro; default: ; }"},
        {NO_TRY, "try { throw erro; } on Erro catch (e, pilha) { rethrow; } finally { f(); }"},
        {NO_COMANDO, "assert(ok, mensagem);"},
        {NO_COMANDO, "yield 1;"},
        {NO_COMANDO, "yield* xs;"},
        {NO_RETORNO, "return;"}
    };
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *funcao, *bloco, *selecao, *tentativa;
    size_t i;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    VERIFICAR(!sintatico.raiz->recuperado && sintatico.raiz->quantidade_filhos == 2);
    funcao = sintatico.raiz->filhos[0];
    VERIFICAR(funcao->tipo == NO_FUNCAO && funcao->quantidade_filhos > 0);
    bloco = funcao->filhos[funcao->quantidade_filhos - 1];
    VERIFICAR(bloco->tipo == NO_BLOCO && bloco->quantidade_filhos ==
              sizeof comandos / sizeof comandos[0]);
    for (i = 0; i < bloco->quantidade_filhos; ++i) {
        const NoSintatico *no = bloco->filhos[i];
        const char *trecho = strstr(fonte, comandos[i].trecho);
        VERIFICAR(trecho && no->tipo == comandos[i].tipo && !no->recuperado);
        VERIFICAR(no->linha == i + 2 && no->inicio == (size_t)(trecho - fonte));
        VERIFICAR(no->fim == no->inicio + strlen(comandos[i].trecho));
    }
    selecao = bloco->filhos[7];
    VERIFICAR(selecao->quantidade_filhos == 4);
    VERIFICAR(selecao->filhos[1]->quantidade_filhos == 2);
    VERIFICAR(selecao->filhos[2]->tipo == NO_CASE);
    VERIFICAR(selecao->filhos[2]->quantidade_filhos == 4);
    VERIFICAR(selecao->filhos[2]->filhos[0]->tipo == NO_NOME);
    tentativa = bloco->filhos[8];
    VERIFICAR(tentativa->quantidade_filhos == 3);
    VERIFICAR(tentativa->filhos[0]->tipo == NO_BLOCO);
    VERIFICAR(tentativa->filhos[1]->tipo == NO_CASE);
    VERIFICAR(tentativa->filhos[2]->tipo == NO_BLOCO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_recuperacao_de_comandos(void) {
    const char *fonte =
        "void f() {\n"
        "var x = ;\n"
        "switch (v) { case 1: ); if (ok) proximo: case 2: break; }\n"
        "if (ok)\n"
        "}\n"
        "void g() {}";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *funcao, *bloco, *selecao, *no;
    const char *ponto = strstr(fonte, ";");
    const char *fecho = strstr(fonte, "}\nvoid g");
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
    VERIFICAR(sintatico.quantidade_erros == 5);
    VERIFICAR(sintatico.erros[0].inicio == (size_t)(ponto - fonte));
    VERIFICAR(sintatico.erros[0].tamanho == 1 && sintatico.erros[0].linha == 2);
    VERIFICAR(strcmp(sintatico.erros[0].esperado, "expressao") == 0);
    VERIFICAR(sintatico.erros[4].inicio == (size_t)(fecho - fonte));
    VERIFICAR(strcmp(sintatico.erros[4].esperado, "comando") == 0);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 2);
    funcao = sintatico.raiz->filhos[0];
    VERIFICAR(funcao->tipo == NO_FUNCAO && funcao->recuperado);
    VERIFICAR(funcao->quantidade_filhos > 0);
    bloco = funcao->filhos[funcao->quantidade_filhos - 1];
    VERIFICAR(bloco->tipo == NO_BLOCO && bloco->recuperado && bloco->quantidade_filhos == 3);
    VERIFICAR(bloco->fim == (size_t)(fecho - fonte) + 1);
    no = bloco->filhos[0];
    VERIFICAR(no->tipo == NO_VARIAVEL && no->recuperado);
    VERIFICAR(contem_tipo(no, NO_RECUPERADO));
    VERIFICAR(no->fim == (size_t)(ponto - fonte) + 1);
    selecao = bloco->filhos[1];
    VERIFICAR(selecao->tipo == NO_SWITCH && selecao->recuperado);
    VERIFICAR(selecao->quantidade_filhos == 3);
    VERIFICAR(selecao->filhos[1]->tipo == NO_CASE && selecao->filhos[1]->recuperado);
    VERIFICAR(selecao->filhos[2]->tipo == NO_CASE && !selecao->filhos[2]->recuperado);
    VERIFICAR(bloco->filhos[2]->tipo == NO_IF && bloco->filhos[2]->recuperado);
    no = sintatico.raiz->filhos[1];
    VERIFICAR(no->tipo == NO_FUNCAO && !no->recuperado && no->linha == 6);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_lacunas_matriz_comandos(void) {
    const char *fonte =
        "void f() async* {\n"
        "alvo: while (ok) { break alvo; continue; }\n"
        "late final int n = 1;\n"
        "const int c = 2;\n"
        "var [a, b] = pares;\n"
        "int local(int x) { return x; }\n"
        "if (v case int n when n > 0) f(); else g();\n"
        "for (int i = 0; i < 3; i++) f();\n"
        "await for (var x in xs) continue;\n"
        "do { f(); } while (ok);\n"
        "switch (v) { case 1 when ok: break; default: ; }\n"
        "try { throw e; } on Erro catch (e, s) { rethrow; } finally { f(); }\n"
        "try {} on E {}\n"
        "try {} catch (e) {}\n"
        "assert(ok, 'm');\n"
        "yield 1;\n"
        "yield* xs;\n"
        "print(1);\n"
        "return;\n"
        "}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *funcao, *bloco, *rotulo, *laco, *condicional, *selecao;
    const NoSintatico *tentativa, *local, *await_for, *assert_cmd, *yield_cmd, *expr;
    size_t inicio;
    const char *trecho;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    funcao = sintatico.raiz->filhos[0];
    VERIFICAR(funcao->tipo == NO_FUNCAO);
    bloco = funcao->filhos[funcao->quantidade_filhos - 1];
    VERIFICAR(bloco->tipo == NO_BLOCO && bloco->quantidade_filhos == 18);

    trecho = "alvo: while (ok) { break alvo; continue; }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    rotulo = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen(trecho));
    VERIFICAR(rotulo && rotulo->quantidade_filhos == 2);
    VERIFICAR(texto_no(rotulo->filhos[0], fonte, "alvo"));
    VERIFICAR(rotulo->filhos[1]->tipo == NO_WHILE);
    VERIFICAR(rotulo->filhos[1]->quantidade_filhos == 2);
    VERIFICAR(rotulo->filhos[1]->filhos[1]->tipo == NO_BLOCO);
    VERIFICAR(rotulo->filhos[1]->filhos[1]->quantidade_filhos == 2);

    trecho = "late final int n = 1;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho)));

    trecho = "const int c = 2;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho)));

    trecho = "var [a, b] = pares;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho)));
    VERIFICAR(contem_tipo(procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio,
                                         inicio + strlen(trecho)), NO_PADRAO));

    trecho = "int local(int x) { return x; }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    local = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(local && local != funcao);
    VERIFICAR(texto_no(local->filhos[1], fonte, "local"));
    VERIFICAR(local->filhos[local->quantidade_filhos - 1]->tipo == NO_BLOCO);
    VERIFICAR(contem_tipo(local, NO_RETORNO));

    trecho = "if (v case int n when n > 0) f(); else g();";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    condicional = procurar_faixa(sintatico.raiz, NO_IF, inicio, inicio + strlen(trecho));
    VERIFICAR(condicional && condicional->quantidade_filhos == 5);
    VERIFICAR(condicional->filhos[0]->tipo == NO_NOME);
    VERIFICAR(condicional->filhos[1]->tipo == NO_PADRAO);
    VERIFICAR(condicional->filhos[2]->tipo == NO_GUARDA);
    VERIFICAR(condicional->filhos[3]->tipo == NO_COMANDO);
    VERIFICAR(condicional->filhos[4]->tipo == NO_COMANDO);
    VERIFICAR(contem_tipo(condicional->filhos[3], NO_CHAMADA));
    VERIFICAR(contem_tipo(condicional->filhos[4], NO_CHAMADA));

    trecho = "for (int i = 0; i < 3; i++) f();";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    laco = procurar_faixa(sintatico.raiz, NO_FOR, inicio, inicio + strlen(trecho));
    VERIFICAR(laco && laco->quantidade_filhos >= 3);
    VERIFICAR(contem_tipo(laco, NO_VARIAVEL));

    trecho = "await for (var x in xs) continue;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    await_for = procurar_faixa(sintatico.raiz, NO_FOR, inicio, inicio + strlen(trecho));
    VERIFICAR(await_for && await_for->operador_fim - await_for->operador_inicio == 5);
    VERIFICAR(memcmp(fonte + await_for->operador_inicio, "await", 5) == 0);
    VERIFICAR(await_for->quantidade_filhos == 3);
    VERIFICAR(await_for->filhos[2]->tipo == NO_COMANDO);

    trecho = "do { f(); } while (ok);";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_WHILE, inicio, inicio + strlen(trecho)));

    trecho = "switch (v) { case 1 when ok: break; default: ; }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    selecao = procurar_faixa(sintatico.raiz, NO_SWITCH, inicio, inicio + strlen(trecho));
    VERIFICAR(selecao && selecao->quantidade_filhos == 3);
    VERIFICAR(selecao->filhos[1]->tipo == NO_CASE);
    VERIFICAR(contem_tipo(selecao->filhos[1], NO_GUARDA));
    VERIFICAR(selecao->filhos[2]->tipo == NO_CASE);

    trecho = "try { throw e; } on Erro catch (e, s) { rethrow; } finally { f(); }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    tentativa = procurar_faixa(sintatico.raiz, NO_TRY, inicio, inicio + strlen(trecho));
    VERIFICAR(tentativa && tentativa->quantidade_filhos == 3);
    VERIFICAR(tentativa->filhos[0]->tipo == NO_BLOCO);
    VERIFICAR(tentativa->filhos[1]->tipo == NO_CASE);
    VERIFICAR(tentativa->filhos[1]->quantidade_filhos >= 3);
    VERIFICAR(tentativa->filhos[2]->tipo == NO_BLOCO);

    trecho = "try {} on E {}";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    tentativa = procurar_faixa(sintatico.raiz, NO_TRY, inicio, inicio + strlen(trecho));
    VERIFICAR(tentativa && tentativa->quantidade_filhos == 2);
    VERIFICAR(tentativa->filhos[1]->tipo == NO_CASE);
    VERIFICAR(tentativa->filhos[1]->filhos[0]->tipo == NO_TIPO);
    VERIFICAR(texto_no(tentativa->filhos[1]->filhos[0]->filhos[0], fonte, "E"));

    trecho = "try {} catch (e) {}";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    tentativa = procurar_faixa(sintatico.raiz, NO_TRY, inicio, inicio + strlen(trecho));
    VERIFICAR(tentativa && tentativa->quantidade_filhos == 2);
    VERIFICAR(tentativa->filhos[1]->tipo == NO_CASE);

    trecho = "assert(ok, 'm');";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    assert_cmd = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen(trecho));
    VERIFICAR(assert_cmd && contem_tipo(assert_cmd, NO_PARAMETRO));

    trecho = "yield 1;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    yield_cmd = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen(trecho));
    VERIFICAR(yield_cmd && yield_cmd->operador_fim - yield_cmd->operador_inicio == 5);
    VERIFICAR(yield_cmd->quantidade_filhos == 1);

    trecho = "yield* xs;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    yield_cmd = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen(trecho));
    VERIFICAR(yield_cmd && yield_cmd->operador_fim - yield_cmd->operador_inicio == 6);

    trecho = "print(1);";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    expr = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen(trecho));
    VERIFICAR(expr && expr->quantidade_filhos == 1 && contem_tipo(expr, NO_CHAMADA));

    trecho = "return;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_RETORNO, inicio, inicio + strlen(trecho)));

    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "void f() {\n"
            "var x = ;\n"
            "do {} while ();\n"
            "try {}\n"
            "assert();\n"
            "return 1;\n"
            "}\n"
            "if (ok) {}\n"
            "void g() {}";
        const NoSintatico *g, *corpo, *ret;
        const char *ret_txt = strstr(malformados, "return 1;");
        const char *g_txt = strstr(malformados, "void g() {}");
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados),
                                  &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.raiz->recuperado);
        VERIFICAR(sintatico.quantidade_erros >= 4);
        corpo = sintatico.raiz->filhos[0]->filhos[
            sintatico.raiz->filhos[0]->quantidade_filhos - 1];
        VERIFICAR(corpo->tipo == NO_BLOCO && corpo->recuperado);
        VERIFICAR(corpo->quantidade_filhos == 5);
        VERIFICAR(corpo->filhos[0]->tipo == NO_VARIAVEL && corpo->filhos[0]->recuperado);
        VERIFICAR(corpo->filhos[1]->tipo == NO_WHILE && corpo->filhos[1]->recuperado);
        VERIFICAR(corpo->filhos[2]->tipo == NO_TRY && corpo->filhos[2]->recuperado);
        VERIFICAR(corpo->filhos[3]->tipo == NO_COMANDO && corpo->filhos[3]->recuperado);
        ret = procurar_faixa(sintatico.raiz, NO_RETORNO, (size_t)(ret_txt - malformados),
                             (size_t)(ret_txt - malformados) + strlen("return 1;"));
        VERIFICAR(ret && !ret->recuperado && ret == corpo->filhos[4]);
        VERIFICAR(contem_tipo(sintatico.raiz, NO_RECUPERADO));
        g = procurar_faixa(sintatico.raiz, NO_FUNCAO, (size_t)(g_txt - malformados),
                           (size_t)(g_txt - malformados) + strlen("void g() {}"));
        VERIFICAR(g && !g->recuperado);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }

    verificar_familia("while (true) {}", 0, NO_RECUPERADO);
    verificar_familia("if (ok) {}", 0, NO_RECUPERADO);
    verificar_familia("void f() { do {} while (); return; }", 0, NO_RETORNO);
    verificar_familia("void f() { try {} }", 0, NO_TRY);
    verificar_familia("void f() { assert(); return; }", 0, NO_RETORNO);
    verificar_familia("void f() { if (ok) else return; }", 0, NO_RETORNO);
}

static void verificar_lacunas_matriz_padroes(void) {
    const char *fonte =
        "void f() {\n"
        "var (x, y) = v;\n"
        "final [a, b, ...var rest] = pares;\n"
        "[x, y] = v;\n"
        "{1: x, ...} = dados;\n"
        "Point(x: a, b) = value;\n"
        "if (v case int n when n > 0) f();\n"
        "for (@m var (p, q) in xs) break;\n"
        "switch (v) {\n"
        "case == 0: break;\n"
        "case [var x] when x > 0: break;\n"
        "case C(:var f): break;\n"
        "default: ;\n"
        "}\n"
        "var r = switch (v) {\n"
        "true => 1,\n"
        "x as T? => x,\n"
        "y? => y,\n"
        "z! => z,\n"
        "> 0 && < 10 => 2,\n"
        "== 1 || == 2 => 4,\n"
        "_ when ok => 3,\n"
        "};\n"
        "return;\n"
        "}\n";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no, *selecao, *guarda, *atribuicao;
    size_t inicio;
    const char *trecho;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);

    trecho = "var (x, y) = v;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(no->filhos[0]->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(texto_no(no->filhos[0]->filhos[0]->filhos[0], fonte, "x"));
    VERIFICAR(texto_no(no->filhos[1], fonte, "v"));

    trecho = "final [a, b, ...var rest] = pares;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(no->filhos[0]->quantidade_filhos == 3);
    VERIFICAR(texto_no(no->filhos[0]->filhos[2]->filhos[0], fonte, "rest"));
    trecho = "var rest";
    inicio = (size_t)(strstr(fonte, "...var rest") - fonte) + 3;
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + strlen(trecho)));

    trecho = "[x, y] = v";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    atribuicao = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, inicio, inicio + strlen(trecho));
    VERIFICAR(atribuicao && atribuicao->quantidade_filhos == 2);
    VERIFICAR(atribuicao->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(atribuicao->filhos[0]->tipo != NO_COLECAO);
    VERIFICAR(atribuicao->operador_fim - atribuicao->operador_inicio == 1);

    trecho = "{1: x, ...} = dados";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    atribuicao = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, inicio, inicio + strlen(trecho));
    VERIFICAR(atribuicao && atribuicao->filhos[0]->tipo == NO_PADRAO);

    trecho = "Point(x: a, b) = value";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    atribuicao = procurar_faixa(sintatico.raiz, NO_ATRIBUICAO, inicio, inicio + strlen(trecho));
    VERIFICAR(atribuicao && atribuicao->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(contem_tipo(atribuicao->filhos[0], NO_TIPO));
    VERIFICAR(texto_no(atribuicao->filhos[0]->filhos[0]->filhos[0], fonte, "Point"));

    trecho = "if (v case int n when n > 0) f();";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_IF, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 4);
    VERIFICAR(no->filhos[1]->tipo == NO_PADRAO);
    VERIFICAR(no->filhos[2]->tipo == NO_GUARDA);
    VERIFICAR(no->filhos[2]->operador_fim - no->filhos[2]->operador_inicio == 4);
    VERIFICAR(memcmp(fonte + no->filhos[2]->operador_inicio, "when", 4) == 0);
    VERIFICAR(no->filhos[2]->quantidade_filhos == 1);
    VERIFICAR(no->filhos[2]->filhos[0]->tipo == NO_OPERACAO);

    trecho = "for (@m var (p, q) in xs) break;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_FOR, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->tipo == NO_VARIAVEL);
    VERIFICAR(contem_tipo(no->filhos[0], NO_ANOTACAO));
    VERIFICAR(contem_tipo(no->filhos[0], NO_PADRAO));

    trecho = "switch (v) {\n"
             "case == 0: break;\n"
             "case [var x] when x > 0: break;\n"
             "case C(:var f): break;\n"
             "default: ;\n"
             "}";
    inicio = (size_t)(strstr(fonte, "switch (v) {") - fonte);
    selecao = procurar_faixa(sintatico.raiz, NO_SWITCH, inicio, inicio + strlen(trecho));
    VERIFICAR(selecao && selecao->quantidade_filhos == 5);
    VERIFICAR(selecao->filhos[1]->tipo == NO_CASE);
    VERIFICAR(selecao->filhos[1]->filhos[0]->tipo == NO_PADRAO);
    VERIFICAR(selecao->filhos[1]->filhos[0]->operador_fim -
              selecao->filhos[1]->filhos[0]->operador_inicio == 2);
    VERIFICAR(selecao->filhos[2]->tipo == NO_CASE);
    VERIFICAR(contem_tipo(selecao->filhos[2], NO_GUARDA));
    VERIFICAR(selecao->filhos[3]->tipo == NO_CASE);
    VERIFICAR(contem_tipo(selecao->filhos[3], NO_PADRAO));
    VERIFICAR(selecao->filhos[4]->tipo == NO_CASE);

    trecho = "x as T?";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->operador_fim - no->operador_inicio == 2);
    VERIFICAR(memcmp(fonte + no->operador_inicio, "as", 2) == 0);
    VERIFICAR(no->filhos[0]->tipo == NO_NOME && no->filhos[1]->tipo == NO_TIPO);

    trecho = "y?";
    inicio = (size_t)(strstr(fonte, "y? => y") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + 2);
    VERIFICAR(no && no->operador_fim - no->operador_inicio == 1);
    VERIFICAR(fonte[no->operador_inicio] == '?');

    trecho = "z!";
    inicio = (size_t)(strstr(fonte, "z! => z") - fonte);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + 2);
    VERIFICAR(no && no->operador_fim - no->operador_inicio == 1);
    VERIFICAR(fonte[no->operador_inicio] == '!');

    trecho = "> 0 && < 10";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->operador_fim - no->operador_inicio == 2);
    VERIFICAR(memcmp(fonte + no->operador_inicio, "&&", 2) == 0);
    VERIFICAR(no->filhos[0]->tipo == NO_PADRAO && no->filhos[1]->tipo == NO_PADRAO);

    trecho = "== 1 || == 2";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_PADRAO, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->operador_fim - no->operador_inicio == 2);
    VERIFICAR(memcmp(fonte + no->operador_inicio, "||", 2) == 0);
    VERIFICAR(no->filhos[0]->tipo == NO_PADRAO && no->filhos[1]->tipo == NO_PADRAO);

    trecho = "var r = switch (v) {\n"
             "true => 1,\n"
             "x as T? => x,\n"
             "y? => y,\n"
             "z! => z,\n"
             "> 0 && < 10 => 2,\n"
             "== 1 || == 2 => 4,\n"
             "_ when ok => 3,\n"
             "};";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->filhos[1]->tipo == NO_SWITCH);
    VERIFICAR(no->filhos[1]->quantidade_filhos == 8);

    trecho = "_ when ok => 3";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    no = procurar_faixa(sintatico.raiz, NO_CASE, inicio, inicio + strlen(trecho));
    VERIFICAR(no && no->quantidade_filhos == 3);
    VERIFICAR(no->filhos[0]->tipo == NO_PADRAO);
    guarda = no->filhos[1];
    VERIFICAR(guarda->tipo == NO_GUARDA);
    VERIFICAR(guarda->operador_fim - guarda->operador_inicio == 4);
    VERIFICAR(texto_no(guarda->filhos[0], fonte, "ok"));
    VERIFICAR(texto_no(no->filhos[2], fonte, "3"));

    trecho = "return;";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    VERIFICAR(procurar_faixa(sintatico.raiz, NO_RETORNO, inicio, inicio + strlen(trecho)));

    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "void f() {\n"
            "switch (v) {\n"
            "case [var x] when : break;\n"
            "case 2: break;\n"
            "default: ;\n"
            "}\n"
            "var y = switch (v) {\n"
            "_ 1,\n"
            "_ when ok => g()\n"
            "};\n"
            "[a, b] += v;\n"
            "return;\n"
            "}\n";
        const char *caso_ok = strstr(malformados, "case 2: break;");
        const char *braço_ok = strstr(malformados, "_ when ok => g()");
        const char *ret_txt = strstr(malformados, "return;");
        const NoSintatico *caso, *braço, *ret;
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados),
                                  &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.quantidade_erros >= 3);
        VERIFICAR(sintatico.raiz->recuperado);
        caso = procurar_faixa(sintatico.raiz, NO_CASE,
                              (size_t)(caso_ok - malformados),
                              (size_t)(caso_ok - malformados) + strlen("case 2: break;"));
        VERIFICAR(caso && !caso->recuperado);
        VERIFICAR(caso->filhos[0]->tipo == NO_PADRAO);
        braço = procurar_faixa(sintatico.raiz, NO_CASE,
                               (size_t)(braço_ok - malformados),
                               (size_t)(braço_ok - malformados) + strlen("_ when ok => g()"));
        VERIFICAR(braço && !braço->recuperado);
        VERIFICAR(contem_tipo(braço, NO_GUARDA));
        VERIFICAR(contem_tipo(braço, NO_CHAMADA));
        ret = procurar_faixa(sintatico.raiz, NO_RETORNO,
                             (size_t)(ret_txt - malformados),
                             (size_t)(ret_txt - malformados) + strlen("return;"));
        VERIFICAR(ret && !ret->recuperado);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }

    verificar_familia("void f() { var (x, y) = v; [x, y] = v; if (v case C(:var x)) f(); }",
                      1, NO_PADRAO);
    verificar_familia("void f() { [x, y] += v; }", 0, NO_COMANDO);
    verificar_familia("void f() { switch (v) { case [var x] when : break; } }",
                      0, NO_GUARDA);
    verificar_familia("void f() { var (a &&) = v; return; }", 0, NO_RETORNO);
    verificar_familia("void f() { for (var x = y in xs) {} return; }", 0, NO_RETORNO);
}

static void verificar_contextos_de_padroes(void) {
    verificar_familia("var [x] = value;", 0, NO_PADRAO);
    verificar_familia("void f() { late final [x] = value; }", 0, NO_PADRAO);
    verificar_familia("void f() { var [x]? = value; }", 0, NO_PADRAO);
    verificar_familia("void f() { var (int,int) y = v; }", 0, NO_PADRAO);
    verificar_familia("void f() { final (int,int) y = v; }", 1, NO_VARIAVEL);
    verificar_familia("void f() { for (var Function() when in v) {} }", 0, NO_FOR);
    verificar_familia("void f() { for (final Function() when in v) {} }", 1, NO_FOR);
    verificar_familia("void f() { [x]! = value; }", 0, NO_COMANDO);
    verificar_familia("void f() { ({0: x} = value); }", 1, NO_ATRIBUICAO);
    verificar_familia("void f() { {0: x} = value; }", 1, NO_ATRIBUICAO);
    verificar_familia("void f() { var x = switch (v) { p.Function(:x) => x }; }",
                      1, NO_PADRAO);
    verificar_familia("void f() { var x = switch (v) {"
                      "T when when (x) => x => y, == (throw a) => y,"
                      "T when as U => y, T when ! => y }; }", 1, NO_GUARDA);
    verificar_familia("void f() { var x = switch (v) { == (a) => a => y }; }",
                      0, NO_SWITCH);
    verificar_familia("void f() { if (v case final Function() when when(x)) {} }",
                      1, NO_GUARDA);
    verificar_familia("void f() { if (v case [T when as U]) {} }", 1, NO_PADRAO);
    verificar_familia("void f() { switch (v) { case x when when: break; } }",
                      1, NO_GUARDA);
    verificar_familia("void f() { var x = switch (v) { _ when when: 1, _ => g() }; }",
                      0, NO_CHAMADA);
    verificar_familia("void f() { var x = switch (v) { _ 1, _ => g() }; }",
                      0, NO_CHAMADA);
    verificar_familia("void f() { var x = switch (v) { _ 1 ( }; g(); }",
                      0, NO_CHAMADA);
    verificar_familia("void f() { switch (v) { case case _: g(); } }",
                      0, NO_CHAMADA);
}

static void verificar_lacunas_matriz_funcoes(void) {
    const char *fonte =
        "class async {}\n"
        "void sync(async x) {}\n"
        "void f() async {\n"
        "  var g = () { var await = 1; var yield = await; };\n"
        "  await g();\n"
        "  await for (var x in xs) yield x;\n"
        "}\n"
        "void fluxo() async /* marcador */ * { yield /* delega */ * xs; }\n"
        "void lista() sync* { var g = () async => await h(); yield 1; }\n"
        "void comum() { yield !g(); yield -1; var l = [await for (x in xs) x]; }\n"
        "void nomes() { yield dado = 1; yield() sync* { yield 3; } }\n";
    const struct {
        TipoNoSintatico tipo;
        const char *trecho;
        const char *operador;
        size_t linha;
    } casos[] = {
        {NO_MODIFICADOR_FUNCAO, "async", NULL, 3},
        {NO_OPERACAO, "await g()", "await", 5},
        {NO_FOR, "await for (var x in xs) yield x;", "await", 6},
        {NO_COMANDO, "yield x;", "yield", 6},
        {NO_MODIFICADOR_FUNCAO, "async /* marcador */ *", NULL, 8},
        {NO_COMANDO, "yield /* delega */ * xs;", "yield /* delega */ *", 8},
        {NO_MODIFICADOR_FUNCAO, "sync*", NULL, 9},
        {NO_MODIFICADOR_FUNCAO, "async", NULL, 9},
        {NO_OPERACAO, "await h()", "await", 9},
        {NO_COMANDO, "yield !g();", "yield", 10},
        {NO_COMANDO, "yield -1;", "yield", 10},
        {NO_FOR, "await for (x in xs) x", "await", 10},
        {NO_VARIAVEL, "yield dado = 1;", NULL, 11},
        {NO_FUNCAO, "yield() sync* { yield 3; }", NULL, 11},
    };
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *funcao, *modificador, *corpo, *await_op, *yield_cmd, *classe;
    const NoSintatico *parametro, *lambda, *posterior, *bloco, *print_cmd, *ret;
    size_t i, inicio;
    const char *trecho;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    VERIFICAR(contar_tipo(sintatico.raiz, NO_MODIFICADOR_FUNCAO) == 5);
    for (i = 0; i < sizeof(casos) / sizeof(casos[0]); ++i) {
        const char *linha = fonte;
        for (size_t j = 1; j < casos[i].linha; ++j) linha = strchr(linha, '\n') + 1;
        trecho = strstr(linha, casos[i].trecho);
        VERIFICAR(trecho);
        inicio = (size_t)(trecho - fonte);
        const NoSintatico *no = procurar_faixa(sintatico.raiz, casos[i].tipo, inicio,
                                              inicio + strlen(casos[i].trecho));
        VERIFICAR(no && no->linha == casos[i].linha && !no->recuperado);
        if (casos[i].operador) {
            VERIFICAR(no->operador_inicio == inicio);
            VERIFICAR(no->operador_fim == inicio + strlen(casos[i].operador));
        }
    }

    trecho = "class async {}";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    classe = procurar_faixa(sintatico.raiz, NO_CLASSE, inicio, inicio + strlen(trecho));
    VERIFICAR(classe && classe->quantidade_filhos == 1);
    VERIFICAR(texto_no(classe->filhos[0], fonte, "async"));

    trecho = "void sync(async x) {}";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(funcao && texto_no(funcao->filhos[1], fonte, "sync"));
    parametro = funcao->filhos[2];
    VERIFICAR(parametro && parametro->tipo == NO_PARAMETRO);
    VERIFICAR(contem_tipo(parametro, NO_TIPO));
    VERIFICAR(texto_no(parametro->filhos[0]->filhos[0], fonte, "async"));

    trecho = "void f() async {\n"
             "  var g = () { var await = 1; var yield = await; };\n"
             "  await g();\n"
             "  await for (var x in xs) yield x;\n"
             "}";
    inicio = (size_t)(strstr(fonte, "void f() async {") - fonte);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(funcao && funcao->quantidade_filhos >= 4);
    modificador = funcao->filhos[funcao->quantidade_filhos - 2];
    corpo = funcao->filhos[funcao->quantidade_filhos - 1];
    VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO);
    VERIFICAR(modificador->quantidade_filhos == 0);
    VERIFICAR(texto_no(modificador, fonte, "async"));
    VERIFICAR(corpo->tipo == NO_BLOCO);

    trecho = "await g()";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    await_op = procurar_faixa(sintatico.raiz, NO_OPERACAO, inicio, inicio + strlen(trecho));
    VERIFICAR(await_op && await_op->quantidade_filhos == 1);
    VERIFICAR(await_op->filhos[0]->tipo == NO_CHAMADA);
    VERIFICAR(await_op->operador_fim - await_op->operador_inicio == 5);

    trecho = "yield x;";
    inicio = (size_t)(strstr(fonte, "await for (var x in xs) yield x;") - fonte);
    inicio = (size_t)(strstr(fonte + inicio, "yield x;") - fonte);
    yield_cmd = procurar_faixa(sintatico.raiz, NO_COMANDO, inicio, inicio + strlen("yield x;"));
    VERIFICAR(yield_cmd && yield_cmd->quantidade_filhos == 1);
    VERIFICAR(texto_no(yield_cmd->filhos[0], fonte, "x"));
    VERIFICAR(yield_cmd->operador_fim - yield_cmd->operador_inicio == 5);

    trecho = "void fluxo() async /* marcador */ * { yield /* delega */ * xs; }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(funcao);
    modificador = funcao->filhos[funcao->quantidade_filhos - 2];
    VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO);
    VERIFICAR(texto_no(modificador, fonte, "async /* marcador */ *"));
    VERIFICAR(modificador->quantidade_filhos == 0);

    trecho = "() async => await h()";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    lambda = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(lambda && lambda->quantidade_filhos >= 3);
    modificador = lambda->filhos[lambda->quantidade_filhos - 2];
    corpo = lambda->filhos[lambda->quantidade_filhos - 1];
    VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO);
    VERIFICAR(texto_no(modificador, fonte, "async"));
    VERIFICAR(corpo->tipo == NO_OPERACAO);
    VERIFICAR(corpo->operador_fim - corpo->operador_inicio == 5);
    VERIFICAR(memcmp(fonte + corpo->operador_inicio, "await", 5) == 0);

    trecho = "yield() sync* { yield 3; }";
    inicio = (size_t)(strstr(fonte, trecho) - fonte);
    funcao = procurar_faixa(sintatico.raiz, NO_FUNCAO, inicio, inicio + strlen(trecho));
    VERIFICAR(funcao);
    modificador = funcao->filhos[funcao->quantidade_filhos - 2];
    VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO);
    VERIFICAR(texto_no(modificador, fonte, "sync*"));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "void f() async;\nvoid g() sync* => 1;\nvoid h() sync { }\n"
            "void ok() { var await = 1; yield = 2; }";
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 3);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 4);
    VERIFICAR(sintatico.raiz->filhos[0]->recuperado);
    VERIFICAR(sintatico.raiz->filhos[1]->recuperado);
    VERIFICAR(sintatico.raiz->filhos[2]->recuperado);
    modificador = sintatico.raiz->filhos[2]->filhos[
        sintatico.raiz->filhos[2]->quantidade_filhos - 2];
    VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO && modificador->recuperado);
    posterior = sintatico.raiz->filhos[3];
    VERIFICAR(posterior->tipo == NO_FUNCAO && posterior->linha == 4);
    VERIFICAR(!posterior->recuperado && posterior->fim == strlen(fonte));
    VERIFICAR(contem_tipo(posterior, NO_VARIAVEL));
    VERIFICAR(contem_tipo(posterior, NO_ATRIBUICAO));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    {
        const char *malformados =
            "void f() async* {\n"
            "yield;\n"
            "print(1);\n"
            "return;\n"
            "}\n";
        const char *print_txt = strstr(malformados, "print(1);");
        const char *ret_txt = strstr(malformados, "return;");
        VERIFICAR(analisar_lexico((const unsigned char *)malformados, strlen(malformados),
                                  &lexico));
        VERIFICAR(analisar_sintatico((const unsigned char *)malformados, strlen(malformados),
                                    &lexico, &sintatico));
        VERIFICAR(!sintatico.valido && sintatico.quantidade_erros >= 1);
        VERIFICAR(sintatico.raiz->recuperado);
        funcao = sintatico.raiz->filhos[0];
        VERIFICAR(funcao->tipo == NO_FUNCAO && funcao->recuperado);
        modificador = funcao->filhos[funcao->quantidade_filhos - 2];
        bloco = funcao->filhos[funcao->quantidade_filhos - 1];
        VERIFICAR(modificador->tipo == NO_MODIFICADOR_FUNCAO && !modificador->recuperado);
        VERIFICAR(bloco->tipo == NO_BLOCO && bloco->recuperado);
        VERIFICAR(bloco->quantidade_filhos == 3);
        VERIFICAR(bloco->filhos[0]->tipo == NO_COMANDO && bloco->filhos[0]->recuperado);
        print_cmd = procurar_faixa(sintatico.raiz, NO_COMANDO,
                                   (size_t)(print_txt - malformados),
                                   (size_t)(print_txt - malformados) + strlen("print(1);"));
        VERIFICAR(print_cmd && !print_cmd->recuperado);
        VERIFICAR(contem_tipo(print_cmd, NO_CHAMADA));
        ret = procurar_faixa(sintatico.raiz, NO_RETORNO,
                             (size_t)(ret_txt - malformados),
                             (size_t)(ret_txt - malformados) + strlen("return;"));
        VERIFICAR(ret && !ret->recuperado);
        liberar_resultado_sintatico(&sintatico);
        liberar_resultado_lexico(&lexico);
    }

    verificar_familia("void f() sync { } void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f() async* => 1; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f() { var x = () sync { }; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () async* => 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () sync* { yield 1; }; }", 1, NO_FUNCAO);
    verificar_familia("void f() async => await g();", 1, NO_MODIFICADOR_FUNCAO);
}

static void verificar_faixas_unidade(const NoSintatico *no, const char *fonte,
                                    int valido) {
    size_t i, linha = 1;
    VERIFICAR(no->inicio <= no->fim && no->fim <= strlen(fonte));
    VERIFICAR(!valido || !no->recuperado);
    for (i = 0; i < no->inicio; ++i)
        if (fonte[i] == '\n') ++linha;
    VERIFICAR(no->linha == linha);
    if (no->operador_inicio || no->operador_fim) {
        VERIFICAR(no->inicio <= no->operador_inicio);
        VERIFICAR(no->operador_inicio < no->operador_fim);
        VERIFICAR(no->operador_fim <= no->fim);
    }
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        VERIFICAR(no->inicio <= filho->inicio && filho->fim <= no->fim);
        verificar_faixas_unidade(filho, fonte, valido);
    }
}

static void verificar_trecho(const NoSintatico *raiz, const char *fonte,
                            TipoNoSintatico tipo, const char *trecho) {
    const char *inicio = strstr(fonte, trecho);
    const NoSintatico *no;
    VERIFICAR(inicio);
    no = procurar_faixa(raiz, tipo, (size_t)(inicio - fonte),
                        (size_t)(inicio - fonte) + strlen(trecho));
    VERIFICAR(no && !no->recuperado);
}

static void verificar_unidade_combinada(const char *caminho, int valido) {
    char fonte[2048];
    FILE *arquivo = fopen(caminho, "rb");
    size_t tamanho;
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    VERIFICAR(arquivo);
    tamanho = fread(fonte, 1, sizeof(fonte) - 1, arquivo);
    VERIFICAR(feof(arquivo) && !ferror(arquivo));
    fclose(arquivo);
    fonte[tamanho] = 0;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, tamanho, &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, tamanho, &lexico, &sintatico));
    VERIFICAR(sintatico.valido == valido && sintatico.raiz->recuperado == !valido);
    VERIFICAR(sintatico.raiz->tipo == NO_UNIDADE);
    VERIFICAR(sintatico.raiz->inicio == 0 && sintatico.raiz->fim == tamanho);
    verificar_faixas_unidade(sintatico.raiz, fonte, valido);
    verificar_trecho(sintatico.raiz, fonte, NO_TIPO, "(Missing, {Other label})");
    if (valido) {
        VERIFICAR(lexico.quantidade_erros == 0 && sintatico.quantidade_erros == 0);
        VERIFICAR(contar_tipo(sintatico.raiz, NO_DIRETIVA) == 4);
        VERIFICAR(contar_tipo(sintatico.raiz, NO_EXTENSAO_TIPO) == 1);
        VERIFICAR(contar_tipo(sintatico.raiz, NO_CONSTRUTOR) == 1);
        VERIFICAR(contar_tipo(sintatico.raiz, NO_COLECAO) == 2);
        VERIFICAR(contar_tipo(sintatico.raiz, NO_SWITCH) == 1);
        verificar_trecho(sintatico.raiz, fonte, NO_INTERPOLACAO, "${x.method<Other>(y)}");
        verificar_trecho(sintatico.raiz, fonte, NO_OPERACAO, "await prefix.load(mapped)");
        verificar_trecho(sintatico.raiz, fonte, NO_TIPO, "Map<Missing, List<Other>>");
        verificar_trecho(sintatico.raiz, fonte, NO_OPERACAO, "incompatible >> count");
    } else {
        const NoSintatico *numero;
        size_t inicio;
        VERIFICAR(lexico.quantidade_erros == 2);
        VERIFICAR(strcmp(lexico.erros[0].codigo, "NUMERO_INVALIDO") == 0);
        VERIFICAR(lexico.erros[0].linha == 6 && lexico.erros[0].tamanho == 3);
        VERIFICAR(sintatico.quantidade_erros == 1 && sintatico.erros[0].linha == 8);
        inicio = lexico.erros[0].inicio;
        numero = procurar_faixa(sintatico.raiz, NO_RECUPERADO, inicio, inicio + 3);
        VERIFICAR(numero && numero->recuperado);
        inicio = lexico.erros[1].inicio;
        numero = procurar_faixa(sintatico.raiz, NO_RECUPERADO, inicio, inicio + 2);
        VERIFICAR(numero && numero->recuperado);
        VERIFICAR(sintatico.raiz->quantidade_filhos == 5);
        VERIFICAR(sintatico.raiz->filhos[3]->tipo == NO_FUNCAO);
        VERIFICAR(sintatico.raiz->filhos[3]->recuperado);
        verificar_trecho(sintatico.raiz, fonte, NO_GUARDA, "when x is Missing");
        verificar_trecho(sintatico.raiz, fonte, NO_INTERPOLACAO, "${await unknown()}");
        verificar_trecho(sintatico.raiz, fonte, NO_RETORNO, "return result;");
        verificar_trecho(sintatico.raiz, fonte, NO_FUNCAO, "void preserved() {}");
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_campo_covariante(void) {
    const char *fonte = "class C { covariant int x; covariant late int y = 1; int z; }";
    const char *campo = strstr(fonte, "covariant late int y = 1;");
    const char *seguinte = strstr(fonte, "int z;");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    VERIFICAR(sintatico.raiz->recuperado);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(campo - fonte),
                        (size_t)(campo - fonte) + strlen("covariant late int y = 1;"));
    VERIFICAR(no && no->recuperado);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(seguinte - fonte),
                        (size_t)(seguinte - fonte) + strlen("int z;"));
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "class C { covariant int x; covariant late var y; covariant late final int z; }";
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    {
        const char *campos[] = {
            "covariant int x;", "covariant late var y;", "covariant late final int z;"
        };
        size_t i;
        for (i = 0; i < 3; ++i) {
            const char *trecho = strstr(fonte, campos[i]);
            no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(trecho - fonte),
                                (size_t)(trecho - fonte) + strlen(campos[i]));
            VERIFICAR(no && !no->recuperado && no->quantidade_filhos >= 1);
            VERIFICAR(no->filhos[no->quantidade_filhos - 1]->tipo == NO_NOME);
        }
    }
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "class C { covariant int x = 1; int z; }";
    campo = strstr(fonte, "covariant int x = 1;");
    seguinte = strstr(fonte, "int z;");
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(campo - fonte),
                        (size_t)(campo - fonte) + strlen("covariant int x = 1;"));
    VERIFICAR(no && no->recuperado);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(seguinte - fonte),
                        (size_t)(seguinte - fonte) + strlen("int z;"));
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_anotacao_de_diretiva(void) {
    const char *fonte = "@p.B<T>.named(1) library a.b;";
    const char *anotacao = "@p.B<T>.named(1)";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no, *marca;
    const char *seguinte;

    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.quantidade_erros == 0);
    VERIFICAR(sintatico.raiz->quantidade_filhos == 1);
    no = sintatico.raiz->filhos[0];
    VERIFICAR(no->tipo == NO_DIRETIVA && !no->recuperado);
    marca = no->filhos[0];
    VERIFICAR(marca->tipo == NO_ANOTACAO && !marca->recuperado);
    VERIFICAR(marca->inicio == 0 && marca->fim == strlen(anotacao));
    VERIFICAR(marca->quantidade_filhos == 5);
    VERIFICAR(marca->filhos[2]->tipo == NO_TIPO);
    VERIFICAR(marca->filhos[2]->inicio == (size_t)(strstr(fonte, "<T>") - fonte));
    VERIFICAR(marca->filhos[2]->fim == marca->filhos[2]->inicio + 3);
    VERIFICAR(marca->filhos[4]->tipo == NO_PARAMETRO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "@C.new() library l;";
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.raiz->filhos[0]->tipo == NO_DIRETIVA);
    marca = sintatico.raiz->filhos[0]->filhos[0];
    VERIFICAR(marca->tipo == NO_ANOTACAO && marca->fim == strlen("@C.new()"));
    VERIFICAR(marca->quantidade_filhos == 3 && marca->filhos[1]->tipo == NO_NOME);
    VERIFICAR(marca->filhos[1]->inicio == (size_t)(strstr(fonte, "new") - fonte));
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);

    fonte = "@p.B<T> library a; void ok() {}";
    seguinte = strstr(fonte, "void ok() {}");
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    no = procurar_faixa(sintatico.raiz, NO_FUNCAO, (size_t)(seguinte - fonte),
                        (size_t)(seguinte - fonte) + strlen("void ok() {}"));
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_campo_abstrato_recuperado(void) {
    const char *fonte = "class C { abstract int x = 1; int z; }";
    const char *campo = strstr(fonte, "abstract int x = 1;");
    const char *seguinte = strstr(fonte, "int z;");
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(!sintatico.valido && sintatico.quantidade_erros == 1);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(campo - fonte),
                        (size_t)(campo - fonte) + strlen("abstract int x = 1;"));
    VERIFICAR(no && no->recuperado);
    no = procurar_faixa(sintatico.raiz, NO_VARIAVEL, (size_t)(seguinte - fonte),
                        (size_t)(seguinte - fonte) + strlen("int z;"));
    VERIFICAR(no && !no->recuperado);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_this_e_tearoff(void) {
    const char *fonte = "void f() { var x = this; var y = C.new; var z = new C.new(); }";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido);
    no = procurar_faixa(sintatico.raiz, NO_NOME, (size_t)(strstr(fonte, "this") - fonte),
                        (size_t)(strstr(fonte, "this") - fonte) + 4);
    VERIFICAR(no && !no->recuperado);
    no = procurar_faixa(sintatico.raiz, NO_ACESSO, (size_t)(strstr(fonte, "C.new") - fonte),
                        (size_t)(strstr(fonte, "C.new") - fonte) + 5);
    VERIFICAR(no && no->quantidade_filhos == 2 && no->filhos[1]->tipo == NO_NOME);
    no = procurar_faixa(sintatico.raiz, NO_CHAMADA,
                        (size_t)(strstr(fonte, "new C.new()") - fonte),
                        (size_t)(strstr(fonte, "new C.new()") - fonte) +
                        strlen("new C.new()"));
    VERIFICAR(no && no->quantidade_filhos == 2);
    VERIFICAR(no->filhos[0]->tipo == NO_TIPO && no->filhos[1]->tipo == NO_PARAMETRO);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
}

static void verificar_import_deferred(void) {
    const char *fonte = "import 'a.dart' deferred as p show A hide B;";
    ResultadoLexico lexico;
    ResultadoSintatico sintatico;
    const NoSintatico *no;
    VERIFICAR(analisar_lexico((const unsigned char *)fonte, strlen(fonte), &lexico));
    VERIFICAR(analisar_sintatico((const unsigned char *)fonte, strlen(fonte),
                                &lexico, &sintatico));
    VERIFICAR(sintatico.valido && sintatico.raiz->quantidade_filhos == 1);
    no = sintatico.raiz->filhos[0];
    VERIFICAR(no->tipo == NO_DIRETIVA && !no->recuperado);
    VERIFICAR(no->inicio == 0 && no->fim == strlen(fonte));
    VERIFICAR(no->quantidade_filhos >= 3);
    liberar_resultado_sintatico(&sintatico);
    liberar_resultado_lexico(&lexico);
    verificar_familia("import 'a.dart' deferred; void ok() {}", 0, NO_FUNCAO);
}

static void verificar_coberturas_restantes(void) {
    verificar_campo_abstrato_recuperado();
    verificar_this_e_tearoff();
    verificar_import_deferred();
    verificar_familia(
        "class C { abstract final int x; static const int n = 1; static late var q; }",
        1, NO_VARIAVEL);
    verificar_familia("part of 'a.dart'; export 'b.dart'; void f() {}", 1, NO_DIRETIVA);
    verificar_familia("typedef int F(int x); typedef G(int x);", 1, NO_TYPEDEF);
    verificar_familia(
        "typedef F = void Function(int, [String]); typedef G = void Function({required int x});",
        1, NO_TIPO);
    verificar_familia("typedef J = void Function(int, [String], {int x});", 0, NO_TYPEDEF);
    verificar_familia("void f() { var x = [?a]; var y = {?k: v}; assert(true, 'm',); }",
                      1, NO_COLECAO);
    verificar_familia("void f() async { var x = await e; ++a; a++; }", 1, NO_OPERACAO);
    verificar_familia("void f() { var x = ++1; return; }", 0, NO_RETORNO);
    verificar_familia("extension on List<int> {} class C { int operator ~() => 0; }",
                      1, NO_OPERADOR);
    verificar_familia(
        "base mixin class M {} sealed class S {} class C = B with M implements I;",
        1, NO_APLICACAO_MIXIN);
    verificar_familia("class C = B;", 0, NO_APLICACAO_MIXIN);
    verificar_familia(
        "void f() { switch (v) { case true: case const [1]: case -1: break; } "
        "[a, ...var b] = v; }",
        1, NO_PADRAO);
    verificar_familia("void f() { a >>>= b; var x = a >>> c; }", 1, NO_ATRIBUICAO);
    verificar_familia("void f() { a: while (true) { break a; continue a; } }", 1, NO_WHILE);
    verificar_familia("void f() { assert(a, b, c); return; }", 0, NO_RETORNO);
}

int main(int argc, char **argv) {
    VERIFICAR(argc == 1 || argc == 3);
    if (argc == 3) {
        verificar_unidade_combinada(argv[1], 1);
        verificar_unidade_combinada(argv[2], 0);
    }
    verificar_campo_covariante();
    verificar_anotacao_de_diretiva();
    verificar_coberturas_restantes();
    verificar_lacunas_matriz_funcoes();
    verificar_familia("void f() { late<T extends Unknown>() {} late(); late = x; late (A, B) par; }",
                      1, NO_ATRIBUICAO);
    verificar_familia("void f() { late const x = 0; return; }", 0, NO_RETORNO);
    verificar_dynamic_local();
    verificar_familia("void f() { switch (v) { _ => 1 }; switch (v) { label: case _: break; } }",
                      1, NO_CASE);
    verificar_familia("void f() { switch (v) { _ => , }; return; }", 0, NO_RETORNO);
    verificar_familia("void f() { switch (v) {} ?? x; switch (v) {}.m(); }", 1, NO_OPERACAO);
    verificar_familia("void f() { switch (v) {} ?? ; return; }", 0, NO_RETORNO);
    verificar_familia("void f() { switch (v) {} as(1); switch (v) {} as = x; }",
                      1, NO_ATRIBUICAO);
    verificar_familia("void f() { switch (v) {} <T>[]; switch (v) {} <T>{}; }",
                      1, NO_COLECAO);
    verificar_familia("void f() { switch (v) {} !.p; switch (v) {} [i] += x; }",
                      1, NO_ATRIBUICAO);
    verificar_familia("void f() { const C(); const [1]; const int x = 1; }", 1, NO_COLECAO);
    verificar_familia("void f() { const [1; return; }", 0, NO_RETORNO);
    verificar_familia("void f() { for (const C();;) {} for (late (A, B) par;;) {} }",
                      1, NO_FOR);
    verificar_familia("void f() { for (const C() =) {} }", 0, NO_FOR);
    verificar_contextos_de_padroes();
    verificar_lacunas_matriz_padroes();
    verificar_comandos_no_corpo();
    verificar_recuperacao_de_comandos();
    verificar_lacunas_matriz_comandos();
    verificar("void f() { try {} return; }", 0, 1, 1, 1);
    verificar("void f() { try {} finally return; }", 0, 1, 1, 1);
    verificar("void f() { try {} catch (e) return; }", 0, 1, 1, 1);
    verificar("void f() { try {} finally {} }", 1, 0, 1, 0);
    verificar("void f() { try {} on void {} }", 0, 1, 1, 1);
    verificar("void f() { try {} on void Function() {} }", 1, 0, 1, 0);
    verificar("void f() { switch (v) { default: break; default: break; } }",
              0, 1, 1, 1);
    verificar("void f() { rethrow rotulo; }", 0, 1, 1, 1);
    verificar("void f() { assert(); return; }", 0, 1, 1, 1);
    verificar_familia("void f() { assert(a, b, c); return; }", 0, NO_RETORNO);
    verificar_familia("void f() { if (ok) else return; }", 0, NO_RETORNO);
    verificar_familia("obj.f(); void g() {}", 0, NO_RECUPERADO);
    verificar_tipos_em_padroes();
    verificar_assinaturas_anonimas();
    verificar_estrutura_for_em_colecao();
    verificar_formas_de_colecao();
    verificar_recuperacao_elementos_colecao();
    verificar_lacunas_matriz_colecoes();
    verificar_operadores_maior_separados();
    verificar_expressao("void f() { var x = a is T? Function() Function(); }",
                       "a is T? Function() Function()", NO_OPERACAO, NO_NOME, NO_TIPO, "is");
    verificar_familia("void f() { var x = a is T? ..method(); }", 1, NO_CASCATA);
    verificar_expressao("void f() { var x = a is T? ..method(); }", "a is T? ..method()",
                       NO_CASCATA, NO_OPERACAO, NO_CHAMADA, "..");
    verificar_expressao("void f() { var x = a is T? ..method(); }", "a is T?",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "is");
    verificar_familia("void f() { var x = a is List<T?>? ?..method(); }", 1, NO_CASCATA);
    verificar_familia("void f() { var x = flag ? a is T? : b; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = switch (v) { _ when a is T? => b }; }", 1, NO_SWITCH);
    verificar_expressao("void f() { var x = a + b is T; }", "a + b is T",
                       NO_OPERACAO, NO_OPERACAO, NO_TIPO, "is");
    verificar_expressao("void f() { var x = a == b is T; }", "a == b is T",
                       NO_OPERACAO, NO_NOME, NO_OPERACAO, "==");
    verificar_expressao("void f() { var x = a == b is T; }", "b is T",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "is");
    verificar_expressao("void f() { var x = a is! T == b; }", "a is! T == b",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "==");
    verificar_expressao("void f() { var x = a as T ?? b; }", "a as T ?? b",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "??");
    verificar_expressao("void f() { var x = a as T ?? b; }", "a as T",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "as");
    verificar_faixas_literais();
    verificar_chamada_generica();
    verificar_familia("void f() { var x = a is T? && b; }", 1, NO_OPERACAO);
    verificar_familia("void f() { var x = a is List<T?> && b; }", 1, NO_OPERACAO);
    verificar_expressao("void f() { var x = a is List<T?> && b; }", "a is List<T?> && b",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "&&");
    verificar_expressao("void f() { var x = a is List<T?> && b; }", "a is List<T?>",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "is");
    verificar_familia("void f() { var x = a is T ? b : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a is T?.x; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a as List<int>.x; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a is void Function(int) ? b : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a is T + b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a as T * b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = (a is T) + b; var y = a + b as T; }", 1, NO_OPERACAO);
    verificar_familia("void f() { var r = (a, name:); print(1); }", 0, NO_CHAMADA);
    verificar_campo_nomeado_registro_constante();
    verificar_campo_nomeado_registro();
    verificar_recuperacao_argumento_nomeado();
    verificar_argumento_nomeado();
    verificar_cadeia_de_cascatas();
    verificar_lacunas_matriz_expressoes();
    verificar_construtor_new_generico();
    verificar_recuperacao_construtor_e_throw();
    verificar_expressao("void f() { var x = p.when<int>.new(); }",
                        "p.when<int>.new()", NO_CHAMADA, NO_ACESSO, NO_PARAMETRO, "(");
    verificar_familia("void f() { var x = get.new(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = get.C.new(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = Function.new(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = augment.new(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () => a++.x; }", 0, NO_FUNCAO);
    verificar_familia("void f() { var x = a = b++.x; }", 0, NO_ATRIBUICAO);
    verificar_familia("void f() { var x = a ? b : c++[0]; }", 0, NO_CONDICIONAL);
    verificar_familia("void f() { var x = throw a++[0]; print(1); }", 0, NO_CHAMADA);
    verificar_unario("void f() { var x = throw (a++).x; }", "throw (a++).x", NO_ACESSO, "throw");
    verificar_familia("void f() { var a = new C<int>.new(); var b = const C<int>.new(x: 1); }", 1, NO_CHAMADA);
    verificar_familia("void f() { var x = f<int Function({required String name})>(); }", 1, NO_CHAMADA);
    verificar_familia("void f() { var x = f<(int x, {String name})>(); }", 1, NO_CHAMADA);
    verificar_familia("void f() { var x = f<T,>(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = <T,>[]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = < >[]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<List<T,>>(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f<T,>() {} void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f<T, U>() { var x = f<List<T>, U>(); }", 1, NO_CHAMADA);
    verificar_texto_de_strings();
    verificar_formas_de_interpolacao();
    verificar_recuperacao_de_strings();
    verificar_strings_adjacentes_com_aspas_iguais();
    verificar_guardas_aninhadas();
    verificar_guarda_com_funcao();
    verificar_familia("void f() { var x = switch (v) { _ when (a) => b }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = switch (v) { _ when (a) => (b) => c }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = switch (v) { _ when (a) => '${x}' => c }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = switch (v) { _ when f((a) => a) => b }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = switch (v) { a when true => 1, _ => 0 }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = switch (v) { T when => 1 }; }", 1, NO_SWITCH);
    verificar_guarda_em_colecao();
    verificar_familia("void f() { var xs = [if (obj case int x when ) x]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var xs = [if (obj case int x when x > 0) x]; }", 1, NO_COLECAO);
    verificar_familia("void f() { [>= a | b?] = value; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { [== 1 as T] = value; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { [<int>[a,...b] as T as U] = value; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = super<T>; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = -super<T>; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = ~super<T>[0]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = - -super<T>; print(1); }", 0, NO_CHAMADA);
    verificar_expressao("void f() { var x = -super<T> > a; }", "-super<T> > a",
                        NO_OPERACAO, NO_OPERACAO, NO_OPERACAO, "<");
    verificar_unario("void f() { var x = -super<T>(); }", "-super<T>()",
                     NO_CHAMADA, "-");
    verificar_familia("void f() { var x = (-super)<T>; }", 1, NO_ACESSO);
    verificar_familia("void f() { var x = await..x; var y = await?..x; }", 1, NO_CASCATA);
    verificar_familia("void f() { C.new = b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { C<T>.new++; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = <int>[]; }", 1, NO_COLECAO);
    verificar_familia("void f() sync { } void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f() async* => 1; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f() { yield(); }", 1, NO_REGISTRO);
    verificar_familia("void f() { await[0]++; }", 1, NO_OPERACAO);
    verificar_unario("void f() { await(); }", "await()", NO_REGISTRO, "await");
    verificar_unario("void f() { await[0]; }", "await[0]", NO_COLECAO, "await");
    verificar_expressao("void f() { await[0] = value; }", "await[0] = value",
                       NO_ATRIBUICAO, NO_ACESSO, NO_NOME, "=");
    verificar_unario("void f() { await++; }", "await++", NO_NOME, "++");
    verificar_familia("void f() { var await = 1; var yield = await; }", 1, NO_VARIAVEL);
    verificar_familia("void f() { yield = 1; await = yield; }", 1, NO_ATRIBUICAO);
    verificar_familia("void f() async { var await = 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() async { var g = () { var await = 1; }; await g(); }", 1, NO_FUNCAO);
    verificar_familia("void f() { var g = () async { var await = 1; }; print(1); }", 0, NO_CHAMADA);
    verificar_interpolacoes_mistas();
    verificar_unario("void f() { var x = throw obj..call(); }", "throw obj..call()", NO_CASCATA, "throw");
    verificar_unario("void f() { var x = await call(); }", "await call()", NO_CHAMADA, "await");
    verificar_unario("void f() { var x = await -a; }", "await -a", NO_OPERACAO, "await");
    verificar_unario("void f() { var x = await !a; }", "await !a", NO_OPERACAO, "await");
    verificar_unario("void f() { var x = ++obj.x; }", "++obj.x", NO_ACESSO, "++");
    verificar_unario("void f() { var x = obj[i]--; }", "obj[i]--", NO_ACESSO, "--");
    verificar_unario("void f() { var x = !a; }", "!a", NO_NOME, "!");
    verificar_unario("void f() { var x = ~a; }", "~a", NO_NOME, "~");
    verificar_unario("void f() { var x = -a; }", "-a", NO_NOME, "-");
    verificar_unario("void f() { var x = a!; }", "a!", NO_NOME, "!");
    verificar_familia("void f() { [a as T as U] = v; print(1); }", 0, NO_CHAMADA);
    verificar_estrutura_padrao("x && y || z", "x && y", 0);
    verificar_estrutura_padrao("x || y && z", "y && z", 1);
    verificar_estrutura_padrao("x || y || z", "x || y", 0);
    verificar_familia("void f() { [>= a | b] = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { [a.new.b] = value; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = throw obj..call(); }", 1, NO_CASCATA);
    verificar_familia("void f() { var x = throw a ? b : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? throw : c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { [Constants.value] = input; }", 1, NO_PADRAO);
    verificar_familia("void f() { [const (1 + 2)] = input; }", 1, NO_PADRAO);
    verificar_familia("void f() { ['x $name'] = value; }", 1, NO_INTERPOLACAO);
    verificar_familia("void f() { [a + b] = value; print(1); }", 0, NO_CHAMADA);
    verificar_padrao_constante_negativo();
    verificar_familia("void f() { [-1] = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { Point(x: a) = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { p.Point<int>(x: a) = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { Point<void Function(int)>(x: a) = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { Point(:a) = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { (:a) = value; }", 1, NO_PADRAO);
    verificar_expressao("void f() { [a, b] = value; }", "[a, b] = value",
                       NO_ATRIBUICAO, NO_PADRAO, NO_NOME, "=");
    verificar_familia("void f() { <int>[a, ...b] = value; }", 1, NO_PADRAO);
    verificar_familia("void f() { var x = ({'k': a} = value); }", 1, NO_PADRAO);
    verificar_familia("void f() { var x = a ? [b] = c : d; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a ? ([b] = c) : d; }", 1, NO_PADRAO);
    verificar_familia("void f() { f(x + 1) = value; print(1); }", 0, NO_CHAMADA);
    verificar_expressao("void f() { Point(x: a) = value; }", "Point(x: a) = value",
                       NO_ATRIBUICAO, NO_PADRAO, NO_NOME, "=");
    verificar_genericos_e_deslocamento();
    verificar_unarios_incompletos();
    verificar_familia("void f() { var xs = [1, ...?ys, if (ok) 2 else 3, for (var x in ys) x]; }", 1, NO_COLECAO);
    verificar_familia("void f() { var m = {?k: ?v, 'a': 1, ...rest}; }", 1, NO_COLECAO);
    verificar_familia("void f() { var a = (); var b = (1,); var c = (x: 1,); var d = (a, b,); }", 1, NO_REGISTRO);
    verificar_familia("void f() { var x = switch (v) { _ => 1, }; }", 1, NO_SWITCH);
    verificar_familia("void f() { var x = [1,,2]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f(a:); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = (a,,b); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a ? : b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = switch (v) { _ 1 }; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a +", 0, NO_OPERACAO);
    verificar_expressao("void f() { var x = !a && b; }", "!a && b", NO_OPERACAO,
                       NO_OPERACAO, NO_NOME, "&&");
    verificar_expressao("void f() { var x = -a * b; }", "-a * b", NO_OPERACAO,
                       NO_OPERACAO, NO_NOME, "*");
    verificar_expressao("void f() { var x = await f() + b; }", "await f() + b", NO_OPERACAO,
                       NO_OPERACAO, NO_NOME, "+");
    verificar_expressao("void f() { var x = a! + b; }", "a! + b", NO_OPERACAO,
                       NO_OPERACAO, NO_NOME, "+");
    verificar_expressao("void f() { var x = a is ! T; }", "a is ! T", NO_OPERACAO,
                       NO_NOME, NO_TIPO, "is !");
    verificar_familia("void f() { const [a] = b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { const (a,) = b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = const [a] = b; print(1); }", 0, NO_CHAMADA);
    verificar_linha_interpolacao_multilinha();
    verificar_aspas_de_string();
    verificar_escape_unicode();
    verificar_bom_no_cabecalho();
    verificar_familia("\xef\xbb\xbf" "part of 'a.dart';", 1, NO_DIRETIVA);
    verificar_string_com_escape_invalido();
    verificar_familia("void f() { a.this; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a?.new; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a().new; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = p.C<int>.new; }", 1, NO_ACESSO);
    verificar_associatividade_atribuicoes();
    verificar_operadores_nao_associativos();
    verificar_familia("void f() { a..x++; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { super; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = !super; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = super ?? a; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = super?.a; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = -super; var y = super + a; super.f(); }", 1, NO_OPERACAO);
    verificar_familia("void f() { var x = a is void; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = a as void; print(1); }", 0, NO_CHAMADA);
    verificar_expressao("void f() { var x = a is void Function(); }",
                       "a is void Function()", NO_OPERACAO, NO_NOME, NO_TIPO, "is");
    verificar_familia("void f() { var s = 'x \\\\$nome'; }", 1, NO_INTERPOLACAO);
    verificar_expressao("void f() { var x = a++ + b; }", "a++ + b",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "+");
    verificar_familia("void f() { var x = f<T>[0]; }", 1, NO_ACESSO);
    verificar_familia("void f() { var x = f<T>?.value; }", 1, NO_ACESSO);
    verificar_familia("void f() { var x = f<T>!; var y = f<T>..save(); }", 1, NO_CASCATA);
    verificar_expressao("void f() { var x = f<T>[0]; }", "f<T>[0]",
                       NO_ACESSO, NO_ACESSO, NO_LITERAL, "[");
    verificar_familia("void f() { a++<T>; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { (a) += b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { [a, b] += c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () sync => 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () async* => 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = () sync* { yield 1; }; }", 1, NO_FUNCAO);
    verificar_familia("void f() { var x = new prefix.C<int>.named(a, b: c); }", 1, NO_CHAMADA);
    verificar_familia("void f() { a++.x; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = #=; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = #[]; var y = #[]=; var z = #>>>; }", 1, NO_LITERAL);
    verificar_familia("void f(var this.x<T>()?, T super.y<U>()?, {covariant int g<V>(V x)?}) {}",
                      1, NO_PARAMETRO);
    verificar_familia("void f(final super.x()) {}", 0, NO_FUNCAO);
    verificar_familia("class C { C(): super.new(), this.x = b, assert(z,); }",
                      1, NO_INICIALIZADOR);
    verificar_familia("class C { C(): super.foo; }", 0, NO_CONSTRUTOR);
    verificar_familia("void f() { for (x in xs) {} for (var x in xs) {} "
                      "for (@meta var (a, b) in xs) {} }", 1, NO_PADRAO);
    verificar_familia("void f() { for (var x = y in xs) {} return; }", 0, NO_RETORNO);
    verificar_familia("var x = #foo.;", 0, NO_VARIAVEL);
    verificar_familia("void f() { var x = #void; }", 1, NO_LITERAL);
    verificar_familia("void f() { a.[b]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var s = 'primeira' 'ola $nome'; }", 1, NO_INTERPOLACAO);
    verificar_familia("void f() { var x = const (a); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = const <int>(1,); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = const (a,); var y = const (name: a); }", 1, NO_REGISTRO);
    verificar_faixas_tipos_declarados();
    verificar_recuperacao_tipos_declarados();
    verificar_lacunas_matriz_tipos();
    verificar_familia("typedef B = Outer<Middle<Inner>>;", 1, NO_TYPEDEF);
    verificar_familia("typedef B = A<B<C<D>>>;", 1, NO_TYPEDEF);
    verificar_familia("typedef B = Outer<Middle<Inner>>>; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("typedef pkg.Result<List<Box<T>>>? Legacy<T>(T x);", 1, NO_TYPEDEF);
    verificar_familia("typedef int Function(String x);", 1, NO_TYPEDEF);
    verificar_familia("int Function(String x) => x;", 1, NO_FUNCAO);
    verificar_familia("void outer() { T local<T extends (int, int)>(T x) => x; }", 1, NO_FUNCAO);
    verificar_familia("void outer() { @A(1) void f() {} @B pkg.T value; }", 1, NO_VARIAVEL);
    verificar_familia("get item => x; set item(T x) {}", 1, NO_FUNCAO);
    verificar_familia("p.T Function(String x) => x;", 1, NO_FUNCAO);
    verificar_familia("pkg.T get item => x;", 1, NO_FUNCAO);
    verificar_familia("typedef F = void Function({int Function() Function});", 1, NO_TYPEDEF);
    verificar_familia("var int x; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("value; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void f() = target; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("external int f() {} void ok() {}", 0, NO_FUNCAO);
    verificar_familia("external final Unknown x, y; external var z;", 1, NO_VARIAVEL);
    verificar_familia("external const x; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("external late final int x;", 0, NO_VARIAVEL);
    verificar_familia("external final int x = 1;", 0, NO_VARIAVEL);
    verificar_familia("external(int x) {} augment() {} static<T>() {} abstract() {} covariant() {}",
                      1, NO_FUNCAO);
    verificar_familia("external(int x, int y) {} external (int, int) f();",
                      1, NO_FUNCAO);
    verificar_familia("external (int, int) get x; augment (int, int) get y;",
                      1, NO_FUNCAO);
    verificar_familia("late() {} mixin<T>() {} extension() {} typedef<T>() {}",
                      1, NO_FUNCAO);
    verificar_familia("static int f() {} void ok() {}", 0, NO_FUNCAO);
    verificar_familia("abstract int x; covariant int y; static final z;", 0, NO_VARIAVEL);
    verificar_familia("late const x = 0; void ok() {}", 0, NO_VARIAVEL);
    verificar_familia("typedef F = void Function(\nvoid ok() {}", 0, NO_FUNCAO);
    verificar_familia("typedef Missing; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("void outer() { (int, String) pair() => value; }", 1, NO_FUNCAO);
    verificar_familia("void outer() { pkg.T? value; }", 1, NO_VARIAVEL);
    verificar_familia("final List<T> Function()? value = other;", 1, NO_VARIAVEL);
    verificar_familia("typedef R = (@A int, {@B String name});", 1, NO_TYPEDEF);
    verificar_familia("typedef R = ({int x}, String); void ok() {}", 0, NO_FUNCAO);
    verificar_familia("typedef R = ({}); void ok() {}", 0, NO_FUNCAO);

    verificar_matriz_precedencia();
    verificar_condicional_com_atribuicao();
    verificar_operadores_binarios();
    verificar_throw();
    verificar_familia("void f() { 1++; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++[a]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { this = 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++this; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { obj..method() = 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { f<int> = 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++f<int> + 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { (a,b)++; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++(a); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { ++x; obj.x--; }", 1, NO_OPERACAO);
    verificar_familia("void f() { var x = a + throw b; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a ? b..x : c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a ? (b..x) : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a as !T; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<> + 1; print(1); }", 0, NO_CHAMADA);
    verificar_expressao("void f() { a as T; }", "a as T",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "as");
    verificar_expressao("void f() { a + b * c; }", "a + b * c",
                       NO_OPERACAO, NO_NOME, NO_OPERACAO, "+");
    verificar_expressao("void f() { a * b + c; }", "a * b + c",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "+");
    verificar_expressao("void f() { a - b - c; }", "a - b - c",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "-");
    verificar_expressao("void f() { a ?? b || c; }", "a ?? b || c",
                       NO_OPERACAO, NO_NOME, NO_OPERACAO, "??");
    verificar_expressao("void f() { a || b && c; }", "a || b && c",
                       NO_OPERACAO, NO_NOME, NO_OPERACAO, "||");
    verificar_expressao("void f() { a & b << c; }", "a & b << c",
                       NO_OPERACAO, NO_NOME, NO_OPERACAO, "&");
    verificar_expressao("void f() { a.b = c; }", "a.b = c",
                       NO_ATRIBUICAO, NO_ACESSO, NO_NOME, "=");
    verificar_expressao("void f() { a[i] = f(b); }", "a[i] = f(b)",
                       NO_ATRIBUICAO, NO_ACESSO, NO_CHAMADA, "=");
    verificar_expressao("void f() { var x = f<int> + 1; }", "f<int> + 1",
                       NO_OPERACAO, NO_ACESSO, NO_LITERAL, "+");
    verificar_expressao("void f() { var x = a < b && c > -d; }",
                       "a < b && c > -d", NO_OPERACAO,
                       NO_OPERACAO, NO_OPERACAO, "&&");
    verificar_expressao("void f() { var x = a < b || c > -d; }",
                       "a < b || c > -d", NO_OPERACAO,
                       NO_OPERACAO, NO_OPERACAO, "||");
    verificar_expressao("void f() { var x = a < b && c > (d); }",
                       "a < b && c > (d)", NO_OPERACAO,
                       NO_OPERACAO, NO_OPERACAO, "&&");
    verificar_familia("void f() { var x = f<T extends U> + 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<List<T extends U>> + 1; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = <T extends U>[]; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = f<void Function<T extends num>(T)>(); }", 1, NO_CHAMADA);
    verificar_instanciacao();
    verificar_familia("void f() { new C; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = const C; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = new C(); var y = const C(); }", 1, NO_CHAMADA);
    verificar_condicional_associativo();
    verificar_condicional_com_lista();
    verificar_familia("void f() { var x = a ? [i, j] + b?[0] : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? [i] is T? : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? [i] is T? ?? b : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? [x] + f<T,U> : b; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? [] + b?[i] : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? switch (v) { _ => b ? [i] : c } : d; }",
                      1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = a ? () { var y = b ? [i] : c; } : d; }",
                      1, NO_CONDICIONAL);
    verificar_familia("void f() { var x = new p.C.new(); }", 1, NO_CHAMADA);
    verificar_familia("void f() { var x = new A.B.C.D(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = new C?(); print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { var x = obj..x.new(); print(1); }", 0, NO_CHAMADA);
    verificar_expressao("void f() { var x = -super ?? b; }", "-super ?? b",
                        NO_OPERACAO, NO_OPERACAO, NO_NOME, "??");
    verificar_expressao("void f() { a | b == c; }", "a | b == c",
                       NO_OPERACAO, NO_OPERACAO, NO_NOME, "==");
    verificar_expressao("void f() { a = b = c; }", "a = b = c",
                       NO_ATRIBUICAO, NO_NOME, NO_ATRIBUICAO, "=");
    verificar_expressao("void f() { obj..x = 1..save(); }",
                       "obj..x = 1..save()", NO_CASCATA,
                       NO_CASCATA, NO_CHAMADA, "..");
    verificar_expressao("void f() { obj..x = 1; }", "obj..x = 1",
                       NO_CASCATA, NO_NOME, NO_ATRIBUICAO, "..");
    verificar_expressao("void f() { obj..x = b = c; }",
                       "obj..x = b = c", NO_CASCATA,
                       NO_NOME, NO_ATRIBUICAO, "..");
    verificar_expressao("void f() { a >> b; }", "a >> b",
                       NO_OPERACAO, NO_NOME, NO_NOME, ">>");
    verificar_expressao("void f() { a is! T; }", "a is! T",
                       NO_OPERACAO, NO_NOME, NO_TIPO, "is!");
    verificar_expressao("void f() { a %= b; }", "a %= b",
                       NO_ATRIBUICAO, NO_NOME, NO_NOME, "%=");
    verificar_expressao("void f() { a ~/= b; }", "a ~/= b",
                       NO_ATRIBUICAO, NO_NOME, NO_NOME, "~/=");
    verificar_expressao("void f() { a?.b; }", "a?.b",
                       NO_ACESSO, NO_NOME, NO_NOME, "?.");
    verificar_expressao("void f() { a?..b; }", "a?..b",
                       NO_CASCATA, NO_NOME, NO_NOME, "?..");
    verificar_expressao("void f() { a?[i]; }", "a?[i]",
                       NO_ACESSO, NO_NOME, NO_NOME, "?[");
    verificar_familia("void f() { obj..f(other..x); }", 1, NO_CASCATA);
    verificar_familia("void f() { obj..x = (other..y); }", 1, NO_CASCATA);
    verificar_familia("void f() { obj..x = f(other..y); }", 1, NO_CASCATA);
    verificar_familia("void f() { obj..x = [other..y]; }", 1, NO_CASCATA);
    verificar_familia("void f() { T? get; a ? get : c; }", 1, NO_CONDICIONAL);
    verificar_familia("void f() { a == b == c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a < b < c; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { obj..; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { obj..x + y; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { obj..x?..y; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { obj?..x?..y; print(1); }", 0, NO_CHAMADA);
    verificar_familia("void f() { a += ; print(1); }", 0, NO_CHAMADA);
    verificar_diretiva_estruturada();
    verificar_membros_estruturados();
    verificar_lacunas_matriz_membros();
    verificar_recuperacao_entre_tipos();
    verificar("", 1, 0, 0, 0);
    verificar("var n = .1__2e-3__4; void ok() {}", 1, 0, 1, 0);
    verificar("var n = .1_; void ok() {}", 0, 0, 1, 1);
    verificar("#!/bin/dart\npart of 'a.dart'; void ok() {}", 0, 1, 1, 1);
    verificar("\xef\xbb\xbf\n/* cabecalho */\n#!/bin/dart\nvoid ok() {}", 1, 0, 1, 0);
    verificar("library a; @library import 'b.dart'; void ok() {}", 1, 0, 1, 0);
    verificar("part 'a.dart'; @part import 'b.dart'; void ok() {}", 0, 1, 1, 1);
    verificar("import() {} @library export<T>() {} part() {}", 1, 0, 3, 0);
    verificar("import 'a.dart' as get; void ok() {}", 0, 1, 1, 1);
    verificar("import 'a.dart'\nvoid ok() {}", 0, 1, 1, 1);
    verificar_familia("import 'a.dart'\nint n = 0; void ok() {}", 0, NO_VARIAVEL);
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
    verificar_familia("class C { final int x; const C(this.x); }", 1, NO_CONSTRUTOR);
    verificar_familia("class C = B with M implements I;", 1, NO_APLICACAO_MIXIN);
    verificar_familia("class C<T>=B with M;", 1, NO_APLICACAO_MIXIN);
    verificar_familia("extension type Id(int value) {}", 1, NO_EXTENSAO_TIPO);
    verificar_familia("extension type const Id(int value) {}", 1, NO_EXTENSAO_TIPO);
    verificar_familia("extension type Id.named(int value) {}", 1, NO_EXTENSAO_TIPO);
    verificar_familia("base mixin M<T> on B<T>, C implements I {}", 1, NO_MIXIN);
    verificar_familia("abstract base mixin class M {}", 1, NO_CLASSE);
    verificar_familia("extension <T> on List<T> {}", 1, NO_EXTENSAO);
    verificar_familia("extension on<T extends A> on T {}", 1, NO_EXTENSAO);
    verificar_familia("augment extension E {}", 1, NO_EXTENSAO);
    verificar_familia("augment extension type Id implements I {}", 1, NO_EXTENSAO_TIPO);
    verificar_familia("augment class C<T> with M { augment C(); augment int x; }",
                      1, NO_CONSTRUTOR);
    verificar_familia("augment base mixin M on A, B {}", 1, NO_MIXIN);
    verificar_familia("augment enum E<T> with M implements I { augment a<T>.new(), b; }",
                      1, NO_ENTRADA_ENUM);
    verificar_familia("augment typedef T = Unknown; augment int f() => 1;", 1, NO_TYPEDEF);
    verificar_familia("augment class C = B with M; void ok() {}", 0, NO_FUNCAO);
    verificar_familia("augment enum E {} void ok() {}", 0, NO_FUNCAO);
    verificar_familia("extension type Id(int x, int y) {}", 0, NO_EXTENSAO_TIPO);
    verificar_familia("class C implements I extends B {}", 0, NO_CLASSE);
    verificar_familia("class C extends B, D {}", 0, NO_CLASSE);
    verificar_familia("enum E { a int get value => 1; }", 0, NO_ENUM);
    verificar_familia("class C { C.new(int x) : this.x = x, super.named(x); }",
                      1, NO_INICIALIZADOR);
    verificar_familia("class C { const C.named() : this.new(); }",
                      1, NO_REDIRECIONAMENTO);
    verificar_familia("class C<T> { const factory C() = pkg.Other<T>.new; }",
                      1, NO_FACTORY);
    verificar_familia("class C { external const C(); static const int x = 1; }",
                      1, NO_CONSTRUTOR);
    verificar_familia("class C { void operator []=(int i, int v) {} }",
                      1, NO_OPERADOR);
    verificar_familia("class C { int operator ++(int x) => x; }", 0, NO_OPERADOR);
    verificar_familia("class C { C() : calculate(); }", 0, NO_INICIALIZADOR);
    verificar_familia("class C { C() : this.other(), x = 1; }", 0, NO_CONSTRUTOR);
    verificar_familia("class C { factory C() = Other(); }", 0, NO_FACTORY);
    verificar_familia("class C { int f() : x = 1; }", 0, NO_MEMBRO);
    verificar_familia("class C { class Nested {} }", 0, NO_CLASSE);
    verificar_familia("class C { external int x = 0; }", 0, NO_VARIAVEL);
    verificar_familia("class C { final (x, y) = z; }", 0, NO_VARIAVEL);
    verificar_familia("class C { late (int, int) x; late(); }", 1, NO_MEMBRO);
    verificar_familia("class C { C() : x = (x) => x; }", 1, NO_CONSTRUTOR);
    verificar_familia("class C { C() : x = a + (x) => x; }", 1, NO_CONSTRUTOR);
    verificar_familia("class C { C() : x = (a) {}..x; }", 1, NO_CASCATA);
    verificar_familia("class C { C() : x = const (1, 2) {} }", 1, NO_REGISTRO);
    verificar_familia("class C { const C() : x = () {}, y = <T>(T x) {}; }",
                      1, NO_INICIALIZADOR);
    verificar_familia("class C { const C() : x = (x) => x; }", 0, NO_CONSTRUTOR);
    verificar_familia("class C { const C() : x = a + (x) => x; }", 0, NO_CONSTRUTOR);
    verificar_familia("class C { int x<T>; }", 0, NO_MEMBRO);
    verificar_familia("typedef F = int Function(String x);", 1, NO_TYPEDEF);
    verificar_familia("typedef F = int Function(String x, {required int count});", 1, NO_TYPEDEF);
    verificar_familia("typedef R = (int x, {String name});", 1, NO_TYPEDEF);
    verificar_familia("typedef F = int Function(String, [int?]);", 1, NO_TYPEDEF);
    verificar_familia("typedef F = int Function({required int}); void ok() {}", 0, NO_FUNCAO);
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
    verificar_atribuicao_padrao_mapa();
    verificar_colecao_como_comando();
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
