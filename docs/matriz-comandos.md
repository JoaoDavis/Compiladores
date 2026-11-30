# Matriz de comandos e controle de fluxo Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #9: comandos válidos no corpo da função com estrutura na AST; rejeição de
comando solto no nível superior; e diagnóstico com recuperação local pela API e
pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `block` / `statement` com rótulo | `verificar_comandos_no_corpo` confere bloco aninhado; `verificar_lacunas_matriz_comandos` confere `alvo: while` com `NO_COMANDO`→`NO_NOME`+`NO_WHILE`, filhos e faixas. CLI `--ast` exige `NO_BLOCO` e `NO_WHILE`; o par `comandos` / `rotulos_e_assert` cobre rótulos na matriz geral |
| `localVariableDeclaration` | API confere `late final`, `const`, padrão `var [a, b] = …` e faixas via `procurar_faixa`. CLI `--ast` exige `NO_VARIAVEL`; pares `late_local` / `const_local` na matriz geral |
| `localFunctionDeclaration` | `verificar_lacunas_matriz_comandos` confere `int local(int x) { return x; }` como `NO_FUNCAO` aninhada com `NO_RETORNO`. CLI `--ast` exige `NO_FUNCAO` no corpo |
| `ifStatement` / `ifCase` | API verifica condição, `NO_PADRAO`, `NO_GUARDA`, ramos `then`/`else` e faixas. Matriz CLI `comandos`; CLI `--ast` exige `NO_IF` |
| `forStatement` / `await for` | API confere laço clássico, `for-in` e faixa do operador `await`. Pares `inicializador_for` / `prefixo_for_in` / `funcoes`. CLI `--ast` exige `NO_FOR`. Cobertura detalhada de geradores e `await` na [matriz de funções](matriz-funcoes.md) |
| `whileStatement` / `doStatement` | API e matriz `comandos` / `rotulos_e_assert` cobrem `while`, `do-while` e condição ausente. CLI `--ast` exige `NO_WHILE` |
| `switchStatement` | API confere casos com guarda, rótulos e `default`. Pares `switch` / `switch_expressao_comando`. CLI `--ast` exige `NO_SWITCH`. Cobertura detalhada de padrões e guardas na [matriz de padrões](matriz-padroes.md) |
| `tryStatement` / `on` / `catch` / `finally` | API cobre `on`+`catch`+`finally`, só `on` e só `catch` com filhos `NO_CASE`. Matriz `excecoes`. CLI `--ast` exige `NO_TRY` |
| `break` / `continue` / `rethrow` / `assert` / `yield` | API verifica rótulos, `assert` com mensagem, `yield`/`yield*` (faixa do operador) e comando-expressão. Pares `rotulos_e_assert` / `elemento_nulo_assert` / `funcoes`. CLI `--ast` exige `NO_COMANDO`. Detalhes de `yield` e marcadores na [matriz de funções](matriz-funcoes.md) |
| `returnStatement` | API e CLI `--ast` conferem `NO_RETORNO` e preservação após erros no bloco |
| Nível superior | API rejeita `while (true) {}` com `NO_RECUPERADO`. CLI diagnostica `if` no nível superior como declaração esperada |
| Recuperação | `verificar_recuperacao_de_comandos` e `verificar_lacunas_matriz_comandos` exigem variável/`do-while`/`try`/`assert` recuperados, `return` íntegro e `void g()` posterior. CLI `--ast` marca recuperados e preserva `NO_RETORNO` / `NO_FUNCAO` |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `nonLabelledStatement` / rótulo | `alvo: while (ok) { break alvo; }`, bloco `{ var local = 1; }` | `while (true) {}` no nível superior |
| `localVariableDeclaration` / função local | `late final int n = 1;`, `var [a, b] = pares;`, `int local(int x) { return x; }` | `late const x = 0;` |
| `ifStatement` / `forStatement` | `if (v case int n when n > 0) f(); else g();`, `await for (var x in xs) continue;` | `if (ok) else return;`, `for (const C() =) {}` |
| `whileStatement` / `doStatement` | `while (ok) break;`, `do { f(); } while (ok);` | `do {} while ();` |
| `switchStatement` | `switch (v) { case 1 when ok: break; default: ; }` | `switch (v) { case [var x] when : break; }` |
| `tryStatement` | `try { throw e; } on Erro catch (e, s) { rethrow; } finally {}`, `try {} on E {}` | `try {}` |
| Controle / `assert` / `yield` | `assert(ok, 'm');`, `yield* xs;`, `return;` | `assert();`, `assert(a, b, c);` |

A recuperação marca o comando incompleto e continua nos comandos e declarações
seguintes quando o limite gramatical permite. Restrições semânticas de
contexto (`break` fora de laço, `await` fora de `async`) permanecem válidas
nesta etapa. A cobertura sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
