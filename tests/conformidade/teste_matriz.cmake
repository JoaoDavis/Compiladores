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
file(WRITE "${entrada}" [=[var x = '\xQ'; void ok() {}]=])
verificar_unidade(escape_invalido "${entrada}" invalida "ESCAPE_INVALIDO"
    "Nenhum erro sintatico" "NO_STRING \\[(8,13)\\) recuperado"
    "NO_FUNCAO \\[(15,27)\\)[\r\n]")
verificar_par(escape_unicode [=[var x = '\u{0}\u{01}\u{012}\u{0123}\u{01234}\u{FFFFFF}';]=]
    [=[var x = '\u{1234567}';]=] "NO_STRING")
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
string(ASCII 239 187 191 bom)
verificar_par(bom_com_comentario "// cabecalho\n${bom}library a;"
    "${bom}${bom}library a;" "2 \\| BOM \\|" "NO_DIRETIVA")
verificar_par(bom_em_parte "${bom}part of 'a.dart';"
    "part ${bom}of 'a.dart';" "1 \\| BOM \\|" "NO_DIRETIVA")
verificar_par(formais_de_funcao
    [=[void f(var this.x<T>()?, T super.y<U>()?, {covariant int g<V>(V x)?}) {}]=]
    [=[void f(final super.x()) {}]=] "NO_PARAMETRO")
verificar_par(inicializadores
    [=[class C { C(): super.new(), this.x = b, assert(z,); }]=]
    [=[class C { C(): super.foo; }]=] "NO_INICIALIZADOR")
verificar_par(prefixo_for_in
    [=[void f() { for (x in xs) {} for (var x in xs) {} for (@meta var (a, b) in xs) {} }]=]
    [=[void f() { for (var x = y in xs) {} return; }]=] "NO_FOR" "NO_PADRAO")
