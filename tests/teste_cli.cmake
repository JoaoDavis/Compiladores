set(entrada "${PASTA}/teste_cli.dart")

include("${CMAKE_CURRENT_LIST_DIR}/conformidade/teste_matriz.cmake")

set(trecho_guarda "when ok")
set(trecho_caso "_ ${trecho_guarda} => g()")
set(fonte "void f() { switch (v) { case [var x] when x > 0: var y = switch (x) { _ 1, ${trecho_caso} }; default: break; } }")
file(WRITE "${entrada}" "${fonte}")
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(FIND "${fonte}" "${trecho_caso}" inicio_caso)
string(LENGTH "${trecho_caso}" tamanho_caso)
string(LENGTH "${trecho_guarda}" tamanho_guarda)
math(EXPR fim_caso "${inicio_caso} + ${tamanho_caso}")
math(EXPR inicio_guarda "${inicio_caso} + 2")
math(EXPR fim_when "${inicio_guarda} + 4")
math(EXPR fim_guarda "${inicio_guarda} + ${tamanho_guarda}")
math(EXPR fim_padrao "${inicio_caso} + 1")
string(CONCAT ast_esperada
    "NO_CASE \\[${inicio_caso},${fim_caso}\\)[\r\n]+"
    " +NO_PADRAO \\[${inicio_caso},${fim_padrao}\\)[\r\n]+"
    " +NO_NOME [^\r\n]*[\r\n]+"
    " +NO_GUARDA \\[${inicio_guarda},${fim_guarda}\\) operador=\\[${inicio_guarda},${fim_when}\\)")
