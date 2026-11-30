# Matriz de expressões Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #5: relações na AST, interpretação por lexema e contexto sem alterar a
posição original, e diagnóstico com recuperação local pela API e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| Operadores binários e de atribuição | `verificar_operadores_binarios` verifica os 35 operadores, operandos, categoria e faixa na API; a matriz verifica pares dos 21 operadores binários e dos 14 de atribuição, incluindo a rejeição de pares relacionais ou de igualdade não associativos. `verificar_operadores_maior_separados` cobre precedência, faixas e recuperação com `>` e `=` em tokens separados. `verificar_lacunas_matriz_expressoes` confere `a.x += b` e `obj?.campo[i] += v`. A CLI verifica operandos presentes e ausentes, inclusive dois erros separados por uma cascata válida, e `--ast` recupera atribuições inválidas a seletor |
| Condicional | Associação à direita, atribuição no ramo falso e cascata agrupada no ramo verdadeiro. A API distingue índice nulo de ramo com lista e verifica a faixa da lista. A CLI `--ast` confere `NO_CONDICIONAL` com índice nulo e lista, e recupera `flag ? obj..x : e` antes de `print(1)` |
| `throw` | Operando composto, cascata, condicional, posição inválida em operando binário e recuperação na API. A CLI `--ast` aceita `throw obj..f()` e recupera após `throw value++.member` |
| Incremento | Nomes, acessos, `++super.x`, `a[0]++` e `++obj.x` com faixas; literal, coleção, agrupamentos e seletor após incremento inválidos. A CLI rejeita `a++.x` e `a++<T>` |
| Instanciação explícita | `verificar_designacoes_instanciacao` e `verificar_construtor_new_generico` conferem AST e faixas de `new p.C()`, `new p.C.named(...)`, `const C<int>.new(...)`, `new C<int>.new(...)` (genérico) e tearoff `p.C<int>.new`. API e CLI rejeitam designação com quatro segmentos e `new C` sem argumentos |
| Cascatas e seletores | `verificar_cadeia_de_cascatas` e `verificar_seletores_em_cascata` cobrem `obj?..items[0]..save()` e `obj..[0]..f().x += a` com filhos e faixas. API e CLI rejeitam `obj..x.new()`, `obj..x! = v`, `obj..x++` e `obj..x?..y`, com recuperação na declaração seguinte |
| Primárias, literais, funções e `switch` | API verifica categorias, faixas e linhas de literais, campos nomeados de registros e estrutura de parâmetros em funções anônimas. API e CLI cobrem parâmetros qualificados, anuláveis e de registro, assinaturas genéricas anotadas e recuperação de assinaturas inválidas. Combinações aninhadas adicionais estão na [matriz geral](matriz-dart-3.6.md) |
| Strings adjacentes e registros constantes | API verifica interpolação em segmento adjacente, mistura de `$nome` e `${expressão}` com faixas e registros constantes; CLI verifica aceitação e rejeição de `const (a)` e diagnósticos de interpolação malformada |
| Símbolos e funções anônimas | API e CLI verificam `#void`, `#[]=`, `#>>>`, deslocamento separado em `#> > >` e gerador `sync*`. Rejeitam `#=`, `sync =>` e `async* =>` |
| Seletores e atribuições compostas | API e CLI rejeitam `a.[b]`, seletor após incremento, atribuição composta a padrão e `f(x + 1) = value`, com recuperação aninhada em `verificar_recuperacao_cascata_e_atribuicao` e na CLI `--ast` |
| Seletores após argumentos de tipo | API verifica `f<T>[0]` e sua AST, acesso nulo, asserção e cascata; rejeita `a++<T>`. API e CLI verificam o fechamento genérico antes de operadores com `>`. A API confere as faixas e os filhos de `f<T>> b` e `f<T>>>> b` |
| Argumentos nomeados | API verifica lista, associação entre nome e valor, faixas e recuperação; CLI `--ast` cobre valor ausente com retomada em `continua(1)` |
| Atribuição de padrões | API verifica padrões de lista, mapa, registro e objeto, inclusive tipo qualificado, argumentos de função e campo abreviado; CLI `--ast` confere `Point(x: a) = value` com `NO_ATRIBUICAO` e `NO_PADRAO` |
| Operadores de tipo | API verifica `is!`, `as`, tipos anuláveis aninhados, condicionais e precedência. CLI `--ast` mostra faixas de `a is! T` e `a as T ?? b`. API e CLI rejeitam relação após `is !`, nulabilidade repetida e tipo com três segmentos |
| Unários e `super` | API verifica `++super.x`, `-super.x`, `super.f()`, precedência de prefixos e pós-fixos e formas inválidas de `super`. API e CLI verificam `-super ?? fallback` |
| `await` e `yield` contextuais | API e CLI verificam nomes em corpos síncronos (`await.C<int>.new()`), `await f<T>[0]` em corpo assíncrono com faixas, rejeição em corpos assíncronos indevidos e restauração em funções aninhadas. Cobertura certificadora de marcadores e geradores na [matriz de funções](matriz-funcoes.md) |
| Guardas em coleções e `switch` | API verifica filhos, faixas, funções em guardas e aninhamento. API e CLI distinguem guarda de variável tipificada e retomam a análise após erros. Combinações adicionais estão na matriz geral |
| Laços em coleções e padrões | API verifica filhos e faixas de `for-in` com anotação, tipo anulável e iterável. API e CLI verificam inicializadores, padrões de objeto e retomada após erros. Combinações aninhadas adicionais estão na matriz geral |