verificar_par(literal_simbolo
    [=[var a = #void; var b = #foo.bar; var c = #[]=;]=]
    [=[var x = #foo.;]=] "NO_LITERAL")
verificar_par(atribuicao_padrao_mapa
    [=[void f() { {1: x, ...} = dados; {} = dados; { x(); } return; }]=]
    [=[void f() {} = dados;]=]
    "NO_ATRIBUICAO" "NO_PADRAO" "NO_CHAMADA" "NO_RETORNO")
file(WRITE "${entrada}" [=[void f() { {1: x} = ; return; }]=])
verificar_unidade(recuperacao_padrao_mapa "${entrada}" invalida
    "NO_ATRIBUICAO [^\r\n]+ recuperado" "NO_RETORNO")
verificar_par(colecao_como_comando
    [=[void f() { {1: 2}; {x}; {'${chave}{': x, "${chave}}": y}.f(); {}.f(); { x(); } return; }]=]
    [=[void f() { {1: 2}.; return; }]=]
    "NO_COMANDO" "NO_COLECAO" "NO_ACESSO" "NO_INTERPOLACAO" "NO_BLOCO")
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
verificar_par(funcoes [=[void f() async => await g(); void g() async* { await for (var x in xs) yield x; } void h() sync* { yield* xs; } void nomes() { var await = 1; }]=]
    [=[void f() async* => xs; void ok() { var await = 1; }]=] "NO_MODIFICADOR_FUNCAO" "NO_OPERACAO" "NO_FOR" "NO_COMANDO" "NO_VARIAVEL")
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

verificar_par(external_variaveis [=[external final Unknown x, y; external var z;]=]
    [=[external const x; void ok() {}]=] "NO_VARIAVEL")
verificar_par(external_sem_inicializador [=[external Unknown x, y;]=]
    [=[external final Unknown x = 1; void ok() {}]=] "NO_VARIAVEL")
verificar_par(modificadores_superiores
    [=[external(int x) {} augment() {} static<T>() {} abstract() {} covariant() {}]=]
    [=[static int f() {} abstract int x; covariant int y;]=] "NO_FUNCAO")
verificar_par(nomes_de_declaracao
    [=[late() {} mixin<T>() {} extension() {} typedef<T>() {} extension <T> on List<T> {}]=]
    [=[typedef<T> {}]=] "NO_FUNCAO" "NO_EXTENSAO")
verificar_par(acessor_de_registro
    [=[external (int, int) get x; augment (int, int) get y;]=]
    [=[external (int, int) get x => (1, 2);]=] "NO_FUNCAO" "NO_TIPO")
verificar_par(late_superior [=[late final Unknown x; late var y = 1;]=]
    [=[late const x = 0; void ok() {}]=] "NO_VARIAVEL")
verificar_par(late_local
    [=[void f() { late<T extends Unknown>() {} late(); late = x; late (A, B) par; }]=]
    [=[void f() { late const x = 0; return; }]=]
    "NO_FUNCAO" "NO_CHAMADA" "NO_ATRIBUICAO" "NO_VARIAVEL")
verificar_par(const_local
    [=[void f() { const C(); const [1]; const int x = 1; }]=]
    [=[void f() { const [1; return; }]=]
    "NO_CHAMADA" "NO_COLECAO" "NO_VARIAVEL")
verificar_par(dynamic_local
    [=[void f() { dynamic<T>() {} dynamic(); dynamic = x; dynamic value;
        for (dynamic = x;;) {} }]=]
    [=[void f() { dynamic = ; return; }]=]
    "NO_FUNCAO" "NO_CHAMADA" "NO_ATRIBUICAO" "NO_VARIAVEL" "NO_FOR")
verificar_par(switch_expressao_comando
    [=[void f() { switch (v) { _ => 1 }; switch (v) { label: case _: break; } }]=]
    [=[void f() { switch (v) { _ => , }; return; }]=] "NO_SWITCH" "NO_CASE")
verificar_par(switch_vazio_expressao
    [=[void f() { switch (v) {} ?? x; switch (v) {}.m(); switch (v) {} !.p;
        switch (v) {} [i] += x; switch (v) {} as(1); switch (v) {} <T>[]; }]=]
    [=[void f() { switch (v) {} ?? ; return; }]=] "NO_SWITCH" "NO_OPERACAO" "NO_CHAMADA")
verificar_par(inicializador_for
    [=[void f() { for (const C();;) {} for (late (A, B) par;;) {} }]=]
    [=[void f() { for (const C() =) {} }]=] "NO_FOR" "NO_CHAMADA" "NO_VARIAVEL")
verificar_par(augment_class [=[augment class C<T> with M { augment C(); augment int x; }]=]
    [=[augment class C = B with M;]=] "NO_CLASSE" "NO_CONSTRUTOR" "NO_VARIAVEL")
verificar_par(augment_mixin [=[augment base mixin M on A, B {}]=]
    [=[augment mixin M on {}]=] "NO_MIXIN")
verificar_par(augment_enum [=[augment enum E<T> with M implements I { augment a<T>.new(), b; augment int x; }]=]
    [=[augment enum E {}]=] "NO_ENUM" "NO_ENTRADA_ENUM")
verificar_par(augment_extension [=[augment extension E<T> {}]=]
    [=[augment extension E on T {}]=] "NO_EXTENSAO")
verificar_par(augment_extension_type [=[augment extension type Id implements I {}]=]
    [=[augment extension type Id(int x) {}]=] "NO_EXTENSAO_TIPO")
verificar_par(augment_superior [=[augment typedef T = Unknown; augment int f() => 1; augment final int x;]=]
    [=[augment external int f() {}]=] "NO_TYPEDEF" "NO_FUNCAO" "NO_VARIAVEL")
verificar_par(campo_covariante
    [=[class C { covariant int x; covariant late var y; covariant late final int z; }]=]
    [=[class C { covariant int x = 1; int z; }]=]
    "NO_VARIAVEL" "NO_CLASSE")
verificar_par(anotacao_de_diretiva
    [=[@p.B<T>.named(1) @C.new() library a.b;]=]
    [=[@p.B<T> library a; void ok() {}]=]
    "NO_ANOTACAO" "NO_DIRETIVA")
file(WRITE "${entrada}" [=[@p.B<T> library a; void ok() {}]=])
verificar_unidade(anotacao_sem_chamada "${entrada}" invalida
    "NO_DIRETIVA [^\r\n]+ recuperado" "NO_FUNCAO")
verificar_par(campos_abstratos_estaticos
    [=[class C { abstract final int x; abstract var y; abstract covariant int z;
        static const int n = 1; static final int m = 2; static late final int p;
        static late var q; static int r = 3; external static final int e; }]=]
    [=[class C { abstract int x = 1; static late const int n = 1; }]=]
    "NO_VARIAVEL" "NO_CLASSE")
verificar_par(import_deferred
    [=[import 'a.dart' deferred as p show A hide B; export 'b.dart' show C;]=]
    [=[import 'a.dart' deferred;]=] "NO_DIRETIVA")
verificar_par(parte_com_importacao
    [=[part of 'a.dart'; export 'b.dart'; part 'c.dart'; void f() {}]=]
    [=[part of; void ok() {}]=] "NO_DIRETIVA" "NO_FUNCAO")
verificar_par(typedef_antigo
    [=[typedef int F(int x); typedef G(int x); typedef H<T extends num>(T x);]=]
    [=[typedef int F;]=] "NO_TYPEDEF")
verificar_par(tipo_funcao_grupos
    [=[typedef F = void Function(int, [String]); typedef G = void Function(int, {required int x});
        typedef H = void Function([int]); typedef I = void Function({int x}); typedef R = ();]=]
    [=[typedef J = void Function(int, [String], {int x});]=] "NO_TYPEDEF" "NO_TIPO")
verificar_par(this_e_tearoff
    [=[void f() { var x = this; var y = this.m; var z = C.new; var w = new C.new();
        var u = C<T>.new; var v = new p.C<T>.named(); return; }]=]
    [=[void f() { var x = this.; return; }]=]
    "NO_NOME" "NO_ACESSO" "NO_CHAMADA" "NO_RETORNO")
verificar_par(elemento_nulo_assert
    [=[void f() { var x = [?a, if (c) b else d]; var y = {?k: v, k: ?v}; assert(true, 'm',); return; }]=]
    [=[void f() { assert(); return; }]=]
    "NO_COLECAO" "NO_COMANDO" "NO_RETORNO")
verificar_par(await_e_incremento
    [=[void f() async { var x = await e; var y = await -e; ++a; a++; --obj.x; return; }]=]
    [=[void f() { var x = ++1; return; }]=]
    "NO_OPERACAO" "NO_MODIFICADOR_FUNCAO" "NO_RETORNO")
verificar_par(extensao_anonima_operadores
    [=[extension on List<int> {} class C { int operator ~() => 0; int operator -() => 0;
        int operator [](int i) => i; void operator []=(int i, int v) {} }]=]
    [=[extension on {}]=] "NO_EXTENSAO" "NO_OPERADOR")
verificar_par(modificadores_de_classe
    [=[base mixin class M {} interface class I {} final class F {} sealed class S {}
        abstract base class A {} abstract mixin class AM {}
        class C<T extends num> = B<T> with M<T>, N implements I, J;]=]
    [=[class C = B;]=] "NO_CLASSE" "NO_APLICACAO_MIXIN")
verificar_par(padroes_constantes_e_resto
    [=[void f() { switch (v) { case true: case null: case #foo: case A.b: case const C():
        case const [1]: case const {1: 2}: case const (1 + 2): case -1: break; }
        [a, ...b, ...var c] = v; var (x?) = v; var (y!) = v; return; }]=]
    [=[void f() { var (a &&) = v; return; }]=]
    "NO_CASE" "NO_PADRAO" "NO_RETORNO")
verificar_par(deslocamento_separado
    [=[void f() { a >>>= b; a >>= c; var x = a >>> b; var y = a >> c; var z = a >= d; return; }]=]
    [=[void f() { a >>>= ; return; }]=]
    "NO_ATRIBUICAO" "NO_OPERACAO" "NO_RETORNO")
verificar_par(rotulos_e_assert
    [=[void f() { a: b: while (true) { break a; continue b; } return; }]=]
    [=[void f() { break; continue rotulo; assert(a, b, c); return; }]=]
    "NO_WHILE" "NO_COMANDO" "NO_RETORNO")
foreach(aspas IN ITEMS "'" "\"")
    foreach(delimitador IN ITEMS "${aspas}" "${aspas}${aspas}${aspas}")
        verificar_par("string_bruta_${delimitador}"
            "var x = r${delimitador}\${invalid.}${delimitador};"
            "var x = r${delimitador}sem fechamento" "NO_STRING")
        verificar_par("string_simples_${delimitador}"
            "var x = ${delimitador}$x${delimitador};"
            "var x = ${delimitador}sem fechamento" "NO_INTERPOLACAO")
        verificar_par("string_interpolada_${delimitador}"
            "var x = ${delimitador}a\${x}b\${y}c${delimitador};"
            "var x = ${delimitador}a\${x}b\${}c${delimitador};" "NO_INTERPOLACAO")
    endforeach()
endforeach()

foreach(op IN ITEMS "=" "*=" "/=" "~/=" "%=" "+=" "-=" "<<=" ">>>=" ">>=" "&=" "^=" "|=" "??=")
    verificar_par("atribuicao_${op}"
        "void f() { obj?.campo[i] ${op} v; }"
        "void f() { obj?.campo[i] ${op} ; }" "NO_ATRIBUICAO")
endforeach()
foreach(op IN ITEMS "*" "/" "~/" "%" "+" "-" "<<" ">>>" ">>" ">=" ">" "<=" "<" "==" "!=" "&" "^" "|" "&&" "||" "??")
    verificar_par("binario_${op}" "var x = a ${op} b;" "var x = a ${op};" "NO_OPERACAO")
endforeach()
function(verificar_seletor seletor categoria)
    verificar_par("seletor_${seletor}" "var x = obj${seletor};"
        "var x = obj${seletor}.;" "${categoria}")
endfunction()
verificar_seletor("!" NO_OPERACAO)
foreach(seletor IN ITEMS ".m" "?.m" "[i]" "?[i]" "<T>")
    verificar_seletor("${seletor}" NO_ACESSO)
endforeach()
foreach(seletor IN ITEMS "()" "<T>()")
    verificar_seletor("${seletor}" NO_CHAMADA)
endforeach()
