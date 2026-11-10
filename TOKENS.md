# Analise lexica de Dart: tokens, regex e automatos

Este catalogo define os tokens planejados para o compilador. O codigo atual apenas le arquivos `.txt`; a analise lexica ainda sera implementada. Padroes abaixo usam regex estilo PCRE aplicada na posicao atual. O lexer escolhe o maior lexema, guarda linha e coluna e classifica palavras apos ler o identificador inteiro.

## Classes, expressoes regulares e automatos

`F` designa estado final. Uma transicao nao indicada encerra o lexema ou sinaliza erro. `D=[0-9]`, `H=[0-9a-fA-F]`, `L=[A-Za-z_$]`, `C=[A-Za-z0-9_$]`.

| Token | Regex | Automato | Conteudo |
| --- | --- | --- | --- |
| IDENTIFICADOR | `[A-Za-z_$][A-Za-z0-9_$]*` | `q0 --L--> q1(F); q1 --C--> q1` | `nome`, `_x`, `$valor`, `item2`; inclui nomes de tipos como `int` e `String`. |
| PALAVRA | Mesmo regex do identificador + comparacao exata com lista abaixo | Mesmo automato; consulta tabela de palavras em `q1` | Reservadas e contextuais. |
| INTEIRO_DECIMAL | `[0-9]+` | `q0 --D--> q1(F); q1 --D--> q1` | `0`, `42`. Sinal e token separado. |
| INTEIRO_HEXADECIMAL | `0[xX][0-9a-fA-F]+` | `q0 --0--> q1 --[xX]--> q2 --H--> q3(F); q3 --H--> q3` | `0xFF`, `0X2a`. |
| REAL | `([0-9]+\.[0-9]+|\.[0-9]+)([eE][+-]?[0-9]+)?|[0-9]+[eE][+-]?[0-9]+` | Ramo `D+` e/ou ponto; apos ponto exige `D`; ramo de expoente `e/E`, sinal opcional, exige `D`; repeticao de `D` nos finais | `3.14`, `.5`, `1e3`, `2.5E-2`. |
| BOOLEANO | `true|false` como palavra completa | Caminhos lineares `t-r-u-e` e `f-a-l-s-e`, finais no ultimo caractere | `true`, `false`. |
| NULO | `null` como palavra completa | `q0 --n--> q1 --u--> q2 --l--> q3 --l--> q4(F)` | `null`. |
| STRING_SIMPLES | `'([^'\\\r\n$]|\\[^\r\n])*'`, sem interpolacao | Inicio com `'`, estado corpo; `\` leva ao estado escape; `'` fecha | Texto entre aspas simples; validar escapes. |
| STRING_DUPLA | `"([^"\\\r\n$]|\\[^\r\n])*"`, sem interpolacao | Igual a simples, com `"` delimitando | Texto entre aspas duplas. |
| STRING_BRUTA | `r'[^'\r\n]*'|r"[^"\r\n]*"` | `r`, aspas, corpo; mesmas aspas fecham | `r'\n'`; sem escapes ou interpolacao. |
| OPERADOR | Uniao das regex literais da tabela de simbolos | Trie de simbolos; cada lexema completo e estado final | Operacoes, atribuicoes, acesso e expansao. |
| DELIMITADOR | `\(|\)|\[|\]|\{|\}|,|;|:` | Uma aresta por simbolo ate estado final | Agrupamento e separacao. |
| ESPACO | `[ \t\r\n]+` | `q0 --espaco--> q1(F); q1 --espaco--> q1` | Descartar; atualizar posicao. |
| COMENTARIO_LINHA | `//[^\r\n]*` | Dois `/` ate estado final; laco enquanto nao for quebra | `//` e `///`. |
| SCRIPT_TAG | `\#![^\r\n]*` | `#`, `!`, demais caracteres ate quebra | Apenas no inicio do arquivo. |
| EOF | Nao ha regex consumidora | Estado terminal do leitor | Fim da entrada. |
| ERRO_LEXICO | Nao e lexema valido | Transicao ausente ou fim em estado nao final | Caractere invalido ou token incompleto, com posicao. |

As regex de strings acima cobrem apenas casos sem interpolacao. O automato finito das strings com tres aspas sem interpolacao acompanha o tipo de aspas e a sequencia de ate tres aspas para detectar fechamento; aceita quebras de linha.

## Fichas individuais de palavras

