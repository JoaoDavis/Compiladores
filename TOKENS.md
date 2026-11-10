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

## Todas as palavras da linguagem

A palavra inteira deve ser comparada apos o reconhecimento do identificador. Assim, `classificacao` nao vira `class` mais outro token. As categorias seguem a documentacao oficial de Dart.

- Reservadas: `assert`, `break`, `case`, `catch`, `class`, `const`, `continue`, `default`, `do`, `else`, `enum`, `extends`, `false`, `final`, `finally`, `for`, `if`, `in`, `is`, `new`, `null`, `rethrow`, `return`, `super`, `switch`, `this`, `throw`, `true`, `try`, `var`, `void`, `with`, `while`.
- Dependentes do contexto: `await`, `yield`.
- Identificadores internos: `abstract`, `as`, `covariant`, `deferred`, `dynamic`, `export`, `extension`, `external`, `factory`, `Function`, `get`, `implements`, `import`, `interface`, `late`, `library`, `mixin`, `operator`, `part`, `required`, `set`, `static`, `type`, `typedef`. Nao podem nomear tipos, extensoes ou prefixos de importacao, mas podem identificar outros elementos.
- Contextuais sem restricao de identificador: `async`, `base`, `hide`, `of`, `on`, `sealed`, `show`, `sync`, `when`.

`true`, `false` e `null` tambem sao literais. `as` e `is` sao palavras; `is!` pode ser lido como `is` seguido de `!`.

## Regex e automato de cada simbolo

Para cada lexema da tabela, a regex e o texto literal com `\ . ? + * | ^ ( ) [ ] { }` escapados. Exemplos: `+` -> `\+`; `??=` -> `\?\?=`; `...` -> `\.\.\.`; `|=` -> `\|=`. O automato individual de todo simbolo `c1...cn` e `q0 --c1--> q1 --c2--> ... --cn--> qn(F)`. Essa construcao define regex e automato para **cada simbolo** listado. Unir os caminhos num trie permite compartilhar prefixos; guarde o ultimo estado final para selecionar o lexema mais longo.

| Classe | Lexemas |
| --- | --- |
| Aritmeticos | `+` `-` `*` `/` `~/` `%` `++` `--` |
| Comparacao | `==` `!=` `<` `>` `<=` `>=` |
| Logicos | `!` `&&` `\|\|` |
| Bits | `~` `&` `\|` `^` `<<` `>>` `>>>` |
| Atribuicao | `=` `+=` `-=` `*=` `/=` `~/=` `%=` `&=` `\|=` `^=` `<<=` `>>=` `>>>=` `??=` |
| Nulidade e acesso | `?` `:` `??` `?.` `.` `..` `?..` |
| Expansao | `...` `...?` |
| Outros | `=>` `@` `#` |
| Delimitadores | `(` `)` `[` `]` `{` `}` `,` `;` `:` |

`?[]`, `[]` e `()` podem ser sequencias de simbolos. A interpretacao de `>` em tipos genericos exige coordenacao com o parser.

## Casos sem regex convencional completa

- **Comentario de bloco `/* ... */`, incluindo `/** ... */`:** pode ser aninhado sem limite fixo. Regex classica e automato finito nao contam profundidade arbitraria. Use contador: `/*` aumenta; `*/` diminui; termina em zero. Um automato de pilha modela esse caso.
- **Interpolacao de string `$nome` ou `${expressao}`:** trechos de texto possuem automatos finitos, mas expressoes com chaves aninhadas requerem pilha ou parser. Alterne estados texto/expressao e conte delimitadores.
- **String de tres aspas com interpolacao:** o delimitador e regular; a expressao interpolada tem a limitacao acima. Sem interpolacao, use automato que acompanha ate tres aspas finais.
- **Palavras contextuais:** o lexema tem regex de identificador, mas a funcao sintatica depende da posicao; classificacao final pelo parser.

Uma string ou comentario sem fechamento gera `ERRO_LEXICO`. Uma regex com recurso especifico de recursao de certa biblioteca nao e uma expressao regular classica.

## Fontes

- [Especificacao da linguagem Dart](https://spec.dart.dev/DartLangSpecDraft.pdf), regras lexicas.
- [Palavras-chave](https://dart.dev/language/keywords).
- [Operadores](https://dart.dev/language/operators).
- [Tipos e literais](https://dart.dev/language/built-in-types).
- [Comentarios](https://dart.dev/language/comments).
