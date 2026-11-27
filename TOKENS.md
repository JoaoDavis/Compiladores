# Análise léxica de Dart: classificações, regex e autômatos

Documento de referência para a implementação do compilador. O código atual lê arquivos `.txt`; este catálogo especifica o reconhecimento léxico a implementar. A referência é o Dart 3 documentado em dart.dev, incluindo separadores numéricos de Dart 3.6 ou superior. A lista de palavras segue a página oficial de palavras-chave consultada em 10/11/2026. Propostas experimentais da branch `main` do SDK não alteram automaticamente este catálogo.

## Convenções de reconhecimento

Cada ficha apresenta conteúdo, regex e autômato por transições. Uma tabela de transições é uma representação formal de autômato, equivalente a um diagrama de estados. `q0` é o inicial; os finais são indicados em cada ficha. Transições ausentes vão ao estado de rejeição `⊥`, que possui laço para qualquer entrada. Na varredura, guarde o último estado final e retorne ao fim do maior lexema válido. O caractere de separação não faz parte do token.

Regex em sintaxe compatível com Python `re`/PCRE, aplicada na posição atual (`match`, não busca livre). Para testar um lexema isolado, use `fullmatch`. O lookahead `(?!...)` verifica sem consumir; pode ser substituído no lexer pela consulta ao próximo caractere. Não use `\b` como substituto da fronteira de identificador, pois `$` também pertence a identificadores Dart.

Prioridades de varredura: prefixos de três aspas antes de strings de uma aspa; strings prefixadas por r antes do identificador isolado r; comentários antes de operadores / e *. BOM só é aceito no primeiro byte. SCRIPT_TAG pode vir após BOM opcional, espaços e comentários iniciais, antes da unidade Dart. Dentro de strings e comentários, valem as regras do estado atual. Após reconhecer um identificador inteiro, consulte a lista de palavras.

Abreviações nas transições: `D=[0-9]`, `H=[0-9a-fA-F]`, `L=[A-Za-z_$]`, `C=[A-Za-z0-9_$]`; `EOF` é fim da entrada, `ε` é ação sem consumo. Cada ocorrência de uma submáquina deve ser instanciada no estado de origem e retornar ao destino indicado. Isso define um autômato finito expandível, não uma chamada recursiva, salvo os casos expressamente descritos com pilha.

## Catálogo completo de classificações

| Classificação | O que entra |
| --- | --- |
| IDENTIFICADOR | Nomes de variáveis, funções e tipos; palavras da linguagem são classificadas após a leitura completa. |
| PALAVRA_RESERVADA / CONTEXTUAL / INTERNA | Todas as palavras das fichas individuais; distinguir contexto no parser. |
| INTEIRO_DECIMAL / INTEIRO_HEXADECIMAL / REAL | Literais numéricos, incluindo separadores _ entre dígitos. |
| BOOLEANO / NULO | true, false e null; são palavras reservadas com valor literal. |
| STRING_SIMPLES / DUPLA | Texto de uma linha, escapes e interpolação simples $nome. |
| STRING_MULTILINHA_SIMPLES / DUPLA | Texto com três aspas, quebras de linha, escapes e $nome. |
| STRING_BRUTA_SIMPLES / DUPLA / MULTILINHA_SIMPLES / MULTILINHA_DUPLA | Texto prefixado por r, sem escapes nem interpolação. |
| STRING_INTERPOLADA e fragmentos | Texto e marcadores ${ e } intercalados com tokens de expressões. |
| STRING_INCOMPLETA | Token de recuperação que preserva a faixa de uma string interrompida por erro léxico e substitui eventuais fragmentos de interpolação. |
| OPERADOR / DELIMITADOR / OUTROS_SIMBOLOS | Cada símbolo listado nas fichas individuais. |
| ESPACO / COMENTARIO_LINHA / COMENTARIO_BLOCO | Separadores e comentários; normalmente descartados. Documentação pode ser preservada. |
| SCRIPT_TAG / BOM | Cabeçalho #! inicial e marca Unicode U+FEFF inicial. |
| EOF / ERRO_LEXICO | Condições internas do analisador, sem lexema regular consumido. |