Cada linha abaixo define um token de palavra por seu lexema completo. O automato especificado e um caminho linear, com um estado por caractere: `q0 --c1--> q1 --c2--> ... --cn--> qn(F)`. Para cada linha, a coluna de caminho enumera **todas** as transicoes; `F` e o estado final. A regex inclui uma verificacao de que o proximo caractere nao continua um identificador. Na implementacao, a opcao mais simples e ler o identificador inteiro e entao comparar seu texto com a palavra; isso preserva `classificacao` como um unico identificador. O lookahead `(?!...)` nao consome o caractere seguinte.

| Categoria | Token | Regex exata | Caminho do automato |
| --- | --- | --- | --- |
| Reservada | `assert` | `assert(?![A-Za-z0-9_$])` | `q0 --a--> q1; q1 --s--> q2; q2 --s--> q3; q3 --e--> q4; q4 --r--> q5; q5 --t--> q6 (F)` |
| Reservada | `break` | `break(?![A-Za-z0-9_$])` | `q0 --b--> q1; q1 --r--> q2; q2 --e--> q3; q3 --a--> q4; q4 --k--> q5 (F)` |
| Reservada | `case` | `case(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --a--> q2; q2 --s--> q3; q3 --e--> q4 (F)` |
| Reservada | `catch` | `catch(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --a--> q2; q2 --t--> q3; q3 --c--> q4; q4 --h--> q5 (F)` |
| Reservada | `class` | `class(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --l--> q2; q2 --a--> q3; q3 --s--> q4; q4 --s--> q5 (F)` |
| Reservada | `const` | `const(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --o--> q2; q2 --n--> q3; q3 --s--> q4; q4 --t--> q5 (F)` |
| Reservada | `continue` | `continue(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --o--> q2; q2 --n--> q3; q3 --t--> q4; q4 --i--> q5; q5 --n--> q6; q6 --u--> q7; q7 --e--> q8 (F)` |
| Reservada | `default` | `default(?![A-Za-z0-9_$])` | `q0 --d--> q1; q1 --e--> q2; q2 --f--> q3; q3 --a--> q4; q4 --u--> q5; q5 --l--> q6; q6 --t--> q7 (F)` |
| Reservada | `do` | `do(?![A-Za-z0-9_$])` | `q0 --d--> q1; q1 --o--> q2 (F)` |
| Reservada | `else` | `else(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --l--> q2; q2 --s--> q3; q3 --e--> q4 (F)` |
| Reservada | `enum` | `enum(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --n--> q2; q2 --u--> q3; q3 --m--> q4 (F)` |
| Reservada | `extends` | `extends(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --x--> q2; q2 --t--> q3; q3 --e--> q4; q4 --n--> q5; q5 --d--> q6; q6 --s--> q7 (F)` |
| Reservada | `false` | `false(?![A-Za-z0-9_$])` | `q0 --f--> q1; q1 --a--> q2; q2 --l--> q3; q3 --s--> q4; q4 --e--> q5 (F)` |
| Reservada | `final` | `final(?![A-Za-z0-9_$])` | `q0 --f--> q1; q1 --i--> q2; q2 --n--> q3; q3 --a--> q4; q4 --l--> q5 (F)` |
| Reservada | `finally` | `finally(?![A-Za-z0-9_$])` | `q0 --f--> q1; q1 --i--> q2; q2 --n--> q3; q3 --a--> q4; q4 --l--> q5; q5 --l--> q6; q6 --y--> q7 (F)` |
| Reservada | `for` | `for(?![A-Za-z0-9_$])` | `q0 --f--> q1; q1 --o--> q2; q2 --r--> q3 (F)` |
| Reservada | `if` | `if(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --f--> q2 (F)` |
| Reservada | `in` | `in(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --n--> q2 (F)` |
| Reservada | `is` | `is(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --s--> q2 (F)` |
| Reservada | `new` | `new(?![A-Za-z0-9_$])` | `q0 --n--> q1; q1 --e--> q2; q2 --w--> q3 (F)` |
| Reservada | `null` | `null(?![A-Za-z0-9_$])` | `q0 --n--> q1; q1 --u--> q2; q2 --l--> q3; q3 --l--> q4 (F)` |
| Reservada | `rethrow` | `rethrow(?![A-Za-z0-9_$])` | `q0 --r--> q1; q1 --e--> q2; q2 --t--> q3; q3 --h--> q4; q4 --r--> q5; q5 --o--> q6; q6 --w--> q7 (F)` |
| Reservada | `return` | `return(?![A-Za-z0-9_$])` | `q0 --r--> q1; q1 --e--> q2; q2 --t--> q3; q3 --u--> q4; q4 --r--> q5; q5 --n--> q6 (F)` |
| Reservada | `super` | `super(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --u--> q2; q2 --p--> q3; q3 --e--> q4; q4 --r--> q5 (F)` |
| Reservada | `switch` | `switch(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --w--> q2; q2 --i--> q3; q3 --t--> q4; q4 --c--> q5; q5 --h--> q6 (F)` |
| Reservada | `this` | `this(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --h--> q2; q2 --i--> q3; q3 --s--> q4 (F)` |
| Reservada | `throw` | `throw(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --h--> q2; q2 --r--> q3; q3 --o--> q4; q4 --w--> q5 (F)` |
| Reservada | `true` | `true(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --r--> q2; q2 --u--> q3; q3 --e--> q4 (F)` |
| Reservada | `try` | `try(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --r--> q2; q2 --y--> q3 (F)` |
| Reservada | `var` | `var(?![A-Za-z0-9_$])` | `q0 --v--> q1; q1 --a--> q2; q2 --r--> q3 (F)` |
| Reservada | `void` | `void(?![A-Za-z0-9_$])` | `q0 --v--> q1; q1 --o--> q2; q2 --i--> q3; q3 --d--> q4 (F)` |
| Reservada | `with` | `with(?![A-Za-z0-9_$])` | `q0 --w--> q1; q1 --i--> q2; q2 --t--> q3; q3 --h--> q4 (F)` |
| Reservada | `while` | `while(?![A-Za-z0-9_$])` | `q0 --w--> q1; q1 --h--> q2; q2 --i--> q3; q3 --l--> q4; q4 --e--> q5 (F)` |
| Contextual | `await` | `await(?![A-Za-z0-9_$])` | `q0 --a--> q1; q1 --w--> q2; q2 --a--> q3; q3 --i--> q4; q4 --t--> q5 (F)` |
| Contextual | `yield` | `yield(?![A-Za-z0-9_$])` | `q0 --y--> q1; q1 --i--> q2; q2 --e--> q3; q3 --l--> q4; q4 --d--> q5 (F)` |
| Identificador interno | `abstract` | `abstract(?![A-Za-z0-9_$])` | `q0 --a--> q1; q1 --b--> q2; q2 --s--> q3; q3 --t--> q4; q4 --r--> q5; q5 --a--> q6; q6 --c--> q7; q7 --t--> q8 (F)` |
| Identificador interno | `as` | `as(?![A-Za-z0-9_$])` | `q0 --a--> q1; q1 --s--> q2 (F)` |
| Identificador interno | `covariant` | `covariant(?![A-Za-z0-9_$])` | `q0 --c--> q1; q1 --o--> q2; q2 --v--> q3; q3 --a--> q4; q4 --r--> q5; q5 --i--> q6; q6 --a--> q7; q7 --n--> q8; q8 --t--> q9 (F)` |
| Identificador interno | `deferred` | `deferred(?![A-Za-z0-9_$])` | `q0 --d--> q1; q1 --e--> q2; q2 --f--> q3; q3 --e--> q4; q4 --r--> q5; q5 --r--> q6; q6 --e--> q7; q7 --d--> q8 (F)` |
| Identificador interno | `dynamic` | `dynamic(?![A-Za-z0-9_$])` | `q0 --d--> q1; q1 --y--> q2; q2 --n--> q3; q3 --a--> q4; q4 --m--> q5; q5 --i--> q6; q6 --c--> q7 (F)` |
| Identificador interno | `export` | `export(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --x--> q2; q2 --p--> q3; q3 --o--> q4; q4 --r--> q5; q5 --t--> q6 (F)` |
| Identificador interno | `extension` | `extension(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --x--> q2; q2 --t--> q3; q3 --e--> q4; q4 --n--> q5; q5 --s--> q6; q6 --i--> q7; q7 --o--> q8; q8 --n--> q9 (F)` |
| Identificador interno | `external` | `external(?![A-Za-z0-9_$])` | `q0 --e--> q1; q1 --x--> q2; q2 --t--> q3; q3 --e--> q4; q4 --r--> q5; q5 --n--> q6; q6 --a--> q7; q7 --l--> q8 (F)` |
| Identificador interno | `factory` | `factory(?![A-Za-z0-9_$])` | `q0 --f--> q1; q1 --a--> q2; q2 --c--> q3; q3 --t--> q4; q4 --o--> q5; q5 --r--> q6; q6 --y--> q7 (F)` |
| Identificador interno | `Function` | `Function(?![A-Za-z0-9_$])` | `q0 --F--> q1; q1 --u--> q2; q2 --n--> q3; q3 --c--> q4; q4 --t--> q5; q5 --i--> q6; q6 --o--> q7; q7 --n--> q8 (F)` |
| Identificador interno | `get` | `get(?![A-Za-z0-9_$])` | `q0 --g--> q1; q1 --e--> q2; q2 --t--> q3 (F)` |
| Identificador interno | `implements` | `implements(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --m--> q2; q2 --p--> q3; q3 --l--> q4; q4 --e--> q5; q5 --m--> q6; q6 --e--> q7; q7 --n--> q8; q8 --t--> q9; q9 --s--> q10 (F)` |
| Identificador interno | `import` | `import(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --m--> q2; q2 --p--> q3; q3 --o--> q4; q4 --r--> q5; q5 --t--> q6 (F)` |
| Identificador interno | `interface` | `interface(?![A-Za-z0-9_$])` | `q0 --i--> q1; q1 --n--> q2; q2 --t--> q3; q3 --e--> q4; q4 --r--> q5; q5 --f--> q6; q6 --a--> q7; q7 --c--> q8; q8 --e--> q9 (F)` |
| Identificador interno | `late` | `late(?![A-Za-z0-9_$])` | `q0 --l--> q1; q1 --a--> q2; q2 --t--> q3; q3 --e--> q4 (F)` |
| Identificador interno | `library` | `library(?![A-Za-z0-9_$])` | `q0 --l--> q1; q1 --i--> q2; q2 --b--> q3; q3 --r--> q4; q4 --a--> q5; q5 --r--> q6; q6 --y--> q7 (F)` |
| Identificador interno | `mixin` | `mixin(?![A-Za-z0-9_$])` | `q0 --m--> q1; q1 --i--> q2; q2 --x--> q3; q3 --i--> q4; q4 --n--> q5 (F)` |
| Identificador interno | `operator` | `operator(?![A-Za-z0-9_$])` | `q0 --o--> q1; q1 --p--> q2; q2 --e--> q3; q3 --r--> q4; q4 --a--> q5; q5 --t--> q6; q6 --o--> q7; q7 --r--> q8 (F)` |
| Identificador interno | `part` | `part(?![A-Za-z0-9_$])` | `q0 --p--> q1; q1 --a--> q2; q2 --r--> q3; q3 --t--> q4 (F)` |
| Identificador interno | `required` | `required(?![A-Za-z0-9_$])` | `q0 --r--> q1; q1 --e--> q2; q2 --q--> q3; q3 --u--> q4; q4 --i--> q5; q5 --r--> q6; q6 --e--> q7; q7 --d--> q8 (F)` |
| Identificador interno | `set` | `set(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --e--> q2; q2 --t--> q3 (F)` |
| Identificador interno | `static` | `static(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --t--> q2; q2 --a--> q3; q3 --t--> q4; q4 --i--> q5; q5 --c--> q6 (F)` |
| Identificador interno | `type` | `type(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --y--> q2; q2 --p--> q3; q3 --e--> q4 (F)` |
| Identificador interno | `typedef` | `typedef(?![A-Za-z0-9_$])` | `q0 --t--> q1; q1 --y--> q2; q2 --p--> q3; q3 --e--> q4; q4 --d--> q5; q5 --e--> q6; q6 --f--> q7 (F)` |
| Contextual livre | `async` | `async(?![A-Za-z0-9_$])` | `q0 --a--> q1; q1 --s--> q2; q2 --y--> q3; q3 --n--> q4; q4 --c--> q5 (F)` |
| Contextual livre | `base` | `base(?![A-Za-z0-9_$])` | `q0 --b--> q1; q1 --a--> q2; q2 --s--> q3; q3 --e--> q4 (F)` |
| Contextual livre | `hide` | `hide(?![A-Za-z0-9_$])` | `q0 --h--> q1; q1 --i--> q2; q2 --d--> q3; q3 --e--> q4 (F)` |
| Contextual livre | `of` | `of(?![A-Za-z0-9_$])` | `q0 --o--> q1; q1 --f--> q2 (F)` |
| Contextual livre | `on` | `on(?![A-Za-z0-9_$])` | `q0 --o--> q1; q1 --n--> q2 (F)` |
| Contextual livre | `sealed` | `sealed(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --e--> q2; q2 --a--> q3; q3 --l--> q4; q4 --e--> q5; q5 --d--> q6 (F)` |
| Contextual livre | `show` | `show(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --h--> q2; q2 --o--> q3; q3 --w--> q4 (F)` |
| Contextual livre | `sync` | `sync(?![A-Za-z0-9_$])` | `q0 --s--> q1; q1 --y--> q2; q2 --n--> q3; q3 --c--> q4 (F)` |
| Contextual livre | `when` | `when(?![A-Za-z0-9_$])` | `q0 --w--> q1; q1 --h--> q2; q2 --e--> q3; q3 --n--> q4 (F)` |