if(NOT status EQUAL 0
   OR NOT saida MATCHES "${ast_esperada}"
   OR NOT saida MATCHES "1 \\| 1 \\| => \\| Token esperado ausente"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao mostrou a AST recuperada e o diagnostico do switch: ${saida}")
endif()

file(WRITE "${entrada}" [=[
base mixin M<T> on B<T> implements I {}
abstract base mixin class MC {}
class C<T> = B<T> with M<T>;
enum E<T> { a, b<int>.new(1); const E.new(int v); }
extension <T> on List<T> { T get first => this[0]; }
extension Named on num { set scale(int v) {} int operator ~() => 0; }
extension type const Id.new(int value) implements I {
  Id.zero() : this.new(0);
  factory Id.copy(int v) = Other<int>.new;
  bool operator <(Id other) => value < other.value;
}
class D extends B with M implements I {
  D(this.x, {required this.y}) : this.x = x, assert(x > 0), super.new();
  final int x;
  void f(int a, [int b = 1]) {}
  int operator [](int i) => i;
  void operator []=(int i, int v) {}
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou declaracoes de tipo e membros: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_MIXIN \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CLASSE \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_APLICACAO_MIXIN \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ENUM \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ENTRADA_ENUM \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_EXTENSAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_EXTENSAO_TIPO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_REPRESENTACAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CONSTRUTOR \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FACTORY \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_OPERADOR \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_INICIALIZADOR \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_REDIRECIONAMENTO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_MEMBRO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_PARAMETRO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou declaracoes de tipo e membros: ${saida}")
endif()

file(WRITE "${entrada}" [=[
class C {
  C() : x = ;
  int get ok => 1;
}
class D { int operator ++(int n) => n; }
mixin M on A {}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "2 \\| ; \\| expressao \\| Expressao esperada"
   OR NOT saida MATCHES "5 \\| \\+\\+ \\| operador declaravel \\| Operador invalido"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou os membros com erro: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT saida MATCHES "2 \\| ; \\| expressao \\| Expressao esperada"
   OR NOT saida MATCHES "5 \\| \\+\\+ \\| operador declaravel \\| Operador invalido"
   OR NOT saida MATCHES "NO_CONSTRUTOR \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_INICIALIZADOR \\[[0-9]+,[0-9]+\\)[^\r\n]*recuperado"
   OR NOT saida MATCHES "NO_MEMBRO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_MEMBRO \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_OPERADOR \\[[0-9]+,[0-9]+\\)[^\r\n]*recuperado"
   OR NOT saida MATCHES "NO_MIXIN \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_MIXIN \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou membros mantendo getter e mixin: ${saida}")
endif()

set(padrao_diagnosticos "Linha \\| Encontrado \\| Esperado \\| Mensagem[^\r\n]*[\r\n]+(.|\n)*")

file(WRITE "${entrada}" [=[
void f() async* {
    { var local = 1; }
    late final int n = 1;
    int local(int x) { return x; }
    if (ok) f(); else g();
    for (;;) break;
    await for (var x in xs) continue;
    while (ok) break;
    do {} while (ok);
    switch (v) { case 1: break; alvo: case 2: continue alvo; default: ; }
    try { throw erro; } catch (e) { rethrow; } finally {}
    assert(ok);
    yield* xs;
    print(1);
    return;
}
void g() { break ausente; continue; rethrow; }
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou comandos no corpo da funcao: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_BLOCO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_IF \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FOR \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_WHILE \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_SWITCH \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_TRY \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_COMANDO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou categorias de comandos: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var x = ;
    switch (v) { case 1: ); alvo: case 2: break; }
    return;
}
if (ok) {}
void g() {}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n2 *\\| ; \\| expressao \\| Expressao esperada"
   OR NOT diagnosticos MATCHES "\n3 *\\| \\) \\| expressao \\| Expressao esperada"
   OR NOT diagnosticos MATCHES "\n6 *\\| if \\| declaracao"
   OR diagnosticos MATCHES "\n[457] *\\|")
    message(FATAL_ERROR "CLI nao diagnosticou ou recuperou comandos invalidos: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_SWITCH \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_RECUPERADO \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou comandos preservando retorno e g: ${saida}")
endif()

file(WRITE "${entrada}" [=[
var lista = const <int>[?valor, ...itens, ...?outros, if (ok) 1 else 2, for (;;) 3];
var conjunto = <int>{4};
var mapa = <String, int>{'a': 5, ?chave: 6, 'b': ?v, ?k: ?w, await for (x in xs) x: 7};
var registro = const (1, nome: (2,));
var vazias = '''';
var texto = '$nome' r'${} $$' "$nome ${nome}" '$nome ${nome}' '$prefixo ${/* abre */
  f({'chave': "interno ${'}'}"}) /* } */
}';
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou colecoes, registros ou strings validos: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_COLECAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_REGISTRO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_STRING \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_INTERPOLACAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_EXPRESSAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_IF \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FOR \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_LITERAL \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou colecoes, registros, strings ou interpolacao: ${saida}")
endif()

file(WRITE "${entrada}" [=[
var lista = [... ];
var mapa = {chave: };
var registro = (campo: );
var texto = '${1; f("${nome}")}';
var bruto = r'${} $$';
var invalido = '$1';
var incompleto = '${';
var continua = (4,);
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT saida MATCHES "INTERPOLACAO_INVALIDA" OR NOT saida MATCHES "INTERPOLACAO_NAO_TERMINADA"
   OR NOT diagnosticos MATCHES "\n1 *\\|[^\n]*Expressao esperada"
   OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Expressao esperada"
   OR NOT diagnosticos MATCHES "\n3 *\\|[^\n]*Expressao esperada"
   OR NOT diagnosticos MATCHES "\n4 *\\|[^\n]*Fim da interpolacao esperado"
   OR diagnosticos MATCHES "\n[567] *\\|")
    message(FATAL_ERROR "CLI nao diagnosticou ou recuperou literais malformados: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n1 *\\|"
   OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR NOT diagnosticos MATCHES "\n3 *\\|"
   OR NOT diagnosticos MATCHES "\n4 *\\|"
   OR diagnosticos MATCHES "\n[567] *\\|"
   OR NOT saida MATCHES "NO_COLECAO \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_REGISTRO \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_STRING \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_REGISTRO \\[[0-9]+,[0-9]+\\)\n")
    message(FATAL_ERROR "CLI --ast nao recuperou literais malformados: ${saida}")
endif()
foreach(expressao
        "a ? b : c" "throw obj..f()" "obj?..x..save()" "a?[i]"
        "f<int>(name: x)" "new C<int>.new(x: 1)" "C.new" "#[]="
        "await.C<int>.new()" "p.when<int>.new" "p.get()" "throw (a++).x"
        "(a, name: b)" "<int>[1, ...xs]" "{'a': 1}"
        "switch (v) { _ => 1 }" "switch (v) { {items?[i]: x} => x }"
        "switch (v) { x as void => x, T? y => y, (int,int) r => r }"
        "switch (v) { x? when ok => x, C.x when ok => v }"
        "(int x) => x + 1" "await f()"
        "(@A p.T a, T? b, (int,int) c) => a" "<@A T extends num>(T x) => x"
        "(T Function()) => x" "(late T x) => x"
        "flag ? [for (var x in obj..items) x] : []"
        "[for (@A p.T x = item; ok; next()) x]"
        "[for (var p.Ponto<int>(:x) = ponto; ok; next()) x]"
        "[for (var Function(:x) in itens) x]")
    file(WRITE "${entrada}" "void f() { var x = ${expressao}; }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
        message(FATAL_ERROR "CLI rejeitou expressao valida ${expressao}: ${saida}")
    endif()
endforeach()

file(WRITE "${entrada}" [=[
void f() {
    var a = (required x) => x;
    var b = (p.T x) => x;
    var c = <T extends void>() => x;
    var d = <@A T>(T x) => x;
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Required exige parametro nomeado"
   OR NOT diagnosticos MATCHES "\n4 *\\|[^\n]*Limite invalido no parametro de tipo"
   OR diagnosticos MATCHES "\n[35] *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou apos assinatura invalida: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = switch (v) { [x: y] => x };
    var b = switch (v) { x? when ok => x };
    var c = switch (v) { [var [x]] => x };
    var d = switch (v) { x as void Function()? => x };
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Campo nomeado invalido"
   OR NOT diagnosticos MATCHES "\n4 *\\|[^\n]*Modificador exige variavel"
   OR diagnosticos MATCHES "\n[35] *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou apos padrao invalido: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var (x, y) = v;
    final [a, b, ...var rest] = pares;
    [x, y] = v;
    Point(x: a, b) = value;
    if (v case int n when n > 0) f();
    for (@m var (p, q) in xs) break;
    switch (v) {
        case == 0: break;
        case [var x] when x > 0: break;
        case C(:var f): break;
        default: ;
    }
    var r = switch (v) {
        true => 1,
        x as T? => x,
        y? => y,
        z! => z,
        > 0 && < 10 => 2,
        == 1 || == 2 => 4,
        _ when ok => 3,
    };
    return;
}
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_PADRAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_GUARDA \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_SWITCH \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CASE \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_IF \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FOR \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ATRIBUICAO \\[[0-9]+,[0-9]+\\) operador="
   OR NOT saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou padroes, guardas e switch: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    switch (v) {
        case [var x] when : break;
        case 2: break;
        default: ;
    }
    var y = switch (v) {
        _ 1,
        _ when ok => g()
    };
    [a, b] += v;
    return;
}
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n3 *\\| : \\| expressao \\| Expressao esperada"
   OR NOT diagnosticos MATCHES "\n8 *\\| 1 \\| => \\| Token esperado ausente"
   OR NOT diagnosticos MATCHES "\n11 *\\| \\+= \\| expressao atribuivel \\| Lado esquerdo invalido"
   OR NOT saida MATCHES "NO_GUARDA \\[[0-9]+,[0-9]+\\)[^\r\n]*recuperado"
   OR NOT saida MATCHES "NO_CASE \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_CASE \\[[0-9]+,[0-9]+\\) recuperado[\r\n]+ +NO_PADRAO \\[[0-9]+,[0-9]+\\)[\r\n]+ +NO_LITERAL"
   OR NOT saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou casos de padrao preservando retorno: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = [for (obj.item in itens) item];
    var b = [for (var Ponto(:x) in itens) x];
    var c = [if (v case {...var x}) x];
    var d = [if (v case [...var x]) x];
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Variavel de for-in invalida"
   OR NOT diagnosticos MATCHES "\n4 *\\|[^\n]*Resto de mapa nao admite padrao"
   OR diagnosticos MATCHES "\n[35] *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou erro em elemento de colecao: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = p.get<int>.new();
    var b = p.when<int>.new();
    var c = throw value++.member;
    var d = throw (value++).member;
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Construtor exige nome de tipo"
   OR NOT diagnosticos MATCHES "\n4 *\\|[^\n]*Seletor apos incremento"
   OR diagnosticos MATCHES "\n[35] *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou apos construtor ou throw invalido: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = flag ? values?[i] : b ? [c, d] : e;
    var b = flag ? [i, j] + values?[0] : c;
    var c = value is T ? [i] : other;
    var d = new p.C.new();
    var e = -super ?? fallback;
    var g = flag ? [i] + f<T,U> : other;
    var h = flag ? [i] is T? ?? fallback : other;
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou condicionais, construtor qualificado ou operador unario: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = obj..x.new();
    var b = flag ? [c, d] : e;
    var c = new A.B.C.D();
}
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "2 *\\|[^\n]*Construtor exige nome de tipo"
   OR NOT saida MATCHES "4 *\\|[^\n]*Qualificacao de construtor invalida"
   OR diagnosticos MATCHES "\n3 *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao preservou as linhas de diagnostico e a recuperacao: ${saida}")
endif()

foreach(expressao "a.[b]" "a.this" "a?.new" "a().new" "#=" "a++.x" "a++<T>" "a..x++" "super" "super<T>" "C.new = b" "C<T>.new++" "!super" "super ?? a" "super?.a" "a is void" "a as void" "const [a] = b" "[a + b] = value" "[a as T as U] = value" "f<T,>()" "f<List<T,>>()" "<T,>[]" "a ? : c" "throw" "f(name:)" "switch (v) { _ 1 }" "new C" "() sync => 1" "() async* => 1" "(a) += b" "[a, b] += c")
    file(WRITE "${entrada}" "void f() { var x = ${expressao}; print(1); }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
        message(FATAL_ERROR "CLI aceitou expressao invalida ${expressao}: ${saida}")
    endif()
endforeach()
file(WRITE "${entrada}" "void f() {\n    var a = -super<T>;\n    var b = -super<T> > x;\n    var c = ~super<T>[0];\n}\n")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR NOT diagnosticos MATCHES "\n4 *\\|"
   OR diagnosticos MATCHES "\n3 *\\|"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou seletores genericos apos prefixo: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var a = #void; var b = #[]=; var c = () sync* { yield 1; }; var d = f<T>[0]; var r = (x: 1,); var xs = [1, ...?ys, if (ok) 2 else 3]; var empty = <int>[]; var typed = f<int Function({required String name})>(); var obj = new C<int>.new(); var s = 'a $x \${y} $z'; Point(x: a) = value; [x && y || z] = value; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou simbolo ou funcao valida: ${saida}")
endif()
file(WRITE "${entrada}" [=[
class async {}
void sync(async x) {}
void f() async => await g();
void g() sync* { yield* xs; }
void h() async /* marcador */ * { await for (var x in xs) yield x; }
void lista() sync* { var g = () async => await h(); var s = () sync* { yield 2; }; yield 1; }
void comum() { yield !g(); var l = [await for (x in xs) x]; }
void nomes() { var await = 1; var yield = await; yield = 2; }
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_MODIFICADOR_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_OPERACAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_COMANDO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FOR \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CLASSE \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ATRIBUICAO \\[[0-9]+,[0-9]+\\) operador="
   OR NOT saida MATCHES "NO_COLECAO \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou funcoes assincronas e geradores: ${saida}")
endif()

file(WRITE "${entrada}" "void f() async => await g();")
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_MODIFICADOR_FUNCAO \\[9,14\\)"
   OR NOT saida MATCHES "NO_OPERACAO \\[18,27\\) operador=\\[18,23\\)")
    message(FATAL_ERROR "CLI nao preservou as faixas de async e await: ${saida}")
endif()

file(WRITE "${entrada}" "void f() sync* { yield* xs; } void g() async* { await for (var x in xs) yield x; }")
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_MODIFICADOR_FUNCAO \\[9,14\\)"
   OR NOT saida MATCHES "NO_COMANDO \\[17,27\\) operador=\\[17,23\\)"
   OR NOT saida MATCHES "NO_MODIFICADOR_FUNCAO \\[39,45\\)"
   OR NOT saida MATCHES "NO_FOR \\[48,80\\) operador=\\[48,53\\)")
    message(FATAL_ERROR "CLI nao preservou as faixas dos geradores: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() async;
void g() sync* => 1;
void h() sync { }
void ok() { var await = 1; yield = 2; }
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT saida MATCHES "corpo de funcao modificada"
   OR NOT saida MATCHES "Gerador exige corpo em bloco"
   OR NOT saida MATCHES "Gerador sincrono exige asterisco"
   OR NOT diagnosticos MATCHES "\n1 *\\|"
   OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR NOT diagnosticos MATCHES "\n3 *\\|"
   OR diagnosticos MATCHES "\n4 *\\|"
   OR NOT saida MATCHES "NO_MODIFICADOR_FUNCAO \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_ATRIBUICAO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_ATRIBUICAO \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou corpos malformados preservando ok: ${saida}")
endif()

file(WRITE "${entrada}" "void f() async* { yield; print(1); return; }")
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" TIMEOUT 10
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status STREQUAL "0" OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT saida MATCHES "Expressao esperada"
   OR NOT saida MATCHES "NO_COMANDO \\[[0-9]+,[0-9]+\\)[^\r\n]*recuperado"
   OR NOT saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_RETORNO \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou yield incompleto preservando retorno: ${saida}")
endif()

file(WRITE "${entrada}" "void f() { var await = 1; var yield = await; yield = 2; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou identificadores contextuais: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var a = x is List<T?> && ok; var b = x is void Function(int) ? y : z; var c = flag ? x is T? : y; var d = x is T? ..method(); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou tipos anulaveis ou condicional: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var a = x is T + y; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI aceitou operador apos teste de tipo: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var xs = [if (obj case int x when x > 0) x]; var y = switch (obj) { _ when (a) => (b) => c }; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou guardas em expressoes: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var xs = [if (obj case int x when ) x]; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Expressao esperada" OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao diagnosticou guarda incompleta: ${saida}")
endif()
file(WRITE "${entrada}" "void f() async { var await = 1; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI aceitou await como nome em corpo assincrono: ${saida}")
endif()
file(WRITE "${entrada}" "void f() { var x = const (a); print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Registro constante esperado"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI aceitou agrupamento constante: ${saida}")
endif()

file(WRITE "${entrada}" "void f() { var x = const (a,); var s = 'a' 'ola $nome'; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou registro constante ou strings adjacentes: ${saida}")
endif()

file(WRITE "${entrada}" [=[
typedef F = int Function(String x, {required int count});
typedef R = (@A int x, {String name});
typedef pkg.Result<List<Box<T>>>? Legacy<T>(T x);
Map<List<Box<int>>>? make<T>(T x, [F? f]) => x >>> 2 >> 1;
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou tipos de funcao e registro: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_TYPEDEF \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_TIPO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_PARAMETRO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_OPERACAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou tipos, parametros e deslocamento: ${saida}")
endif()

file(WRITE "${entrada}" [=[
typedef F = int Function({required int});
typedef R = ({});
Map<List<Box<int>>>? ok() => a >>> b;
]=])
execute_process(COMMAND "${PROGRAMA}" "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n1 *\\|[^\n]*nome"
   OR NOT diagnosticos MATCHES "\n2 *\\|[^\n]*Grupo de tipos vazio"
   OR diagnosticos MATCHES "\n3 *\\|")
    message(FATAL_ERROR "CLI nao recuperou tipos invalidos: ${saida}")
endif()

execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n1 *\\|"
   OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR diagnosticos MATCHES "\n3 *\\|"
   OR NOT saida MATCHES "NO_TYPEDEF \\[[0-9]+,[0-9]+\\) recuperado"
   OR NOT saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\) recuperado")
    message(FATAL_ERROR "CLI --ast nao recuperou typedefs mantendo a funcao: ${saida}")
endif()

file(WRITE "${entrada}" [=[
typedef int G(int x);
Map<String, List<Box<int>>> cache;
pkg.T get item => x;
set item(T x) {}
void f() { var y = a >> b; var z = a >>> c; }
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}" RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_TYPEDEF \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_VARIAVEL \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_FUNCAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_TIPO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_OPERACAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou assinaturas, variaveis tipadas e deslocamento: ${saida}")
endif()

set(operadores "*" "/" "~/" "%" "+" "-" "<<" ">>" ">>>"
    "&" "^" "|" "<" ">" "<=" ">=" "==" "!=" "&&" "||" "??"
    "=" "*=" "/=" "~/=" "%=" "+=" "-=" "<<=" ">>=" ">>>="
    "&=" "^=" "|=" "??=" "> =" "> /* separador */ >" ">> >" "> > =" "> >> =")
foreach(operador IN LISTS operadores)
    file(WRITE "${entrada}" "void f() { a ${operador} b; }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}"
        RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
        message(FATAL_ERROR "CLI rejeitou operador ${operador}: ${saida}")
    endif()
    file(WRITE "${entrada}" "void f() { a ${operador} ; print(1); }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}"
        RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Expressao esperada"
       OR NOT saida MATCHES "Resultado: sintaxe invalida")
        message(FATAL_ERROR "CLI aceitou operando ausente para ${operador}: ${saida}")
    endif()
endforeach()

file(WRITE "${entrada}" "void f() {\n var a = x > > ;\n obj..value >> = n;\n var b = y > = ;\n}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "2 \\| [^\n]*Expressao esperada"
   OR NOT saida MATCHES "4 \\| [^\n]*Expressao esperada"
   OR saida MATCHES "3 \\| [^\n]*(Expressao esperada|Token esperado ausente)"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou os operadores separados: ${saida}")
endif()

file(WRITE "${entrada}"
    "void f() { var x = f<T>>>> b; var s = #> > >; var y = switch (v) { > = 0 => x }; var r = f<Function<T>(T), await, yield>(); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI rejeitou operadores ou tipos em seletores: ${saida}")
endif()

foreach(expressao "a is ! T > = b" "a is T? ?" "a is p.q.T" "f<void? Function()>()")
    file(WRITE "${entrada}" "void f() { var x = ${expressao}; print(1); }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}"
        RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
        message(FATAL_ERROR "CLI aceitou expressao de tipo invalida ${expressao}: ${saida}")
    endif()
endforeach()

foreach(expressao "this = 1" "++this" "obj..method() = 1")
    file(WRITE "${entrada}" "void f() { ${expressao}; print(1); }")
    execute_process(COMMAND "${PROGRAMA}" "${entrada}"
        RESULT_VARIABLE status OUTPUT_VARIABLE saida)
    if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
        message(FATAL_ERROR "CLI aceitou alvo invalido ${expressao}: ${saida}")
    endif()
endforeach()

file(WRITE "${entrada}"
    "void f() { var x = f<int> + 1; var y = a < b && c > -d; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI confundiu tipos genericos e comparacoes: ${saida}")
endif()

file(WRITE "${entrada}" "void main() { new C; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Token esperado ausente"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI aceitou construtor sem argumentos: ${saida}")
endif()

file(WRITE "${entrada}" "void main() {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Linha \\| Tipo \\| Lexema"
   OR NOT saida MATCHES "Linha \\| Encontrado \\| Esperado \\| Mensagem"
   OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "Linha \\| Codigo \\| Encontrado \\| Mensagem"
   OR NOT saida MATCHES "Nenhum erro semantico"
   OR NOT saida MATCHES "Resultado: semantica valida")
    message(FATAL_ERROR "CLI nao apresentou as tabelas e o resumo esperados: ${saida}")
endif()

file(WRITE "${entrada}" "void main( {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "\\| \\) \\| Token esperado ausente"
   OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR saida MATCHES "Nenhum erro semantico"
   OR saida MATCHES "Resultado: semantica")
    message(FATAL_ERROR "CLI nao diagnosticou o fechamento ausente: ${saida}")
endif()

file(WRITE "${entrada}" "§ void main() {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "CARACTERE_INVALIDO"
   OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR saida MATCHES "Nenhum erro semantico"
   OR saida MATCHES "Resultado: semantica")
    message(FATAL_ERROR "CLI nao preservou o erro lexico: ${saida}")
endif()

file(WRITE "${entrada}"
    "import 'a.dart' as a show Item; class C<T> { final int x; const C(this.x); } void main() { Map<String, List<int>> x = {}; var y = a >> b; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI nao aceitou construcoes Dart validas: ${saida}")
endif()

file(WRITE "${entrada}" "void main() { var x = ; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Expressao esperada"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao recuperou o erro na expressao: ${saida}")
endif()

file(WRITE "${entrada}"
    "void main() { var x = a | b == c; obj?..items[0]..save(); a = b = c; }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI nao aceitou precedencia e cascatas: ${saida}")
endif()

file(WRITE "${entrada}" "void main() { obj..; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Seletor de cascata esperado"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao diagnosticou a cascata malformada: ${saida}")
endif()

file(WRITE "${entrada}" "void main() { obj..x?..y; print(1); }")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Cascata nula apenas na primeira secao"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI aceitou a segunda cascata nula: ${saida}")
endif()

file(WRITE "${entrada}"
    "part of 'pacote.dart'; import 'a.dart' if (dart.library.io == 'true') 'b.dart';")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI nao aceitou as diretivas validas: ${saida}")
endif()

file(WRITE "${entrada}"
    "import 'a.dart' if (dart..io) 'b.dart'; void ok() {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao diagnosticou a condicao de URI: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = flag ? values?[i] : b ? [c, d] : e;
    var b = a is! T;
    var c = a as T ?? b;
    Point(x: a) = value;
    var d = throw obj..f();
}
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe valida"
   OR NOT saida MATCHES "NO_CONDICIONAL \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ACESSO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_COLECAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_OPERACAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_ATRIBUICAO \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_PADRAO \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_CASCATA \\[[0-9]+,[0-9]+\\) operador=\\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao mostrou condicionais, tipos, padrao ou throw: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    var a = flag ? obj..x : e;
    print(1);
    f(name:);
    continua(1);
}
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR NOT diagnosticos MATCHES "\n4 *\\|"
   OR diagnosticos MATCHES "\n[35] *\\|"
   OR NOT saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\)"
   OR NOT saida MATCHES "NO_PARAMETRO \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao recuperou condicional nem argumento nomeado: ${saida}")
endif()

file(WRITE "${entrada}" [=[
void f() {
    obj..x! = v;
    obj..x++;
    f(x + 1) = value;
    print(1);
}
]=])
execute_process(COMMAND "${PROGRAMA}" --ast "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
string(REGEX MATCH "${padrao_diagnosticos}" diagnosticos "${saida}")
if(NOT status EQUAL 0 OR NOT saida MATCHES "Resultado: sintaxe invalida"
   OR NOT diagnosticos MATCHES "\n2 *\\|"
   OR NOT diagnosticos MATCHES "\n3 *\\|"
   OR NOT diagnosticos MATCHES "\n4 *\\|"
   OR diagnosticos MATCHES "\n5 *\\|"
   OR NOT saida MATCHES "NO_CHAMADA \\[[0-9]+,[0-9]+\\)")
    message(FATAL_ERROR "CLI --ast nao recuperou atribuicoes e cascatas invalidas: ${saida}")
endif()
