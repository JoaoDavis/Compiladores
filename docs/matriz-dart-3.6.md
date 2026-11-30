# Matriz de cobertura sintática Dart 3.6

A referência é a gramática `tools/spec_parser/Dart.g` do SDK Dart na tag
`3.6.0`. O blob Git conferido é `d4a7f9dfd0cb797a37e364c768101236f0d0e0bc`.
[Gramática Dart 3.6.0](https://github.com/dart-lang/sdk/blob/3.6.0/tools/spec_parser/Dart.g)

Cada identificador na coluna CLI aponta para um par executável em
[`teste_matriz.cmake`](../tests/conformidade/teste_matriz.cmake). O primeiro
fragmento do par é uma unidade válida e o segundo contém a construção inválida.
O CTest executa ambos com `--ast` e confere o resumo, as categorias indicadas
da AST válida e a marca de recuperação na unidade inválida. A última coluna
indica a cobertura correspondente na API pública em
[`teste_sintatico.c`](../tests/teste_sintatico.c).

| Produções relacionadas e formas exercitadas | CLI | API |
|---|---|---|
| `startSymbol`, `libraryDeclaration`, `libraryName`, `metadata`, `SCRIPT_TAG`. Biblioteca sem nome, tag de script com ou sem comentários iniciais e anotação que usa identificador embutido | `cabecalho`, `tag_com_comentario` | `verificar_diretiva_estruturada` e testes de ordem e cabeçalho em `main` |
| `libraryDeclaration`, `FEFF`. Marca UTF-8 após comentário inicial e rejeição de marca repetida | `bom_com_comentario` | `verificar_bom_no_cabecalho` |
| `partDeclaration`, `FEFF`. Marca UTF-8 antes do cabeçalho de parte e rejeição no meio da diretiva | `bom_em_parte` | Caso correspondente em `main` e `verificar_bom_no_cabecalho` |
| `partDeclaration`, `partHeader`, `partDirective`, `libraryExport`. Cabeçalho de parte com URI e metadados, exportação e ordem das diretivas | `parte` | Testes de diretivas em `main` |
| `libraryNameBody`, `libraryAugmentImport`, `importSpecification`, `combinator`. Biblioteca e importação de augmentação, rejeição de combinador nessa forma | `augmentacao` | Testes de diretivas em `main` |
| `configurableUri`, `configurationUri`, `uriTest`, `typeIdentifier`. URI condicional, prefixo e rejeição de identificador embutido como prefixo | `configuracao` | `verificar_diretiva_estruturada` e testes de prefixo em `main` |
| `builtInIdentifier`, `identifier`, `topLevelDefinition`. Identificadores de diretiva usados como nomes de funções com e sem parâmetros de tipo | `identificadores` | Teste de funções chamadas `import`, `export` e `part` em `main` |
| `classDeclaration`, `mixinClassModifiers`, `mixinApplicationClass`, `mixinApplication`. Classe com mixin, aplicação de mixin e combinação inválida de modificadores | `classes` | `verificar_membros_estruturados` e testes de modificadores em `main` |
| `extensionDeclaration`, `extensionTypeDeclaration`, `representationDeclaration`. Extensão genérica, representação de um campo e rejeição de dois campos | `extensoes` | `verificar_membros_estruturados` e testes de extensões em `main` |
| `mixinDeclaration`, `enumType`, `enumEntry`. Cláusulas `on` e `implements`, entrada simples ou com construtor nomeado e separador antes de membros | `misturas_enum` | `verificar_membros_estruturados` e testes de enum em `main` |
| `constructorSignature`, `redirection`, `redirectingFactoryConstructorSignature`. Redirecionamentos generativo e de fábrica, rejeição de inicializador junto ao redirecionamento | `construtores` | `verificar_membros_estruturados` e testes de construtores em `main` |
| `getterSignature`, `setterSignature`, `operatorSignature`, `operator`. Acessores, indexação e rejeição de sobrecarga de incremento | `membros` | `verificar_membros_estruturados` e testes de operadores em `main` |
| `typeAlias`, `recordType`, `functionType`, `namedParameterType`. Tipos de registro com campo nomeado e função genérica com parâmetro obrigatório nomeado | `tipos` | [Matriz de tipos](matriz-tipos.md) |
| `normalFormalParameter`, `defaultFormalParameter`, `defaultNamedParameter`. Metadados, parâmetro posicional opcional com valor padrão e parâmetro nomeado obrigatório | `parametros` | Testes de parâmetros em `main` |
| `functionFormalParameter`, `fieldFormalParameter`, `superFormalParameter`. Assinaturas genéricas anuláveis, forma de campo com `var` e rejeição de `final` em `super` | `formais_de_funcao` | Caso correspondente em `main` |
| `initializers`, `initializerListEntry`, `fieldInitializer`, `assertion`. Chamada a `super.new`, atribuição a campo e asserção com vírgula final | `inicializadores` | Caso correspondente em `main` |
| `statement`, `forStatement`, `ifStatement`, `doStatement`. Rótulo, laço clássico, controle de fluxo, `if/else` e condição ausente | `comandos` | Testes de comandos e recuperação em `main` |
| `tryStatement`, `onPart`, `catchPart`, `finallyPart`, `throwExpression`, `rethrowStatement`. Captura tipada, pilha, relançamento e recuperação de `try` incompleto | `excecoes` | Testes de comandos em `main` |
| `switchStatementCase`, `switchStatementDefault`, `guardedPattern`. Guarda em padrão de lista, caso padrão e expressão de guarda ausente | `switch` | Testes de guardas e recuperação em `main` |
| `outerPattern`, `patternVariableDeclaration`, `patternAssignment`, `objectPattern`. Declaração de registro, atribuição de lista, objeto com nome de campo implícito e rejeição de atribuição composta | `padroes` | Testes de padrões em `main` |
| `mapPattern`, `mapPatternEntry`, `patternAssignment`, `block`. Atribuição de mapa vazia ou com chave e resto, distinção de bloco e recuperação quando falta o operando direito | `atribuicao_padrao_mapa`, `recuperacao_padrao_mapa` | `verificar_atribuicao_padrao_mapa` verifica filhos, faixas e preservação do bloco e do retorno seguintes |
| `expressionStatement`, `setOrMapLiteral`, `selector`, `block`. Literais de mapa e conjunto como comandos, com seletores e chaves de interpolação. Um bloco válido tem precedência quando o trecho seguinte também forma um comando | `colecao_como_comando` | `verificar_colecao_como_comando` verifica faixas, preferência por bloco e recuperação de acesso sem membro |
| `functionBody`, `forStatement`, `yieldStatement`, `yieldEachStatement`. Geradores assíncrono e síncrono, `await for` e rejeição de gerador com corpo de seta | `funcoes` | Testes de contexto assíncrono em `main` |
| `listLiteral`, `setOrMapLiteral`, `forElement`, `spreadElement`, `nullAwareMapElement`. Listas tipadas, compreensão, expansão nula e entrada de mapa nula | `colecoes` | Testes de estrutura de coleções em `main` |
| `recordLiteral`, `recordLiteralNoConst`, `recordField`. Registro unário constante e campo nomeado. A vírgula distingue registro unário de agrupamento | `registros` | Testes de estrutura de registros em `main` |
| `compoundAssignmentOperator`, `cascade`, `conditionalExpression`, `argumentPart`. Deslocamento com atribuição, cascata nula, condicional e chamada com genéricos aninhados | `expressoes` | [Matriz de expressões](matriz-expressoes.md) |
| `NUMBER`, `HEX_NUMBER`, `DIGITS`, `HEX_DIGITS`, `EXPONENT`. Fração sem inteiro, expoente com sinal, separadores consecutivos e rejeição de separador final | `numeros` | Testes numéricos em `main` e `verificar_unidade_combinada` |
| `stringLiteral`, `singleLineString`, `multiLineString`. Segmentos adjacentes, string bruta e interpolação curta e por expressão | `strings` | `verificar_formas_de_interpolacao` e `verificar_interpolacoes_mistas` |
| `singleLineString`, `multiLineString`. Brutas, interpolação curta e dois segmentos de interpolação por expressão, com aspas simples e duplas, simples e triplas | `string_bruta_*`, `string_simples_*`, `string_interpolada_*` | `verificar_aspas_de_string` e `verificar_linha_interpolacao_multilinha` |
| `topLevelDefinition`, `finalVarOrType`, `identifierList`. Variáveis externas sem inicializador, declarações tardias, identificadores em assinaturas e acessores com tipo de registro | `external_variaveis`, `external_sem_inicializador`, `modificadores_superiores`, `late_superior`, `nomes_de_declaracao`, `acessor_de_registro` | Testes de declarações externas, tardias e nomes de função em `main` |
| `localFunctionDeclaration`, `localVariableDeclaration`, `expressionStatement`. Função local genérica com limite de tipo, chamada e atribuição com o identificador `late`, variável tardia com tipo de registro e distinção entre construção constante e declaração `const` | `late_local`, `const_local` | Pares correspondentes em `main` verificam as categorias e a preservação do retorno após os erros |
| `builtInIdentifier`, `typeIdentifierNotType`, `forInitializerStatement`. `dynamic` como nome de função genérica, alvo de chamada e de atribuição, e como tipo de variável | `dynamic_local` | `verificar_dynamic_local` verifica filhos e faixas da AST, um único diagnóstico e a preservação do retorno após uma atribuição incompleta |
| `declaration`, `identifierList`. Campo `covariant`, com ou sem `late` e `final`, sem inicializador. Um inicializador é erro e o membro seguinte permanece | `campo_covariante` | `verificar_campo_covariante` verifica a faixa recuperada do campo e a preservação do membro seguinte |
| `metadatum`, `constructorDesignation`. Anotação qualificada com argumentos de tipo, ou construtor `.new`, antes de uma diretiva. Argumentos de tipo sem chamada são erro e a função seguinte permanece | `anotacao_de_diretiva` | `verificar_anotacao_de_diretiva` verifica filhos e faixas da anotação e a preservação da função seguinte |
| `switchExpressionCase`, `switchExpression`, `switchStatementCase`. Expressão `switch` como comando, expressão vazia seguida por operador ou seletor e caso rotulado em comando `switch` | `switch_expressao_comando`, `switch_vazio_expressao` | Pares correspondentes em `main` verificam categorias e a preservação do retorno após um braço ou operando incompleto |
| `forLoopParts`, `forInitializerStatement`. Expressão com construção constante ou declaração tardia com tipo de registro no inicializador | `inicializador_for` | Par correspondente em `main` verifica a presença do laço nos dois casos |
| `forInLoopPrefix`. Identificador, declaração e padrão de registro com metadados. O prefixo não admite inicializador com `=` | `prefixo_for_in` | Caso correspondente em `main` |
| `symbolLiteral`. Palavra `void`, nome qualificado e operador. A forma qualificada exige identificador após cada ponto | `literal_simbolo` | Casos de símbolos em `main` e na matriz de expressões |
| `ESCAPE_SEQUENCE`, `HEX_DIGIT_SEQUENCE`. Escape Unicode com chaves aceita cada comprimento de um a seis dígitos e rejeita sete | `escape_unicode` | `verificar_escape_unicode` |
| `classDeclaration`, `classMemberDeclaration`, `mixinDeclaration`, `enumType`, `enumEntry`, `extensionDeclaration`, `extensionTypeDeclaration`, `typeAlias`. Variantes com `augment` | `augment_class`, `augment_mixin`, `augment_enum`, `augment_extension`, `augment_extension_type`, `augment_superior` | Testes de declarações aumentadas em `main` |
| `assignmentOperator`, `compoundAssignmentOperator`, `equalityOperator`, `relationalOperator`, `shiftOperator`, `additiveOperator`, `multiplicativeOperator`, `bitwiseOperator`. Operadores em atribuição e expressão binária | `atribuicao_*`, `binario_*` | [Matriz de expressões](matriz-expressoes.md) |
| `selector`, `assignableSelector`, `unconditionalAssignableSelector`, `argumentPart`. Asserção de nulidade, acesso, indexação, chamada e argumentos de tipo | `seletor_*` | [Matriz de expressões](matriz-expressoes.md) |
| `declaration`. Campos `abstract` e `static`, inclusive `late` e `external static`, sem inicializador indevido | `campos_abstratos_estaticos` | `verificar_campo_abstrato_recuperado` e `verificar_coberturas_restantes` |
| `importSpecification`, `combinator`. Importação diferida com `show`/`hide` e exportação; `deferred` sem `as` é erro | `import_deferred` | `verificar_import_deferred` |
| `partDeclaration`, `importOrExport`, `partDirective`. Parte com exportação e nova diretiva `part` após o cabeçalho | `parte_com_importacao` | `verificar_coberturas_restantes` |
| `typeAlias`, `functionTypeAlias`, `functionPrefix`. Forma antiga de `typedef` com ou sem tipo de retorno | `typedef_antigo` | [Matriz de tipos](matriz-tipos.md) |
| `functionType`, `parameterTypeList`, `optionalParameterTypes`, `recordType`. Grupos posicionais ou nomeados e registro vazio; ambos os grupos na mesma lista são erro | `tipo_funcao_grupos` | [Matriz de tipos](matriz-tipos.md) |
| `thisExpression`, `constructorTearoff`, `constructorInvocation`, `newExpression`. `this`, tear-off `.new` e instanciação genérica nomeada | `this_e_tearoff` | `verificar_this_e_tearoff` |
| `nullAwareExpressionElement`, `nullAwareMapElement`, `ifElement`, `assertion`. Elemento nulo, `if` em coleção e `assert` com mensagem | `elemento_nulo_assert` | `verificar_coberturas_restantes` |
| `awaitExpression`, `incrementOperator`, `unaryExpression`. `await` unário e incrementos prefixo/posfixo; literal após `++` é erro | `await_e_incremento` | `verificar_coberturas_restantes` |
| `extensionDeclaration`, `operator`. Extensão anônima e operadores `~`, `-`, `[]` e `[]=` | `extensao_anonima_operadores` | `verificar_coberturas_restantes` |
| `classModifiers`, `mixinClassModifiers`, `mixinApplication`. Modificadores de classe e aplicação com vários mixins e interfaces | `modificadores_de_classe` | `verificar_coberturas_restantes` |
| `constantPattern`, `restPattern`, `nullCheckPattern`, `nullAssertPattern`. Constantes, resto tipificado e sufixos `?`/`!` | `padroes_constantes_e_resto` | `verificar_coberturas_restantes` |
| `shiftOperator`, `compoundAssignmentOperator`. Deslocamento e atribuição `>>>`/`>>`, inclusive formas compactas | `deslocamento_separado` | `verificar_coberturas_restantes` |
| `label`, `breakStatement`, `continueStatement`, `whileStatement`. Rótulos aninhados; `assert` com três argumentos é erro | `rotulos_e_assert` | `verificar_coberturas_restantes` |

A rastreabilidade de cada alternativa com escolha `|` está em
[matriz-alternativas-dart-3.6.md](matriz-alternativas-dart-3.6.md).

O caso `fim_diretiva` verifica a inserção recuperável do ponto e vírgula
de uma importação. A CLI e a API confirmam que a declaração seguinte
permanece na AST.

O caso `escape_invalido` verifica que uma string simples com escape malformado
mantém a faixa na AST e a função seguinte permanece disponível. O erro é
reportado pelo lexer sem um segundo diagnóstico sintático.

## Diferenças corrigidas

- O lexer aceita `FEFF` após espaços ou comentários iniciais e preserva a
  linha do token. Uma segunda marca continua gerando erro léxico.
- A forma `\u{...}` valida a quantidade de dígitos hexadecimais. O limite
  do valor Unicode pode ser validado quando o literal for interpretado.

- `NUMBER` permite expoente em frações sem parte inteira. O lexer passou
  a compartilhar a leitura do expoente entre as duas formas decimais e
  exige um dígito ao fim da sequência. O adaptador sintático reinsere
  literais numéricos omitidos pelo lexer como posições recuperáveis. A AST
  preserva suas faixas como operandos ou argumentos sem repetir o diagnóstico.
- A ordem das diretivas usa a produção reconhecida depois dos metadados.
  `@library` e `@part` continuam sendo anotações e não alteram a fase da
  unidade. A tag de script é permitida no ramo `libraryDeclaration` e o
  lexer reconhece a forma após espaços e comentários iniciais.
- Palavras de diretiva antes de uma assinatura podem ser identificadores
  embutidos de função. Já o prefixo após `as` precisa obedecer à produção
  mais restrita `typeIdentifier`.
- Na unidade superior, `external` admite variáveis sem inicializador e sem
  `late` ou `const`. Antes de uma lista de parâmetros, palavras como
  `external` e `augment` podem nomear funções. A análise usa o contexto da
  declaração para distinguir os dois usos e preservar a AST recuperada.
- Campo `covariant` segue `identifierList`: não aceita inicializador, com ou
  sem `late`. O membro seguinte permanece na AST.
- A decisão de tratar `@...` como diretiva acompanha a produção `metadatum`.
  Argumentos de tipo depois de um nome qualificado e o construtor `.new`
  continuam sendo anotação, não o início de uma declaração.

## Unidades combinadas

- A unidade válida mistura diretivas condicionais, metadados, alias de
  registro, tipo de extensão, classe genérica, padrões com guardas, interpolação
  e função assíncrona. Tipos e nomes sem definição exercitam a independência
  entre análise sintática e resolução semântica. A API verifica categorias,
  faixas, aninhamento e linhas.
  [`unidade_valida.dart`](../tests/conformidade/unidade_valida.dart)
- A unidade inválida combina dois literais malformados e um braço de `switch`
  sem expressão. A API verifica dois diagnósticos léxicos e um sintático, as
  faixas recuperadas e a preservação do braço seguinte, do retorno e da função
  posterior. A CLI confere as linhas dos diagnósticos, o resumo e a AST.
  [`unidade_invalida.dart`](../tests/conformidade/unidade_invalida.dart)

## Inventário de alternativas

O [inventário de alternativas](matriz-alternativas-dart-3.6.md) associa cada
alternativa com escolha `|` da gramática fixada a pelo menos um par
válido/inválido da CLI acima, da [matriz de expressões](matriz-expressoes.md)
ou da [matriz de tipos](matriz-tipos.md), executado pela suíte. Quando a AST é
relevante, a coluna API da matriz indica a verificação correspondente. O
comparador opcional com o parser do SDK amplia o corpus de expressões, sem
substituir essa rastreabilidade.
[Como executar o comparador](../tools/conformidade/README.md)