`true`, `false` e `null` sao literais alem de palavras. `await` e `yield` dependem de contexto; as palavras de identificador interno nao podem nomear tipos, extensoes ou prefixos de importacao. As palavras contextuais livres podem ser identificadores. O parser resolve esses usos.

## Fichas individuais de simbolos

A regex esta escrita em notacao PCRE. O caminho mostra cada transicao, inclusive estados finais de lexemas que sao prefixos de outro. Se duas classes listam o mesmo simbolo (`:`), ha **um unico lexema**: o parser decide seu papel.

| Classe | Token | Regex exata | Caminho do automato |
| --- | --- | --- | --- |
| Aritmetico | `+` | `\+` | `q0 -+-> q1 (F)` |
| Aritmetico | `-` | `-` | `q0 ---> q1 (F)` |
| Aritmetico | `*` | `\*` | `q0 -*-> q1 (F)` |
| Aritmetico | `/` | `/` | `q0 -/-> q1 (F)` |
| Aritmetico | `~/` | `\~/` | `q0 -~-> q1; q1 -/-> q2 (F)` |
| Aritmetico | `%` | `%` | `q0 -%-> q1 (F)` |
| Aritmetico | `++` | `\+\+` | `q0 -+-> q1; q1 -+-> q2 (F)` |
| Aritmetico | `--` | `--` | `q0 ---> q1; q1 ---> q2 (F)` |
| Comparacao | `==` | `==` | `q0 -=-> q1; q1 -=-> q2 (F)` |
| Comparacao | `!=` | `!=` | `q0 -!-> q1; q1 -=-> q2 (F)` |
| Comparacao | `<` | `<` | `q0 -<-> q1 (F)` |
| Comparacao | `>` | `>` | `q0 ->-> q1 (F)` |
| Comparacao | `<=` | `<=` | `q0 -<-> q1; q1 -=-> q2 (F)` |
| Comparacao | `>=` | `>=` | `q0 ->-> q1; q1 -=-> q2 (F)` |
| Logico | `!` | `!` | `q0 -!-> q1 (F)` |
| Logico | `&&` | `\&\&` | `q0 -&-> q1; q1 -&-> q2 (F)` |
| Logico | `\|\|` | `\\|\\|` | `q0 -\|-> q1; q1 -\|-> q2 (F)` |
| Bits | `~` | `\~` | `q0 -~-> q1 (F)` |
| Bits | `&` | `\&` | `q0 -&-> q1 (F)` |
| Bits | `\|` | `\\|` | `q0 -\|-> q1 (F)` |
| Bits | `^` | `\^` | `q0 -^-> q1 (F)` |
| Bits | `<<` | `<<` | `q0 -<-> q1; q1 -<-> q2 (F)` |
| Bits | `>>` | `>>` | `q0 ->-> q1; q1 ->-> q2 (F)` |
| Bits | `>>>` | `>>>` | `q0 ->-> q1; q1 ->-> q2; q2 ->-> q3 (F)` |
| Atribuicao | `=` | `=` | `q0 -=-> q1 (F)` |
| Atribuicao | `+=` | `\+=` | `q0 -+-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `-=` | `-=` | `q0 ---> q1; q1 -=-> q2 (F)` |
| Atribuicao | `*=` | `\*=` | `q0 -*-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `/=` | `/=` | `q0 -/-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `~/=` | `\~/=` | `q0 -~-> q1; q1 -/-> q2; q2 -=-> q3 (F)` |
| Atribuicao | `%=` | `%=` | `q0 -%-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `&=` | `\&=` | `q0 -&-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `\|=` | `\\|=` | `q0 -\|-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `^=` | `\^=` | `q0 -^-> q1; q1 -=-> q2 (F)` |
| Atribuicao | `<<=` | `<<=` | `q0 -<-> q1; q1 -<-> q2; q2 -=-> q3 (F)` |
| Atribuicao | `>>=` | `>>=` | `q0 ->-> q1; q1 ->-> q2; q2 -=-> q3 (F)` |
| Atribuicao | `>>>=` | `>>>=` | `q0 ->-> q1; q1 ->-> q2; q2 ->-> q3; q3 -=-> q4 (F)` |
| Atribuicao | `??=` | `\?\?=` | `q0 -?-> q1; q1 -?-> q2; q2 -=-> q3 (F)` |
| Acesso e nulidade | `?` | `\?` | `q0 -?-> q1 (F)` |
| Acesso e nulidade | `:` | `:` | `q0 -:-> q1 (F)` |
| Acesso e nulidade | `??` | `\?\?` | `q0 -?-> q1; q1 -?-> q2 (F)` |
| Acesso e nulidade | `?.` | `\?\.` | `q0 -?-> q1; q1 -.-> q2 (F)` |
| Acesso e nulidade | `.` | `\.` | `q0 -.-> q1 (F)` |
| Acesso e nulidade | `..` | `\.\.` | `q0 -.-> q1; q1 -.-> q2 (F)` |
| Acesso e nulidade | `?..` | `\?\.\.` | `q0 -?-> q1; q1 -.-> q2; q2 -.-> q3 (F)` |
| Expansao | `...` | `\.\.\.` | `q0 -.-> q1; q1 -.-> q2; q2 -.-> q3 (F)` |
| Expansao | `...?` | `\.\.\.\?` | `q0 -.-> q1; q1 -.-> q2; q2 -.-> q3; q3 -?-> q4 (F)` |
| Outro | `=>` | `=>` | `q0 -=-> q1; q1 ->-> q2 (F)` |
| Outro | `@` | `@` | `q0 -@-> q1 (F)` |
| Outro | `#` | `#` | `q0 -#-> q1 (F)` |
| Delimitador | `(` | `\(` | `q0 -(-> q1 (F)` |
| Delimitador | `)` | `\)` | `q0 -)-> q1 (F)` |
| Delimitador | `[` | `\[` | `q0 -[-> q1 (F)` |
| Delimitador | `]` | `\]` | `q0 -]-> q1 (F)` |
| Delimitador | `{` | `\{` | `q0 -{-> q1 (F)` |
| Delimitador | `}` | `\}` | `q0 -}-> q1 (F)` |
| Delimitador | `,` | `,` | `q0 -,-> q1 (F)` |
| Delimitador | `;` | `;` | `q0 -;-> q1 (F)` |

