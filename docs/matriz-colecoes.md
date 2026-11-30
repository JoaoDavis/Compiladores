# Matriz de coleções, registros e strings Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #7: nós estruturados de listas, conjuntos, mapas e registros; equivalência
estrutural de interpolação `$nome` e `${...}` com strings brutas literais; e
diagnóstico com recuperação e faixas pela API e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `listLiteral` / elementos | `verificar_formas_de_colecao` e `verificar_lacunas_matriz_colecoes` conferem `const <int>[…]` com `?`, `...`, `...?`, `if`/`else` e `for`, filhos e faixas de operador. CLI `--ast` exige `NO_COLECAO`, `NO_IF`, `NO_FOR` e `operador=` |
| `setOrMapLiteral` / `nullAwareMapEntry` | `verificar_lacunas_matriz_colecoes` confere conjunto tipado `<int>{4}` e mapa com `?k: ?w`. CLI `--ast` exige entradas com `operador=` |
| `recordLiteral` / `recordField` | API verifica `()`, `(8,)`, `(nome: 9)`, `const (1, nome: (2,))` com filhos e campos nomeados. CLI `--ast` exige `NO_REGISTRO` com faixa |
| `stringLiteral` / interpolação | `verificar_formas_de_interpolacao`, `verificar_interpolacoes_mistas` e `verificar_lacunas_matriz_colecoes` conferem `$nome` ≡ `${nome}` como `NO_INTERPOLACAO`→`NO_NOME`; bruta fica `NO_LITERAL`. CLI `--ast` exige `NO_STRING` e `NO_INTERPOLACAO` |
| Chaves aninhadas | API e CLI cobrem `'${f({'chave': …})}'` sem encerrar a interpolação na chave do mapa; `--ast` mostra `NO_CHAMADA` e `NO_COLECAO` internos |
| Aspas e multilinha | `verificar_aspas_de_string` e `verificar_linha_interpolacao_multilinha` cobrem brutas e `${…}` nos quatro delimitadores; matriz CLI `string_bruta_*` / `string_simples_*` / `string_interpolada_*` |
| Recuperação | `verificar_recuperacao_elementos_colecao`, `verificar_recuperacao_de_strings` e `verificar_lacunas_matriz_colecoes` exigem `NO_COLECAO`, `NO_REGISTRO` e `NO_STRING` recuperados em `[... ]`, `(campo: )` e `'${`, com `void ok()` / `continua` íntegros. CLI `--ast` marca `recuperado` e preserva o registro válido final |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `listLiteral` / `element` | `const <int>[?v, ...xs, ...?ys, if (ok) 1 else 2, for (;;) 3]`, `<int>[]` | `[... ]`, `[if (ok) , 2]`, `[for (obj.item in itens) item]` |
| `setOrMapLiteral` | `<int>{4}`, `{?k: ?w, 'a': 1}`, `{?chave: 6, 'b': ?v}` | `{chave: }`, `{a,,b}` |
| `recordLiteral` | `()`, `(8,)`, `(nome: 9)`, `const (1, nome: (2,))` | `(campo: )`, `const (a)`, `(,)` |
| `stringLiteral` / interpolação | `'$nome'`, `'${nome}'`, `r'$nome ${nome}'`, `'${f({'chave': 1})}'` | `'$1'`, `'${'`, `'${1; …}'` |
| Strings brutas e adjacentes | `r'${} $$'`, `'$nome' '${nome}' r'…'`, `'''` vazia | Escape inválido em string simples (`'\\xQ'`) |

`$nome` e `${nome}` produzem a mesma forma estrutural `NO_INTERPOLACAO` com
filho `NO_NOME` cujo lexema é `nome`; a string bruta correspondente permanece
um único `NO_LITERAL`. A cobertura sistemática das demais famílias está na
[matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