Listas, mapas, conjuntos, registros, anotações e literais de símbolo como `#nome` são construções sintáticas de vários tokens. `int`, `double`, `String`, `bool`, `List`, `print` e `main` entram como identificadores. Comentários e espaços são reconhecidos pelo lexer, embora normalmente não sejam entregues ao parser. O sinal de `-42` é um operador separado.

## Identificadores e palavras

### IDENTIFICADOR

Conteúdo: nome, _privado, $valor, item2.

Expressão regular (expandida):

```regex
[A-Za-z_$][A-Za-z0-9_$]*
```

Autômato: inicial `q0`; estados {q0,q1}; finais {q1}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | L | q1 |
| q1 | C | q1 |

### Fichas individuais de palavras

Cada linha define um autômato com estados `q0` até `qn`, onde `n` é o comprimento da palavra; inicial `q0`, único final `qn`. A coluna de autômato contém todas as transições. A fronteira da regex é verificada externamente ao caminho de letras: aceitar apenas se o próximo caractere não pertence a `C` ou é EOF. Alternativamente, leia IDENTIFICADOR inteiro e consulte a tabela. Assim `ifade` permanece identificador.

| Categoria | Lexema | Regex exata | Autômato |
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

Reservadas não podem ser identificadores. `await` e `yield` têm restrições dependentes de contexto. Identificadores internos não podem nomear tipos, extensões ou prefixos de importação, mas podem identificar outros elementos. Contextuais livres podem ser usados como identificadores; o parser decide seu papel gramatical. `true`, `false` e `null` são classificados como BOOLEANO e NULO, sem emitir um segundo token PALAVRA.

### BOOLEANO

Conteúdo: true, false

Expressão regular (expandida):

```regex
(?:true|false)(?![A-Za-z0-9_$])
```

Autômato: inicial `q0`; estados q0 e os estados dos caminhos abaixo; finais {true4, false5}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | t | true1 |
| true1 | r | true2 |
| true2 | u | true3 |
| true3 | e | true4 |
| q0 | f | false1 |
| false1 | a | false2 |
| false2 | l | false3 |
| false3 | s | false4 |
| false4 | e | false5 |

### NULO

Conteúdo: null

Expressão regular (expandida):

```regex
(?:null)(?![A-Za-z0-9_$])
```

Autômato: inicial `q0`; estados q0 e os estados dos caminhos abaixo; finais {null4}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | n | null1 |
| null1 | u | null2 |
| null2 | l | null3 |
| null3 | l | null4 |

## Números

### INTEIRO_DECIMAL

Conteúdo: Dígitos decimais; um ou mais _ apenas entre dígitos.

Expressão regular (expandida):

```regex
[0-9](?:_*[0-9])*
```

Autômato: inicial `q0`; estados {q0,q1,qU}; finais {q1}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | D | q1 |
| q1 | D | q1 |
| q1 | _ | qU |
| qU | _ | qU |
| qU | D | q1 |

Exemplos: `0`, `42`, `1_000`, `1__000`.

### INTEIRO_HEXADECIMAL

Conteúdo: Prefixo 0x ou 0X e dígitos hexadecimais.

Expressão regular (expandida):

```regex
0[xX][0-9a-fA-F](?:_*[0-9a-fA-F])*
```

Autômato: inicial `q0`; estados {q0,q1,q2,q3,qU}; finais {q3}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | 0 | q1 |
| q1 | x ou X | q2 |
| q2 | H | q3 |
| q3 | H | q3 |
| q3 | _ | qU |
| qU | _ | qU |
| qU | H | q3 |

Exemplos: `0xFF`, `0X2a`, `0xAB_CD`.

### REAL

Conteúdo: Número com fração e/ou expoente; sinal inicial separado.

Expressão regular (expandida):

```regex
(?:[0-9](?:_*[0-9])*\.[0-9](?:_*[0-9])*|\.[0-9](?:_*[0-9])*)(?:[eE][+-]?[0-9](?:_*[0-9])*)?|[0-9](?:_*[0-9])*[eE][+-]?[0-9](?:_*[0-9])*
```