O lexer escolhe a maior correspondencia: `>>>=` antes de `>>>`, `>>` ou `>`; `...?` antes de `...` e `..`. `as` e `is` estao nas palavras; `is!` e a sequencia `is` + `!`. `?[]`, `[]` e `()` sao sequencias de simbolos.

## Classes que precisam de estados ou memoria adicionais

| Classe | Inicio / regex parcial | Estados ou memoria | Por que regex classica completa nao basta |
| --- | --- | --- | --- |
| Comentario de bloco | ` /\* ` (sem espacos) | Apos `/*`, contador=1; outro `/*` incrementa; `*/` decrementa; zero aceita. | Aninhamento arbitrario requer contar profundidade. |
| String interpolada | `$[A-Za-z_$][A-Za-z0-9_$]*` para variavel simples; `${` abre expressao | Estado texto, estado expressao e pilha de chaves; `}` fecha a interpolacao correspondente. | Expressoes podem conter chaves aninhadas. |
| String multilinha | `'''` ou `"""` abre e fecha | Estado de corpo e estados para uma ou duas aspas finais; tres aceitam. | Sem interpolacao e regular; com interpolacao, exige a pilha acima. |
| Palavra contextual | Regex do identificador | Lexer entrega texto completo; parser usa posicao sintatica. | O papel nao e propriedade do lexema isolado. |
| EOF e erro | Sem regex consumidora | EOF: entrada esgotada; erro: transicao ausente ou fechamento faltante. | Nao sao lexemas validos. |

Strings comuns com escapes exigem validar quais sequencias apos `\` sao permitidas. Comentarios `///` e `/**...*/` podem ser preservados como documentacao. Todo erro deve informar linha e coluna.

## Fontes

- [Especificacao da linguagem Dart](https://spec.dart.dev/DartLangSpecDraft.pdf), regras lexicas.
- [Palavras-chave](https://dart.dev/language/keywords).
- [Operadores](https://dart.dev/language/operators).
- [Tipos e literais](https://dart.dev/language/built-in-types).
- [Comentarios](https://dart.dev/language/comments).