A API diferencia `-super<T> > a` de um seletor genérico ao conferir a
comparação e seus operandos. Também verifica a chamada em `-super<T>()` e o
seletor após agrupamento em `(-super)<T>`. A CLI diagnostica `-super<T>` e
`~super<T>[0]` nas respectivas linhas e recupera a declaração válida entre elas.

Os testes exercitam `p.when<int>.new()` como chamada de construtor e rejeitam
`p.get<int>.new()`, pois `get` pode nomear um membro, mas não um tipo nessa
produção. A CLI verifica as linhas dos diagnósticos e a retomada na declaração
seguinte. O lexer classifica `augment` como `IDENTIFICADOR`, mas a gramática
o admite como identificador embutido. O parser preserva o token e interpreta
seu lexema para aceitar `p.augment()` e rejeitar `augment.new()`.

A API e a CLI distinguem `throw (value++).member` de
`throw value++.member`. A API também verifica a rejeição do seletor após
incremento em funções de seta, atribuições e condicionais, e confirma a
recuperação do argumento seguinte pela sua faixa na AST.

As produções `castPattern` e `typeCast` têm regras diferentes para o tipo.
A API confere `x as void` e `x as void Function()?` em padrões, incluindo
o lexema do operador, a faixa e os filhos. Para `x as void` fora de padrão,
a CLI continua exigindo um tipo aceito por `typeNotVoid`. Padrões constantes
qualificados admitem identificadores embutidos no último segmento, como
`p.get`, e rejeitam seu uso como prefixo, como em `p.get.new`.

Foi executada uma comparação de validade de 4.950 entradas, incluindo
operadores, atribuições, seletores, símbolos, coleções, registros, funções e
padrões. O parser ANTLR 4.9.3 gerado da gramática fixada e a API C
concordaram em todas as entradas do corpus.
O [procedimento de reprodução](../tools/conformidade/README.md) e o corpus estão
versionados; o comparador também verifica invariantes de faixas e recuperação
nas ASTs válidas. A cobertura sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md) da issue #12.

## Alternativas confrontadas com a gramática

Os pares abaixo exemplificam as produções exercitadas no corpus de validade. As verificações
de estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

| Produção | Aceita | Rejeita |
|---|---|---|
| `expression`, atribuição | `a = b = c`, `a.x += b`, `[a,b] = value` | `f(x + 1) = b`, `[a,b] += c` |
| `expressionWithoutCascade` em seção e condicional | `obj..x = throw e`, `obj..x = (obj..y)`, `flag ? (obj..x) : a` | `obj..x =`, `flag ? obj..x : a` |
| `conditionalExpression` e operadores não associativos | `flag ? a : b = c`, `a + b is T` | `a < b < c`, `a is T + b` |
| `unaryExpression` e `postfixExpression` | `-super.x`, `++a.x`, `a[0]++`, `(a++).x` | `++1`, `a++.x`, `!super` |
| `selector`, `assignableSelector`, `arguments` | `a?[0]`, `obj?.x`, `f<T>!`, `f<T>(a, name:b)` | `a.[b]`, `f<T,>()`, `f(name:)` |
| `cascade`, `cascadeSelector` e `cascadeSectionTail` | `obj?..x..y`, `obj..[0]`, `obj..f().x += a` | `obj..x?..y`, `obj..x++`, `obj..x! = v` |
| `newExpression`, `constObjectExpression`, invocação e referência de construtor | `new p.C<T>.named()`, `const C<T>.new()`, `C<T>.new` | `new C`, `const C<T,>()`, `C.new++` |
| `listLiteral`, `setOrMapLiteral`, `element` | `<int>[...?a]`, `{?a:?b}`, `[if (a) b else c]`, `[for (var x in xs) x]` | `<int>[...]`, `{a,,b}`, `[for (obj.item in itens) item]` |
| `recordLiteral`, `recordField` | `()`, `(a,)`, `(name:a)`, `const (a,name:b)` | `(,)`, `(name:)`, `const (a)` |
| `stringLiteral`, `numericLiteral`, `symbolLiteral` | `'a' '${x}' 'b'`, `0xFF_01`, `1e-2`, `#void`, `#[]=` | `'${}'`, `1e+`, `#=` |
| `functionExpression` e `functionPrimary` | `(T? x) => x`, `<@A T>() => x`, `() async => x`, `() sync* { yield x; }` | `() sync => x`, `() async* => x`, `(required x) => x`, `<T extends void>() => x` |
| `switchExpression`, `guardedPattern` e `castPattern` | `switch (v) { x? when ok => x }`, `switch (v) { x as void => x }` | `switch (v) { [x: y] => x }`, `switch (v) { var x when => x }` |

A gramática lê `>` e `=` como símbolos separados nas produções de relação,
deslocamento e atribuição composta. O lexer também produz formas compactas
como `>>=`. Em expressões, o parser aceita as duas formas e a faixa do
operador vai do primeiro ao último símbolo, incluindo espaços ou comentários
entre eles. O mesmo reconhecimento é usado em símbolos e padrões relacionais.
Cada fechamento genérico consome um único `>`, e os caracteres restantes do
token podem iniciar uma comparação ou um deslocamento.
