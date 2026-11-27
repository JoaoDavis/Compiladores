function(verificar_unidade id caminho resumo)
    execute_process(COMMAND "${PROGRAMA}" --ast "${caminho}"
        RESULT_VARIABLE status OUTPUT_VARIABLE saida TIMEOUT 10)
    if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe ${resumo}")
        message(FATAL_ERROR "Caso ${id} (${resumo}): ${status}\n${saida}")
    endif()
    set(indice 3)
    while(indice LESS ARGC)
        set(padrao "${ARGV${indice}}")
        if(NOT saida MATCHES "${padrao}")
            message(FATAL_ERROR "Caso ${id} sem ${padrao}\n${saida}")
        endif()
        math(EXPR indice "${indice} + 1")
    endwhile()
    if(DEFINED ENV{DART_GRAMATICA_CLASSPATH})
        execute_process(COMMAND java -cp "$ENV{DART_GRAMATICA_CLASSPATH}" ProbeLote "${caminho}"
            RESULT_VARIABLE status OUTPUT_VARIABLE resposta OUTPUT_STRIP_TRAILING_WHITESPACE
            TIMEOUT 10)
        if(NOT status STREQUAL "0"
           OR (resumo STREQUAL "valida" AND NOT resposta STREQUAL "1")
           OR (resumo STREQUAL "invalida" AND NOT resposta STREQUAL "0"))
            message(FATAL_ERROR "Caso ${id} (${resumo}) diverge da gramatica: ${status}, ${resposta}")
        endif()
    endif()
endfunction()

function(verificar_par id valida invalida)
    file(WRITE "${entrada}" "${valida}")
    verificar_unidade("${id}" "${entrada}" valida "Nenhum erro sintatico" ${ARGN})
    file(WRITE "${entrada}" "${invalida}")
    verificar_unidade("${id}" "${entrada}" invalida "NO_UNIDADE [^\r\n]+ recuperado")
endfunction()

verificar_unidade(combinada "${CMAKE_CURRENT_LIST_DIR}/unidade_valida.dart" valida
    "Nenhum erro sintatico" "NO_EXTENSAO_TIPO" "NO_GUARDA" "NO_INTERPOLACAO"
    "NO_MODIFICADOR_FUNCAO")
verificar_unidade(recuperacao "${CMAKE_CURRENT_LIST_DIR}/unidade_invalida.dart" invalida
    "6 \\| NUMERO_INVALIDO \\| [.]1_"
    "6 \\| NUMERO_INVALIDO \\| 2_"
    "8 \\| , \\| expressao \\| Expressao esperada"
    "NO_CASE [^\r\n]+ recuperado" "NO_INTERPOLACAO" "NO_RETORNO")
file(WRITE "${entrada}" "import 'a.dart'\nint n = 0;\nvoid ok() {}")
verificar_unidade(fim_diretiva "${entrada}" invalida
    "2 \\| int \\| [;] \\| Token esperado ausente"
    "NO_DIRETIVA [^\r\n]+ recuperado"
    "NO_VARIAVEL \\[(16,26|17,27)\\)[\r\n]"
    "NO_FUNCAO \\[(27,39|29,41)\\)[\r\n]")

verificar_par(cabecalho [=[#!/usr/bin/env dart
library; @library import 'a.dart';]=] [=[#!/usr/bin/env dart
part of 'a.dart';]=] "NO_DIRETIVA")
verificar_par(tag_com_comentario [=[// cabecalho

#!/usr/bin/env dart
library a;]=] [=[library a;
#!/usr/bin/env dart
]=] "SCRIPT_TAG" "NO_DIRETIVA")
verificar_par(parte [=[@tag part of 'a.dart'; export 'b.dart';]=]
    [=[part 'a.dart'; @part import 'b.dart';]=] "NO_ANOTACAO")
verificar_par(augmentacao [=[augment library 'a.dart'; import augment 'b.dart';]=]
    [=[import augment 'b.dart' show C;]=] "NO_DIRETIVA")
verificar_par(configuracao [=[import 'a.dart' if (dart.library.io) 'b.dart' as p;]=]
    [=[import 'a.dart' as get;]=] "NO_DIRETIVA")
verificar_par(identificadores [=[import() {} @library export<T>() {} part() {}]=]
    [=[import<T>(); export 'late.dart';]=] "NO_FUNCAO")
verificar_par(classes [=[abstract base mixin class M {} class C = B with M;]=]
    [=[sealed final class C {}]=] "NO_APLICACAO_MIXIN")
verificar_par(extensoes [=[extension E<T> on List<T> {} extension type Id(int v) {}]=]
    [=[extension type Id(int v, int w) {}]=] "NO_REPRESENTACAO")
verificar_par(misturas_enum [=[base mixin M on B implements I {} enum E { a, b.new(0); E.new(int x); }]=]
    [=[enum E { a int x; }]=] "NO_ENTRADA_ENUM")
verificar_par(construtores [=[class C { C() : this.named(); C.named(); factory C.alt() = D.new; }]=]
    [=[class C { C() : this.named(), x = 1; }]=] "NO_REDIRECIONAMENTO")
verificar_par(membros [=[class C { int get x => 1; set x(int x) {} int operator [](int i) => i; }]=]
    [=[class C { int operator ++(int i) => i; }]=] "NO_OPERADOR")
verificar_par(tipos [=[typedef R = (Unknown, {Other name}); typedef F = R Function<T>(T, {required T x});]=]
    [=[typedef F = R Function({required T});]=] "NO_TYPEDEF")
verificar_par(parametros [=[void f(@tag int a, [int b = 0]) {} void g({required int x}) {}]=]
    [=[void f({int a: 0}) {}]=] "NO_PARAMETRO")
verificar_par(comandos [=[void f() { label: for (;;) { if (p) break label; else continue; } do {} while (p); }]=]
    [=[void f() { do {} while (); }]=] "NO_FOR" "NO_WHILE")
verificar_par(excecoes [=[void f() { try { throw e; } on E catch (e, st) { rethrow; } finally {} }]=]
    [=[void f() { try {} }]=] "NO_TRY")
verificar_par(switch [=[void f() { switch (v) { case [var x, ...] when x > 0: break; default: ; } }]=]
    [=[void f() { switch (v) { case [var x] when : break; } }]=] "NO_GUARDA")
verificar_par(padroes [=[void f() { var (x, y) = v; [x, y] = v; if (v case C(:var x)) f(); }]=]
    [=[void f() { [x, y] += v; }]=] "NO_PADRAO")
verificar_par(funcoes [=[void f() async* { await for (var x in xs) yield x; } void g() sync* { yield* xs; }]=]
    [=[void f() async* => xs;]=] "NO_MODIFICADOR_FUNCAO")
verificar_par(colecoes [=[var x = <T>[for (var x in xs) x, ...?ys]; var y = {?key: ?value};]=]
    [=[var x = [...];]=] "NO_COLECAO")
verificar_par(registros [=[var a = const (1,); var b = (name: 2,);]=]
    [=[var a = const (1);]=] "NO_REGISTRO")
verificar_par(expressoes [=[void f() { a >>= b; obj?..x = p ? f<List<T>>(x) : y; }]=]
    [=[void f() { obj..x?..y; }]=] "NO_CASCATA")
verificar_par(numeros [=[var a = .1__2e-3__4; var b = 0Xf__0;]=]
    [=[var a = .1_;]=] "REAL" "INTEIRO_HEXADECIMAL")
verificar_par(strings [=[var a = r'$x' '${x}' """one
two $y""";]=] [=[var a = '${}';]=] "NO_STRING" "NO_INTERPOLACAO")