Autômato: inicial `q0`; estados {q0,qI,qIU,qP,qF,qFU,qX,qS,qE,qEU}; finais {qF,qE}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | D | qI |
| q0 | . | qP |
| qI | D | qI |
| qI | _ | qIU |
| qIU | _ | qIU |
| qIU | D | qI |
| qI | . | qP |
| qP | D | qF |
| qF | D | qF |
| qF | _ | qFU |
| qFU | _ | qFU |
| qFU | D | qF |
| qI ou qF | e ou E | qX |
| qX | + ou - | qS |
| qX ou qS | D | qE |
| qE | D | qE |
| qE | _ | qEU |
| qEU | _ | qEU |
| qEU | D | qE |

Exemplos: `3.14`, `.5`, `1e3`, `2.5E-2`, `1_000.25`, `1e1_0`.

Os estados após `_`, ponto ou sinal do expoente não são finais. A classificação é lexical: `double x = 1;` contém INTEIRO_DECIMAL mesmo que o contexto permita convertê-lo. Regras de valor e faixa são verificadas após a identificação. Prefixos malformados (`0x`, `1e+`, `1_`) devem produzir diagnóstico adequado. O ponto de `1.toString()` pode iniciar acesso; o lexer deve preservar o último reconhecimento válido. Separadores numéricos exigem versão de linguagem >= 3.6.

## Strings e escapes

As fichas seguintes incluem `$nome`, mas não `${expressão}`. Essa separação permite descrever precisamente a parte regular e justificar a parte que exige pilha. `r` minúsculo é o prefixo bruto. Não há token separado de caractere: uma letra entre aspas é uma string.

### Subautômato E: escape

Fragmento auxiliar, não token entregue ao parser. Entrada `e0`; final `eF`; chamado após encontrar uma barra invertida no corpo. Seu número de estados é finito. A interpretação numérica do escape Unicode deve rejeitar valores acima de U+10FFFF.

```regex
\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])
```

| Origem | Entrada | Destino |
| --- | --- | --- |
| e0 | \ | e1 |
| e1 | n,r,b,t,v | eF |
| e1 | x | x0 |
| x0 | H | x1 |
| x1 | H | eF |
| e1 | u | u0 |
| u0 | H | u1 |
| u1 | H | u2 |
| u2 | H | u3 |
| u3 | H | eF |
| u0 | { | b0 |
| b0 | H | b1 |
| b1 até b5 | H | próximo b |
| b1 até b6 | } | eF |
| e1 | Qualquer caractere exceto n,r,b,t,v,x,u,CR,LF | eF |

Para strings multilinha, use E_M: o mesmo autômato permite também CR e LF na última transição. O escape de aspas, de barra invertida e de dólar está no último ramo. A forma curta `\u` exige quatro dígitos; a forma com chaves exige de um a seis. Regex e transições validam a forma, e a conversão valida o valor Unicode.

### Subautômato I: interpolação simples

Regex: `\$[A-Za-z_][A-Za-z0-9_]*`. Estados `i0,i1,i2`; inicial `i0`, final `i2`: `i0 --$--> i1`, `i1 --[A-Za-z_]--> i2`, `i2 --[A-Za-z0-9_]--> i2`. O identificador dessa forma não contém `$`.

### STRING_SIMPLES

Conteúdo: Delimitador "'"; escapes e $nome, com ${...} tratado na ficha seguinte.

Expressão regular (expandida):

```regex
'(?:(?:[^'\\$\r\n]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])|\$[A-Za-z_][A-Za-z0-9_]*))*'
```

Autômato: inicial `q0`; estados {B,F,q0}, mais cópias dos estados de E/E_M e I nas transições indicadas; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | ' | B |
| B | ' | F |
| B | Caractere diferente das aspas e de CR/LF, barra invertida e $ | B |
| B | E completo | B |
| B | I completo | B |

### STRING_DUPLA

Conteúdo: Delimitador '"'; escapes e $nome, com ${...} tratado na ficha seguinte.

Expressão regular (expandida):

