# Matriz de funções assíncronas e geradores Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #11: marcadores `async`, `async*` e `sync*` com faixas na AST; `await`,
`await for`, `yield` e `yield*` nas posições gramaticais permitidas;
classificação contextual de `async`, `sync`, `await` e `yield`; e recuperação
de formas estruturalmente proibidas pela API e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `functionBody` com `async` / seta | `verificar_lacunas_matriz_funcoes` confere `NO_FUNCAO`→`NO_MODIFICADOR_FUNCAO`→corpo (`NO_BLOCO` ou expressão), sem filhos no modificador, e `await` unário como `NO_OPERACAO` com faixa de operador. Par CLI `funcoes`; CLI `--ast` exige `NO_MODIFICADOR_FUNCAO` e `NO_OPERACAO` |
| `functionBody` com `async*` / `sync*` | API confere marcador completo inclusive com comentários (`async /* … */ *`), `yield`/`yield*` com faixa do operador e filho expressão. Pares `funcoes` / CLI `--ast` com `NO_COMANDO` operador |
| `awaitExpression` / incrementos | API e par `await_e_incremento` cobrem `await e`, `await -e` e `++`/`--`; literal após incremento é erro. CLI `--ast` exige `NO_OPERACAO` |
| `forStatement` com `await for` | API confere faixa do prefixo `await` e filhos do laço. Par `funcoes`; CLI `--ast` exige `NO_FOR` com operador |
| `yieldStatement` / `yieldEachStatement` | API verifica operador `yield`/`yield*` (com comentários) e recuperação de `yield;` incompleto preservando `print`/`return`. CLI `--ast` marca `NO_COMANDO` recuperado e mantém `NO_CHAMADA`/`NO_RETORNO` |
| `functionExpression` / `functionPrimary` | API e CLI `--ast` cobrem `() async => await h()` e `() sync* { yield … }`; API rejeita `() sync { }` e `() async* => …`. Pares e foreach de expressões rejeitam `sync =>` / `async* =>` |
| Classificação contextual | API confere `class async {}`, parâmetro tipado `async`, nomes `await`/`yield` em corpo síncrono e restauração em lambdas aninhadas. CLI `--ast` exige `NO_CLASSE`, `NO_VARIAVEL` e `NO_ATRIBUICAO` sem `recuperado` |
| Rejeições estruturais e recuperação | `async;` (corpo ausente), `sync* =>` (gerador com seta), `sync { }` (sem `*`) e `yield;` incompleto. API e CLI `--ast` exigem mensagens (`corpo de funcao modificada`, `Gerador exige corpo em bloco`, `Gerador sincrono exige asterisco`, `Expressao esperada`) e preservação de `void ok()` / comando seguinte |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `functionBody` | `void f() async => await g();`, `void g() sync* { yield* xs; }`, `void h() async* { await for (var x in xs) yield x; }` | `void f() async;`, `void g() sync* => 1;`, `void h() sync { }` |
| `functionExpressionBody` / `functionPrimaryBody` | `() async => await h()`, `() sync* { yield 1; }` | `() sync => x`, `() async* => x`, `() sync { }` |
| `awaitExpression` | `await g()`, `await -e`, `await !a` | `await;` como expressão incompleta no comando |
| `yieldStatement` / `yieldEachStatement` | `yield 1;`, `yield* xs;`, `yield /* … */ * xs;` | `yield;` sem expressão |
| Identificadores contextuais | `class async {}`, `void sync(async x) {}`, `var await = 1;` em corpo síncrono | `var await = 1;` em corpo `async` |

A recuperação marca o modificador ou comando incompleto e continua nas
declarações e comandos seguintes quando o limite gramatical permite.
Restrições semânticas de contexto (`await` fora de `async`, `yield` fora de
gerador) não são erros desta etapa quando a forma ocupa uma produção
sintática permitida — a API aceita, por exemplo, `yield` e `await for` em
`void comum()`. A cobertura sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
