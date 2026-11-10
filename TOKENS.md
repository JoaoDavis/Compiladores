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
| Reservada | `assert` | `assert` | `assert(?![A-Za-z0-9_$])`
| Reservada | `break` | `break` | `break(?![A-Za-z0-9_$])`
| Reservada | `case` | `case` | `case(?![A-Za-z0-9_$])`
| Reservada | `catch` | `catch` | `catch(?![A-Za-z0-9_$])`
| Reservada | `class` | `class` | `class(?![A-Za-z0-9_$])`
| Reservada | `const` | `const` | `const(?![A-Za-z0-9_$])`
| Reservada | `continue` | `continue` | `continue(?![A-Za-z0-9_$])`
| Reservada | `default` | `default` | `default(?![A-Za-z0-9_$])`
| Reservada | `do` | `do` | `do(?![A-Za-z0-9_$])`
| Reservada | `else` | `else` | `else(?![A-Za-z0-9_$])`
| Reservada | `enum` | `enum` | `enum(?![A-Za-z0-9_$])`
| Reservada | `extends` | `extends` | `extends(?![A-Za-z0-9_$])`
| Reservada | `false` | `false` | `false(?![A-Za-z0-9_$])`
| Reservada | `final` | `final` | `final(?![A-Za-z0-9_$])`
| Reservada | `finally` | `finally` | `finally(?![A-Za-z0-9_$])`
| Reservada | `for` | `for` | `for(?![A-Za-z0-9_$])`
| Reservada | `if` | `if` | `if(?![A-Za-z0-9_$])`
| Reservada | `in` | `in` | `in(?![A-Za-z0-9_$])`
| Reservada | `is` | `is` | `is(?![A-Za-z0-9_$])`
| Reservada | `new` | `new` | `new(?![A-Za-z0-9_$])`
| Reservada | `null` | `null` | `null(?![A-Za-z0-9_$])`
| Reservada | `rethrow` | `rethrow` | `rethrow(?![A-Za-z0-9_$])`
| Reservada | `return` | `return` | `return(?![A-Za-z0-9_$])`
| Reservada | `super` | `super` | `super(?![A-Za-z0-9_$])`
| Reservada | `switch` | `switch` | `switch(?![A-Za-z0-9_$])`
| Reservada | `this` | `this` | `this(?![A-Za-z0-9_$])`
| Reservada | `throw` | `throw` | `throw(?![A-Za-z0-9_$])`
| Reservada | `true` | `true` | `true(?![A-Za-z0-9_$])`
| Reservada | `try` | `try` | `try(?![A-Za-z0-9_$])`
| Reservada | `var` | `var` | `var(?![A-Za-z0-9_$])`
| Reservada | `void` | `void` | `void(?![A-Za-z0-9_$])`
| Reservada | `with` | `with` | `with(?![A-Za-z0-9_$])`
| Reservada | `while` | `while` | `while(?![A-Za-z0-9_$])`
| Contextual | `await` | `await` | `await(?![A-Za-z0-9_$])`
| Contextual | `yield` | `yield` | `yield(?![A-Za-z0-9_$])`
| Identificador interno | `abstract` | `abstract` | `abstract(?![A-Za-z0-9_$])`
| Identificador interno | `as` | `as` | `as(?![A-Za-z0-9_$])`
| Identificador interno | `covariant` | `covariant` | `covariant(?![A-Za-z0-9_$])`
| Identificador interno | `deferred` | `deferred` | `deferred(?![A-Za-z0-9_$])`
| Identificador interno | `dynamic` | `dynamic` | `dynamic(?![A-Za-z0-9_$])`
| Identificador interno | `export` | `export` | `export(?![A-Za-z0-9_$])`
| Identificador interno | `extension` | `extension` | `extension(?![A-Za-z0-9_$])`
| Identificador interno | `external` | `external` | `external(?![A-Za-z0-9_$])`
| Identificador interno | `factory` | `factory` | `factory(?![A-Za-z0-9_$])`
| Identificador interno | `Function` | `Function` | `Function(?![A-Za-z0-9_$])`
| Identificador interno | `get` | `get` | `get(?![A-Za-z0-9_$])`
| Identificador interno | `implements` | `implements` | `implements(?![A-Za-z0-9_$])`
| Identificador interno | `import` | `import` | `import(?![A-Za-z0-9_$])`
| Identificador interno | `interface` | `interface` | `interface(?![A-Za-z0-9_$])`
| Identificador interno | `late` | `late` | `late(?![A-Za-z0-9_$])`
| Identificador interno | `library` | `library` | `library(?![A-Za-z0-9_$])`
| Identificador interno | `mixin` | `mixin` | `mixin(?![A-Za-z0-9_$])`
| Identificador interno | `operator` | `operator` | `operator(?![A-Za-z0-9_$])`
| Identificador interno | `part` | `part` | `part(?![A-Za-z0-9_$])`
| Identificador interno | `required` | `required` | `required(?![A-Za-z0-9_$])`
| Identificador interno | `set` | `set` | `set(?![A-Za-z0-9_$])`
| Identificador interno | `static` | `static` | `static(?![A-Za-z0-9_$])`
| Identificador interno | `type` | `type` | `type(?![A-Za-z0-9_$])`
| Identificador interno | `typedef` | `typedef` | `typedef(?![A-Za-z0-9_$])`
| Contextual livre | `async` | `async` | `async(?![A-Za-z0-9_$])`
| Contextual livre | `base` | `base` | `base(?![A-Za-z0-9_$])`
| Contextual livre | `hide` | `hide` | `hide(?![A-Za-z0-9_$])`
| Contextual livre | `of` | `of` | `of(?![A-Za-z0-9_$])`
| Contextual livre | `on` | `on` | `on(?![A-Za-z0-9_$])`
| Contextual livre | `sealed` | `sealed` | `sealed(?![A-Za-z0-9_$])`
| Contextual livre | `show` | `show` | `show(?![A-Za-z0-9_$])`
| Contextual livre | `sync` | `sync` | `sync(?![A-Za-z0-9_$])`
| Contextual livre | `when` | `when` | `when(?![A-Za-z0-9_$])`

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
