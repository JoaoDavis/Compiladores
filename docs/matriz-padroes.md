# Matriz de padrões, guardas e switch Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #10: formas de padrão e guardas como nós distintos das expressões;
contextos gramaticais aceitos e rejeitados; e recuperação entre casos pela API
e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `patternVariableDeclaration` / `outerPattern` | `verificar_lacunas_matriz_padroes` confere declaração de registro `(x, y)` e lista com resto tipificado `[a, b, ...var rest]` como `NO_VARIAVEL`→`NO_PADRAO`, com filhos e faixas. Par CLI `padroes` |
| `patternAssignment` | API confere atribuição de lista, mapa (`{1: x, ...}`) e objeto `Point(x: a, b)` com `NO_ATRIBUICAO`→`NO_PADRAO` (não `NO_COLECAO`). CLI `--ast` exige `NO_ATRIBUICAO` com operador; rejeição de `[a, b] += v` |
| `listPattern` / `mapPattern` / `recordPattern` / `objectPattern` | API e pares `padroes` / `atribuicao_padrao_mapa` / `padroes_constantes_e_resto` cobrem lista, mapa com resto, registro e objeto com campo implícito ou nomeado |
| `constantPattern` / `restPattern` / `nullCheckPattern` / `nullAssertPattern` / `castPattern` | API confere `true`, `x as T?` (operador `as`), `y?`, `z!` e resto tipificado. Par CLI `padroes_constantes_e_resto` |
| `relationalPattern` / `logicalAndPattern` / `logicalOrPattern` | API confere `== 0` em caso de comando, `> 0 && < 10` e `== 1 \|\| == 2` em expressão `switch`, com faixa do operador e filhos `NO_PADRAO` |
| `guardedPattern` / `NO_GUARDA` | API verifica `when` em if-case, switch comando e switch expressão: faixa do operador, filho expressão e posição após `NO_PADRAO`. CLI `--ast` exige `NO_GUARDA` com operador |
| `ifCase` / `forInLoopPrefix` com padrão | API confere `if (v case int n when …)` e `for (@m var (p, q) in xs)`. Pares `comandos` / `prefixo_for_in` |
| `switchStatement` / `switchExpression` | API confere casos relacionais, com guarda, objeto e `default`; expressão com constantes, cast, null-check/assert, lógica e guarda. Pares `switch` / `switch_expressao_comando` |
| Recuperação entre casos | `verificar_lacunas_matriz_padroes` exige guarda incompleta recuperada, `case 2` e braço `_ when ok => g()` íntegros, e `return` preservado. CLI `--ast` confere diagnósticos nas linhas 3/8/11, marca `NO_GUARDA` recuperado e mantém `NO_CHAMADA`/`NO_RETORNO` sem `recuperado` |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `patternVariableDeclaration` | `var (x, y) = v;`, `final [a, b, ...var rest] = pares;` | `var [x] = value;` no topo; `var (a &&) = v;` |
| `patternAssignment` | `[x, y] = v;`, `{1: x, ...} = dados;`, `Point(x: a, b) = value;` | `[x, y] += v;` |
| `primaryPattern` / unários | `true`, `x as T?`, `y?`, `z!`, `C(:var f)`, `[var x]` | `[x: y]` em lista; `final 1` como padrão |
| `relationalPattern` / lógica | `case == 0:`, `> 0 && < 10 => 2`, `== 1 \|\| == 2 => 4` | Operando lógico ausente (`a &&`) |
| `guardedPattern` | `if (v case int n when n > 0)`, `case [var x] when x > 0:`, `_ when ok => 3` | `case … when :`, `_ when when:` em expressão |
| `switchStatement` / `switchExpression` | Casos com rótulo, guarda, objeto e `default`; expressão com vários braços | Braço sem `=>`; guarda sem expressão |
| `forInLoopPrefix` com padrão | `for (@m var (p, q) in xs)` | `for (var x = y in xs)` |

A recuperação marca o padrão ou caso incompleto e continua nos casos e
comandos seguintes quando o limite gramatical permite. `NO_PADRAO` e
`NO_GUARDA` permanecem distintos das expressões comuns. A cobertura
sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
