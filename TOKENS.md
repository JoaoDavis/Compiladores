# Tokens da linguagem Dart

Este documento reúne os elementos léxicos do Dart como referência para o desenvolvimento do compilador. A implementação atual do projeto apenas lê e exibe arquivos `.txt`: ela ainda não reconhece tokens. A referência abaixo acompanha a documentação Dart 3.13.7; recursos e regras podem mudar entre versões.

## Palavras da linguagem

Palavras são sensíveis a maiúsculas e minúsculas. As categorias abaixo seguem a [lista oficial](https://dart.dev/language/keywords):

- **Reservadas:** `assert`, `break`, `case`, `catch`, `class`, `const`, `continue`, `default`, `do`, `else`, `enum`, `extends`, `false`, `final`, `finally`, `for`, `if`, `in`, `is`, `new`, `null`, `rethrow`, `return`, `super`, `switch`, `this`, `throw`, `true`, `try`, `var`, `void`, `with`, `while`.
- **Dependentes de contexto:** `await`, `yield` podem ser identificadores em certos contextos.
- **Identificadores internos:** `abstract`, `as`, `covariant`, `deferred`, `dynamic`, `export`, `extension`, `external`, `factory`, `Function`, `get`, `implements`, `import`, `interface`, `late`, `library`, `mixin`, `operator`, `part`, `required`, `set`, `static`, `type`, `typedef`. Podem ser identificadores, mas não nomes de tipos, extensões ou prefixos de importação.
- **Palavras contextuais sem restrição de identificador:** `async`, `base`, `hide`, `of`, `on`, `sealed`, `show`, `sync`, `when`.

`true`, `false` e `null` também representam literais. Nomes como `int`, `double`, `String` e `bool` são identificadores de tipos, não palavras reservadas.

## Identificadores e literais

| Categoria | Exemplos | Descrição |
| --- | --- | --- |
| Identificador | `nome`, `_privado`, `$valor`, `item2` | Nome iniciado por letra ASCII, `_` ou `$`, seguido também por dígitos. A interpretação de palavras contextuais depende da posição. |
| Inteiro | `42`, `0xFF` | Número decimal ou hexadecimal. O sinal negativo é um operador separado. |
| Ponto flutuante | `3.14`, `.5`, `1e3`, `2.5E-2` | Número decimal com fração e/ou expoente. |
| Texto | `'olá'`, `"olá"`, `'''várias linhas'''` | Aspas simples ou duplas; três aspas permitem várias linhas. |
| Texto bruto | `r'\n'` | Prefixo `r` desativa escapes e interpolação. |
| Booleano e nulo | `true`, `false`, `null` | Valores literais representados por palavras reservadas. |

Strings comuns aceitam escapes, como `\n`, `\t`, `\\` e `\u{1F600}`, e interpolação com `$nome` ou `${expressão}`. A expressão interpolada exige análise léxica em seu interior. Listas, conjuntos, mapas e registros são construções sintáticas formadas por vários tokens, não tokens únicos.

## Operadores e pontuação

Os símbolos abaixo apresentam as formas usadas na sintaxe; algumas formas são sequências de tokens cuja interpretação depende do parser. Consulte os [operadores oficiais](https://dart.dev/language/operators) para precedência e significado detalhado.

| Grupo | Formas | Uso |
| --- | --- | --- |
| Aritméticos | `+` `-` `*` `/` `~/` `%` `++` `--` | Operações numéricas, incremento e decremento. |
| Comparação | `==` `!=` `<` `>` `<=` `>=` | Igualdade e ordenação. |
| Tipos | `as` `is` `is!` | Conversão e teste de tipo. |
| Lógicos | `!` `&&` `\|\|` | Negação, conjunção e disjunção. |
| Bits e deslocamento | `~` `&` `\|` `^` `<<` `>>` `>>>` | Operações bit a bit. |
| Atribuição | `=` `+=` `-=` `*=` `/=` `~/=` `%=` `&=` `\|=` `^=` `<<=` `>>=` `>>>=` `??=` | Atribuição simples, composta e condicional a nulo. |
| Nulidade e condição | `?` `:` `??` `?.` `?[]` `!` | Condicional, acesso seguro, valor alternativo e afirmação de não nulidade. |
| Acesso e cascata | `.` `..` `?..` `[]` `()` | Acesso a membros, cascata, índice e chamada. |
| Coleções | `...` `...?` | Expansão de elementos, inclusive com tratamento de nulo. |
| Outros | `=>` `@` `#` | Corpo de expressão, anotação e literal de símbolo. |
| Delimitadores | `(` `)` `[` `]` `{` `}` `,` `;` `:` | Agrupamento, coleções, blocos e separação. |

## Espaços, comentários e entrada

Espaços, tabulações e quebras de linha separam elementos e normalmente são descartados. `//` inicia comentário até o fim da linha; `/* ... */` delimita comentário de bloco, que pode ser aninhado. Comentários de documentação usam `///` ou `/** ... */`. Uma linha inicial `#!` pode identificar o interpretador de um script. O fim de arquivo pode ser representado por um token interno EOF; caracteres inválidos e strings ou comentários não terminados devem gerar diagnóstico com posição.

Ao implementar o analisador, reconheça as sequências mais longas válidas e preserve linha e coluna. A divisão de `>` em contextos de genéricos e a interpolação de strings exigem atenção ao contexto; a gramática oficial é a referência para os casos ambíguos.

## Referências

- [Especificação da linguagem Dart](https://spec.dart.dev/DartLangSpecDraft.pdf), especialmente as regras léxicas.
- [Palavras-chave](https://dart.dev/language/keywords).
- [Operadores](https://dart.dev/language/operators).
- [Tipos e literais](https://dart.dev/language/built-in-types).
- [Comentários](https://dart.dev/language/comments).