```regex
"(?:(?:[^"\\$\r\n]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])|\$[A-Za-z_][A-Za-z0-9_]*))*"
```

Autômato: inicial `q0`; estados {B,F,q0}, mais cópias dos estados de E/E_M e I nas transições indicadas; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | " | B |
| B | " | F |
| B | Caractere diferente das aspas e de CR/LF, barra invertida e $ | B |
| B | E completo | B |
| B | I completo | B |

### STRING_MULTILINHA_SIMPLES

Conteúdo: Delimitador "'''"; escapes e $nome, com ${...} tratado na ficha seguinte.

Expressão regular (expandida):

```regex
'''(?:(?!''')(?:[^\\$]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu])|\$[A-Za-z_][A-Za-z0-9_]*))*'''
```

Autômato: inicial `q0`; estados {B,F,Q1,Q2,a1,a2,q0}, mais cópias dos estados de E/E_M e I nas transições indicadas; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | ' | a1 |
| a1 | ' | a2 |
| a2 | ' | B |
| B | ' | Q1 |
| Q1 | ' | Q2 |
| Q2 | ' | F |
| B,Q1,Q2 | Caractere diferente das aspas, de barra invertida e de $ (inclui CR/LF) | B |
| B,Q1,Q2 | E_M completo | B |
| B,Q1,Q2 | I completo | B |

### STRING_MULTILINHA_DUPLA

Conteúdo: Delimitador '"""'; escapes e $nome, com ${...} tratado na ficha seguinte.

Expressão regular (expandida):

```regex
"""(?:(?!""")(?:[^\\$]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu])|\$[A-Za-z_][A-Za-z0-9_]*))*"""
```

Autômato: inicial `q0`; estados {B,F,Q1,Q2,a1,a2,q0}, mais cópias dos estados de E/E_M e I nas transições indicadas; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | " | a1 |
| a1 | " | a2 |
| a2 | " | B |
| B | " | Q1 |
| Q1 | " | Q2 |
| Q2 | " | F |
| B,Q1,Q2 | Caractere diferente das aspas, de barra invertida e de $ (inclui CR/LF) | B |
| B,Q1,Q2 | E_M completo | B |
| B,Q1,Q2 | I completo | B |

### STRING_BRUTA_SIMPLES

Conteúdo: Delimitador "'"; prefixo r, sem escapes ou interpolação.

Expressão regular (expandida):

```regex
r'(?:[^'\r\n])*'
```

Autômato: inicial `q0`; estados {B,F,q0,qR}; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | r | qR |
| qR | ' | B |
| B | ' | F |
| B | Caractere diferente das aspas e de CR/LF | B |

### STRING_BRUTA_DUPLA

Conteúdo: Delimitador '"'; prefixo r, sem escapes ou interpolação.

Expressão regular (expandida):

```regex
r"(?:[^"\r\n])*"
```

Autômato: inicial `q0`; estados {B,F,q0,qR}; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | r | qR |
| qR | " | B |
| B | " | F |
| B | Caractere diferente das aspas e de CR/LF | B |

### STRING_BRUTA_MULTILINHA_SIMPLES

Conteúdo: Delimitador "'''"; prefixo r, sem escapes ou interpolação.

Expressão regular (expandida):

```regex
r'''(?:(?!''')[\s\S])*'''
```

Autômato: inicial `q0`; estados {B,F,Q1,Q2,a1,a2,q0,qR}; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | r | qR |
| qR | ' | a1 |
| a1 | ' | a2 |
| a2 | ' | B |
| B | ' | Q1 |
| Q1 | ' | Q2 |
| Q2 | ' | F |
| B,Q1,Q2 | Qualquer caractere diferente das aspas | B |

### STRING_BRUTA_MULTILINHA_DUPLA

Conteúdo: Delimitador '"""'; prefixo r, sem escapes ou interpolação.

Expressão regular (expandida):

```regex
r"""(?:(?!""")[\s\S])*"""
```

