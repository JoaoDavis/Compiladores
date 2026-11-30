# Matriz de tipos e declarações de função Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #6: nós de tipo, parâmetros e corpo com faixas de origem; fechamento
genérico em `>>`/`>>>` sem confundir com operadores de deslocamento; e
diagnóstico com recuperação local pela API e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `typeAlias` moderno (`typedef Nome = tipo`) | `verificar_faixas_tipos_declarados` confere filhos `NO_NOME`/`NO_TIPO`, faixas de `Function` com parâmetros nomeados `required` e registro anotado. A CLI `--ast` exige `NO_TYPEDEF`, `NO_TIPO` e `NO_PARAMETRO` |
| `typeAlias` antigo (`functionTypeAlias`) e híbrido | `verificar_lacunas_matriz_tipos` confere `typedef int G(int x)` e `typedef pkg.Result<List<Box<T>>>? Legacy<T>(T x)` com retorno, genéricos, parâmetros e fechamento `>>>` no tipo. Matriz CLI `typedef_antigo` |
| `recordType` | API verifica `()`, campos nomeados `({int x, String name})` e mistura anotada. Matriz CLI `tipos` / `tipo_funcao_grupos` rejeita grupo vazio e misturas inválidas |
| `functionType` / `parameterTypeList` | API verifica listas posicionais, opcionais, nomeadas e aninhamento `Function` dentro de parâmetro nomeado. Mistura `[...]` e `{...}` na mesma lista é rejeitada com preservação de `void ok()` |
| `functionSignature`, getter e setter | `verificar_faixas_tipos_declarados` e `verificar_lacunas_matriz_tipos` conferem retorno genérico aninhado, `<T>`, lista formal, corpo em bloco ou seta, getter com tipo qualificado e setter tipado. CLI `--ast` cobre typedef antigo, variável tipada, acessores e deslocamento |
| Variáveis tipadas | API confere `Map<String, List<Box<int>>>` e `List<T> Function()?` em `NO_VARIAVEL` com faixa exata e sem `NO_OPERACAO` interno. CLI `--ast` exige `NO_VARIAVEL` e `NO_TIPO` |
| Fechamento genérico vs deslocamento | `verificar_genericos_e_deslocamento` e `verificar_lacunas_matriz_tipos` na mesma unidade: `List<Box<int>>` como `NO_TIPO` e `a >> b` / `a >>> c` como `NO_OPERACAO` com faixa do operador. CLI `--ast` exige ambos |
| Recuperação | `verificar_recuperacao_tipos_declarados` exige erros nas linhas 1–2 (`nome`, grupo vazio), typedefs recuperados e `void ok()` íntegro com `>>>` ainda operador. API também recupera `typedef Missing` e grupos mistos. CLI `--ast` marca `NO_TYPEDEF ... recuperado` e mantém `NO_FUNCAO` sem `recuperado` |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `typeAlias` | `typedef F = int Function(String x, {required int count});`, `typedef int G(int x);`, `typedef Legacy<T>(T x);` | `typedef Missing;`, `typedef F = int Function({required int});` |
| `recordType` | `()`, `(int, String)`, `({int x})`, `(@A int x, {String name})` | `({})`, `({int x}, String)` |
| `functionType` / grupos | `void Function()`, `void Function(int, [String?])`, `void Function({required int x})` | `void Function(int, [String], {int x})` |
| `type` com genéricos aninhados | `Map<List<Box<T>>>?`, `Outer<Middle<Inner>>`, `A<B<C<D>>>` | `Outer<Middle<Inner>>>` (fechamento a mais) |
| Assinaturas superiores | `Map<...>? make<T>(...) { ... }`, `pkg.T get item => x;`, `set item(T x) {}`, `external void f<T extends num>(T x);` | `external int f() {}`, `static int f() {}` no topo |
| Deslocamento na mesma unidade | `var y = a >> b; var z = a >>> c;` após tipos com `>>`/`>>>` de fechamento | Operandos ausentes (`a >> ;`) |

Cada fechamento genérico consome um único `>` do token `>`, `>>` ou `>>>`,
preservando o offset original; o restante do lexema permanece disponível como
operador em expressões. A cobertura sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