Autômato: inicial `q0`; estados {B,F,Q1,Q2,a1,a2,q0,qR}; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | r | qR |
| qR | " | a1 |
| a1 | " | a2 |
| a2 | " | B |
| B | " | Q1 |
| Q1 | " | Q2 |
| Q2 | " | F |
| B,Q1,Q2 | Qualquer caractere diferente das aspas | B |

### STRING_INTERPOLADA: expressão entre chaves

Não existe regex clássica ou autômato finito para reconhecer a construção completa com profundidade arbitrária de expressões e strings aninhadas. A impossibilidade é do reconhecimento completo, não dos seus fragmentos regulares. Use os autômatos anteriores para texto e escapes e a máquina com pilha abaixo. Para cada forma não bruta, o delimitador d é uma ou três aspas simples ou duplas, já especificado na ficha correspondente.

| Fragmento | Regex / conteúdo | Autômato finito |
| --- | --- | --- |
| ABERTURA | O delimitador literal d | Cadeia das aspas da ficha da string, até estado B. |
| TEXTO | Repetição das unidades regulares da ficha, até delimitador ou ${ | Estados B,Q1,Q2 conforme forma; E e I retornam a B. |
| INTERPOLACAO_INICIO | \$\{ | q0 --$--> q1 --{--> q2(F) |
| INTERPOLACAO_FIM | \} | q0 --}--> q1(F), somente no contexto correto. |
| FECHAMENTO | O delimitador literal d | Cadeia final da ficha da string, até F. |

As regex expandidas de TEXTO, para cada forma, são as seguintes. O fragmento pode ser vazio; só emiti-lo se consumir pelo menos um caractere. Delimitadores e marcadores sempre avançam a entrada. O estado inicial de TEXTO é B; finais B e, para multilinha, Q1 e Q2. Não inclua F, pois F consome o fechamento.

#### TEXTO de STRING_SIMPLES

```regex
(?:(?:[^'\\$\r\n]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])|\$[A-Za-z_][A-Za-z0-9_]*))*
```

ABERTURA e FECHAMENTO têm regex `'`; seus autômatos são os caminhos de aspas da ficha STRING_SIMPLES.

#### TEXTO de STRING_DUPLA

```regex
(?:(?:[^"\\$\r\n]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])|\$[A-Za-z_][A-Za-z0-9_]*))*
```

ABERTURA e FECHAMENTO têm regex `"`; seus autômatos são os caminhos de aspas da ficha STRING_DUPLA.

#### TEXTO de STRING_MULTILINHA_SIMPLES

```regex
(?:(?!''')(?:[^\\$]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu])|\$[A-Za-z_][A-Za-z0-9_]*))*
```

ABERTURA e FECHAMENTO têm regex `'''`; seus autômatos são os caminhos de aspas da ficha STRING_MULTILINHA_SIMPLES.

#### TEXTO de STRING_MULTILINHA_DUPLA

```regex
(?:(?!""")(?:[^\\$]|\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu])|\$[A-Za-z_][A-Za-z0-9_]*))*
```

ABERTURA e FECHAMENTO têm regex `"""`; seus autômatos são os caminhos de aspas da ficha STRING_MULTILINHA_DUPLA.

| Estado / contexto | Entrada | Ação e destino |
| --- | --- | --- |
| q0 | Abertura não bruta d | Guardar d; entrar em TEXTO. |
| TEXTO | Unidade regular da ficha | Consumir; permanecer em TEXTO. |
| TEXTO | ${ | Empilhar contexto da string e chave da interpolação; entrar em EXPRESSAO. |
| EXPRESSAO | { fora de comentário/string | Empilhar chave comum; emitir delimitador. |
| EXPRESSAO | } fechando chave comum | Desempilhar; continuar EXPRESSAO. |
| EXPRESSAO | } fechando interpolação | Desempilhar contexto; voltar a TEXTO da string correta. |
| EXPRESSAO | Abertura de string/comentário | Usar sua máquina; chaves em seu texto não contam. |
| EXPRESSAO | Outro token | Usar a ficha correspondente. |
| TEXTO | Fechamento d | Final F; retornar ao contexto anterior se houver. |
| TEXTO ou EXPRESSAO | EOF sem fechamento | ERRO_LEXICO. |

Estados de controle: q0, TEXTO, EXPRESSAO, F, ERRO; inicial q0, final F. A pilha é ilimitada no modelo teórico. A expressão entre chaves também precisa de análise sintática. Exemplo: `"valor: ${f({'x': 1})}"`. Um contador simples sem distinguir strings/comentários não é suficiente. Strings brutas nunca entram nessa máquina de interpolação.

## Símbolos individuais

Cada linha especifica uma regex literal e todas as transições do autômato. Inicial q0; estados q0 até qn; único final qn, com n igual ao comprimento do lexema. A união dos autômatos pode compartilhar prefixos em um trie. Estados finais intermediários são guardados para a regra do maior lexema. `:` pertence a uma única entrada; seu papel gramatical depende do parser.

| Classe | Lexema | Regex exata | Autômato |
| --- | --- | --- | --- |
| Aritmético | `+` | `\+` | `q0 --+--> q1 (F)` |
| Aritmético | `-` | `\-` | `q0 -----> q1 (F)` |
| Aritmético | `*` | `\*` | `q0 --*--> q1 (F)` |
| Aritmético | `/` | `/` | `q0 --/--> q1 (F)` |
| Aritmético | `~/` | `\~/` | `q0 --~--> q1; q1 --/--> q2 (F)` |
| Aritmético | `%` | `%` | `q0 --%--> q1 (F)` |
| Aritmético | `++` | `\+\+` | `q0 --+--> q1; q1 --+--> q2 (F)` |
| Aritmético | `--` | `\-\-` | `q0 -----> q1; q1 -----> q2 (F)` |
| Comparação | `==` | `==` | `q0 --=--> q1; q1 --=--> q2 (F)` |
| Comparação | `!=` | `!=` | `q0 --!--> q1; q1 --=--> q2 (F)` |
| Comparação | `<` | `<` | `q0 --<--> q1 (F)` |
| Comparação | `>` | `>` | `q0 -->--> q1 (F)` |
| Comparação | `<=` | `<=` | `q0 --<--> q1; q1 --=--> q2 (F)` |
| Comparação | `>=` | `>=` | `q0 -->--> q1; q1 --=--> q2 (F)` |
| Lógico | `!` | `!` | `q0 --!--> q1 (F)` |
| Lógico | `&&` | `\&\&` | `q0 --&--> q1; q1 --&--> q2 (F)` |
| Lógico | `\|\|` | `\\|\\|` | `q0 --\|--> q1; q1 --\|--> q2 (F)` |
| Bits | `~` | `\~` | `q0 --~--> q1 (F)` |
| Bits | `&` | `\&` | `q0 --&--> q1 (F)` |
| Bits | `\|` | `\\|` | `q0 --\|--> q1 (F)` |
| Bits | `^` | `\^` | `q0 --^--> q1 (F)` |
| Bits | `<<` | `<<` | `q0 --<--> q1; q1 --<--> q2 (F)` |
| Bits | `>>` | `>>` | `q0 -->--> q1; q1 -->--> q2 (F)` |
| Bits | `>>>` | `>>>` | `q0 -->--> q1; q1 -->--> q2; q2 -->--> q3 (F)` |
| Atribuição | `=` | `=` | `q0 --=--> q1 (F)` |
| Atribuição | `+=` | `\+=` | `q0 --+--> q1; q1 --=--> q2 (F)` |
| Atribuição | `-=` | `\-=` | `q0 -----> q1; q1 --=--> q2 (F)` |
| Atribuição | `*=` | `\*=` | `q0 --*--> q1; q1 --=--> q2 (F)` |
| Atribuição | `/=` | `/=` | `q0 --/--> q1; q1 --=--> q2 (F)` |
| Atribuição | `~/=` | `\~/=` | `q0 --~--> q1; q1 --/--> q2; q2 --=--> q3 (F)` |
| Atribuição | `%=` | `%=` | `q0 --%--> q1; q1 --=--> q2 (F)` |
| Atribuição | `&=` | `\&=` | `q0 --&--> q1; q1 --=--> q2 (F)` |
| Atribuição | `\|=` | `\\|=` | `q0 --\|--> q1; q1 --=--> q2 (F)` |
| Atribuição | `^=` | `\^=` | `q0 --^--> q1; q1 --=--> q2 (F)` |
| Atribuição | `<<=` | `<<=` | `q0 --<--> q1; q1 --<--> q2; q2 --=--> q3 (F)` |
| Atribuição | `>>=` | `>>=` | `q0 -->--> q1; q1 -->--> q2; q2 --=--> q3 (F)` |
| Atribuição | `>>>=` | `>>>=` | `q0 -->--> q1; q1 -->--> q2; q2 -->--> q3; q3 --=--> q4 (F)` |
| Atribuição | `??=` | `\?\?=` | `q0 --?--> q1; q1 --?--> q2; q2 --=--> q3 (F)` |
| Acesso e nulidade | `?` | `\?` | `q0 --?--> q1 (F)` |
| Acesso e nulidade | `:` | `:` | `q0 --:--> q1 (F)` |
| Acesso e nulidade | `??` | `\?\?` | `q0 --?--> q1; q1 --?--> q2 (F)` |
| Acesso e nulidade | `?.` | `\?\.` | `q0 --?--> q1; q1 --.--> q2 (F)` |
| Acesso e nulidade | `.` | `\.` | `q0 --.--> q1 (F)` |
| Acesso e nulidade | `..` | `\.\.` | `q0 --.--> q1; q1 --.--> q2 (F)` |
| Acesso e nulidade | `?..` | `\?\.\.` | `q0 --?--> q1; q1 --.--> q2; q2 --.--> q3 (F)` |
| Expansão | `...` | `\.\.\.` | `q0 --.--> q1; q1 --.--> q2; q2 --.--> q3 (F)` |
| Expansão | `...?` | `\.\.\.\?` | `q0 --.--> q1; q1 --.--> q2; q2 --.--> q3; q3 --?--> q4 (F)` |
| Outros | `=>` | `=>` | `q0 --=--> q1; q1 -->--> q2 (F)` |
| Outros | `@` | `@` | `q0 --@--> q1 (F)` |
| Outros | `#` | `\#` | `q0 --#--> q1 (F)` |
| Delimitador | `(` | `\(` | `q0 --(--> q1 (F)` |
| Delimitador | `)` | `\)` | `q0 --)--> q1 (F)` |
| Delimitador | `[` | `\[` | `q0 --[--> q1 (F)` |
| Delimitador | `]` | `\]` | `q0 --]--> q1 (F)` |
| Delimitador | `{` | `\{` | `q0 --{--> q1 (F)` |
| Delimitador | `}` | `\}` | `q0 --}--> q1 (F)` |
| Delimitador | `,` | `,` | `q0 --,--> q1 (F)` |
| Delimitador | `;` | `;` | `q0 --;--> q1 (F)` |

`as` e `is` são palavras; `is!` pode ser `is` seguido de `!`. `[]`, `()`, `?[]`, `async*` e `sync*` são sequências de tokens. `>` em tipos genéricos requer coordenação com o parser, pois `>>` e `>>>` também são operadores. `!` pode negar booleanos ou afirmar não nulidade; `?` pode marcar tipo anulável, condição, padrão ou elemento de coleção. O lexema permanece igual. A semântica e a precedência são do parser.

## Espaços, comentários e cabeçalhos

### ESPACO

Conteúdo: Espaço ASCII, tabulação, CR e LF; descartados com atualização de posição.

Expressão regular (expandida):

```regex
[ \t\r\n]+
```

Autômato: inicial `q0`; estados {q0,q1}; finais {q1}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | Espaço, TAB, CR ou LF | q1 |
| q1 | Espaço, TAB, CR ou LF | q1 |

### COMENTARIO_LINHA

Conteúdo: // até antes de CR/LF ou EOF; inclui /// de documentação.

Expressão regular (expandida):

```regex
//[^\r\n]*
```

Autômato: inicial `q0`; estados {q0,q1,q2}; finais {q2}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | / | q1 |
| q1 | / | q2 |
| q2 | Qualquer caractere exceto CR/LF | q2 |

### COMENTARIO_BLOCO

Conteúdo: /* ... */, inclusive documentação /** ... */ e aninhamento.

Expressão regular clássica completa: não se aplica; justificativa e algoritmo abaixo.

Autômato: inicial `q0`; estados {q0,q1,C,S,A,F}, com contador n; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | / | q1 |
| q1 | * | C; n=1 |
| C | / | S |
| C | * | A |
| C | Outro | C |
| S | * | C; incrementar n |
| S | / | S |
| S | Outro | C |
| A | / | Decrementar n; F se zero, senão C |
| A | * | A |
| A | Outro | C |
| C,S,A | EOF | Erro: comentário não terminado |

Justificativa: aberturas e fechamentos podem estar aninhados em profundidade arbitrária. Um autômato finito não armazena essa profundidade; a tabela é uma máquina com contador (equivalente ao uso de uma pilha de um símbolo). Uma regex para profundidade limitada não descreve todos os comentários Dart. Aspas dentro de comentários são texto comum.

### SCRIPT_TAG

Conteúdo: Linha #! com quebra final, antes da unidade Dart e após BOM opcional, espaços ou comentários iniciais.

Expressão regular (expandida):

```regex
\#![^\r\n]*(?:\r\n|\r|\n)
```

Autômato: inicial `q0`; estados {q0,q1,q2,qR,F}; finais {qR,F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | # | q1 |
| q1 | ! | q2 |
| q2 | Exceto CR/LF | q2 |
| q2 | CR | qR |
| q2 | LF | F |
| qR | LF | F |

### BOM

Conteúdo: Marca de ordem de bytes U+FEFF apenas no início; não é identificador ou espaço geral.

Expressão regular (expandida):

```regex
\uFEFF
```

Autômato: inicial `q0`; estados {q0,F}; finais {F}.

| Origem | Entrada / condição | Destino / ação |
| --- | --- | --- |
| q0 | U+FEFF | F |

## EOF e erros

EOF é uma condição do leitor; não consome caracteres e não deve usar uma regex vazia que provoque laço infinito. Autômato de controle: LEITURA --entrada esgotada, sem contexto aberto--> EOF_FINAL. Se houver string, comentário ou interpolação pendente: LEITURA --EOF--> ERRO. O inicial é LEITURA e os terminais são EOF_FINAL e ERRO.

ERRO_LEXICO não possui linguagem de lexemas válidos. Para cada ficha, uma transição não definida ou entrada encerrada em estado obrigatório não final resulta em rejeição; o lexer usa a posição para diagnosticar e aplicar a recuperação escolhida. Distinguir fim de um token válido de uma sequência malformada, como prefixo hexadecimal vazio. Tipos, precedência, validade de expressões e faixas numéricas não são decididos por regex.

## Exemplo de identificação

```dart
final int total = 1_000;
if (total >= 10) print('valor: $total');
```

`final` e `if`: palavras reservadas; `int`, `total` e `print`: identificadores; `=` e `>=`: operadores; `1_000` e `10`: inteiros decimais; `(`, `)` e `;`: delimitadores; `'valor: $total'`: STRING_SIMPLES com interpolação simples. Espaços e quebras são descartados. Ao final, emitir EOF.

## Referências e reprodução

- [Palavras-chave e suas categorias](https://dart.dev/language/keywords).
- [Tipos, números, separadores e strings](https://dart.dev/language/built-in-types).
- [Operadores](https://dart.dev/language/operators).
- [Especificação da linguagem](https://spec.dart.dev/DartLangSpecDraft.pdf).
- [Gramática de referência do SDK](https://github.com/dart-lang/sdk/blob/main/tools/spec_parser/Dart.g): referência auxiliar para escapes, fragmentos de strings e comentários; main contém também propostas futuras.

Para reproduzir os arquivos com a mesma fonte: `python scripts/gerar_documentacao.py`. O gerador valida as regex, as colunas das tabelas e a estrutura XML do Word antes de gravar os dois documentos.
