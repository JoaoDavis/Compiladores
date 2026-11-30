# Inventário de alternativas Dart 3.6

Referência: `Dart.g` do SDK na tag `3.6.0`, blob
`d4a7f9dfd0cb797a37e364c768101236f0d0e0bc`.

Cada linha associa uma alternativa de produção (escolha `|`) a um ou mais
identificadores da [matriz de cobertura](matriz-dart-3.6.md), da
[matriz de expressões](matriz-expressoes.md), da
[matriz de tipos](matriz-tipos.md), da
[matriz de coleções](matriz-colecoes.md), da
[matriz de membros](matriz-membros.md), da
[matriz de comandos](matriz-comandos.md), da
[matriz de padrões](matriz-padroes.md) e da
[matriz de funções](matriz-funcoes.md). Cada identificador nomeia um
par válido/inválido executado pela CLI; a coluna API da matriz geral indica
quando filhos e faixas também são conferidos. Produções com uma única
alternativa são exercitadas pelos mesmos casos da família.

| Produção | Alt. | CLI / API |
|---|---:|---|
| `startSymbol` | 1 | cabecalho, parte — `libraryDeclaration` |
| `startSymbol` | 2 | cabecalho, parte — `partDeclaration` |
| `topLevelDefinition` | 1 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `classDeclaration` |
| `topLevelDefinition` | 2 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `mixinDeclaration` |
| `topLevelDefinition` | 3 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `extensionTypeDeclaration` |
| `topLevelDefinition` | 4 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `extensionDeclaration` |
| `topLevelDefinition` | 5 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `enumType` |
| `topLevelDefinition` | 6 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `typeAlias` |
| `topLevelDefinition` | 7 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? EXTERNAL functionSignature ';'` |
| `topLevelDefinition` | 8 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? EXTERNAL getterSignature ';'` |
| `topLevelDefinition` | 9 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? EXTERNAL setterSignature ';'` |
| `topLevelDefinition` | 10 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? EXTERNAL finalVarOrType identifierList ';'` |
| `topLevelDefinition` | 11 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? getterSignature (functionBody | ';')` |
| `topLevelDefinition` | 12 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? setterSignature (functionBody | ';')` |
| `topLevelDefinition` | 13 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? functionSignature (functionBody | ';')` |
| `topLevelDefinition` | 14 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? (FINAL | CONST) type? initializedIdentifierList ';'` |
| `topLevelDefinition` | 15 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? LATE FINAL type? initializedIdentifierList ';'` |
| `topLevelDefinition` | 16 | classes, misturas_enum, extensoes, tipos, external_variaveis, late_superior, nomes_de_declaracao, funcoes, augment_superior — `AUGMENT? LATE? varOrType initializedIdentifierList ';'` |
| `finalConstVarOrType` | 1 | comandos, late_local, campos_abstratos_estaticos — `LATE? FINAL type?` |
| `finalConstVarOrType` | 2 | comandos, late_local, campos_abstratos_estaticos — `CONST type?` |
| `finalConstVarOrType` | 3 | comandos, late_local, campos_abstratos_estaticos — `LATE? varOrType` |
| `finalVarOrType` | 1 | external_variaveis, campos_abstratos_estaticos — `FINAL type?` |
| `finalVarOrType` | 2 | external_variaveis, campos_abstratos_estaticos — `varOrType` |
| `varOrType` | 1 | late_superior, campos_abstratos_estaticos — `VAR` |
| `varOrType` | 2 | late_superior, campos_abstratos_estaticos — `type` |
| `functionBody` | 1 | funcoes, membros, await_e_incremento — `'=>' { startNonAsyncFunction(); } expression { endFunction(); } ';'` |
| `functionBody` | 2 | funcoes, membros, await_e_incremento — `{ startNonAsyncFunction(); } block { endFunction(); }` |
| `functionBody` | 3 | funcoes, membros, await_e_incremento — `ASYNC '=>' { startAsyncFunction(); } expression { endFunction(); } ';'` |
| `functionBody` | 4 | funcoes, membros, await_e_incremento — `(ASYNC | ASYNC '*' | SYNC '*') { startAsyncFunction(); } block { endFunction(); }` |
| `formalParameterList` | 1 | parametros, formais_de_funcao, tipo_funcao_grupos — `'(' ')'` |
| `formalParameterList` | 2 | parametros, formais_de_funcao, tipo_funcao_grupos — `'(' normalFormalParameters ','? ')'` |
| `formalParameterList` | 3 | parametros, formais_de_funcao, tipo_funcao_grupos — `'(' normalFormalParameters ',' optionalOrNamedFormalParameters ')'` |
| `formalParameterList` | 4 | parametros, formais_de_funcao, tipo_funcao_grupos — `'(' optionalOrNamedFormalParameters ')'` |
| `optionalOrNamedFormalParameters` | 1 | parametros, tipo_funcao_grupos — `optionalPositionalFormalParameters` |
| `optionalOrNamedFormalParameters` | 2 | parametros, tipo_funcao_grupos — `namedFormalParameters` |
| `normalFormalParameterNoMetadata` | 1 | parametros, formais_de_funcao — `functionFormalParameter` |
| `normalFormalParameterNoMetadata` | 2 | parametros, formais_de_funcao — `fieldFormalParameter` |
| `normalFormalParameterNoMetadata` | 3 | parametros, formais_de_funcao — `simpleFormalParameter` |
| `normalFormalParameterNoMetadata` | 4 | parametros, formais_de_funcao — `superFormalParameter` |
| `simpleFormalParameter` | 1 | parametros — `declaredIdentifier` |
| `simpleFormalParameter` | 2 | parametros — `COVARIANT? identifier` |
| `classDeclaration` | 1 | classes, modificadores_de_classe, augment_class — `AUGMENT? (classModifiers | mixinClassModifiers) CLASS typeWithParameters superclass? inter` |
| `classDeclaration` | 2 | classes, modificadores_de_classe, augment_class — `classModifiers MIXIN? CLASS mixinApplicationClass` |
| `classModifiers` | 1 | modificadores_de_classe, classes — `SEALED` |
| `classModifiers` | 2 | modificadores_de_classe, classes — `ABSTRACT? (BASE | INTERFACE | FINAL)?` |
| `superclass` | 1 | classes, misturas_enum — `EXTENDS typeNotVoidNotFunction mixins?` |
| `superclass` | 2 | classes, misturas_enum — `mixins` |
| `classMemberDeclaration` | 1 | membros, campos_abstratos_estaticos, construtores — `AUGMENT? methodSignature functionBody` |
| `classMemberDeclaration` | 2 | membros, campos_abstratos_estaticos, construtores — `AUGMENT? declaration ';'` |
| `extensionTypeDeclaration` | 1 | extensoes, augment_extension_type — `EXTENSION TYPE CONST? typeWithParameters representationDeclaration interfaces? LBRACE (met` |
| `extensionTypeDeclaration` | 2 | extensoes, augment_extension_type — `AUGMENT EXTENSION TYPE typeWithParameters interfaces? LBRACE (metadata extensionTypeMember` |
| `extensionDeclaration` | 1 | extensoes, extensao_anonima_operadores, augment_extension — `EXTENSION typeIdentifierNotType? typeParameters? ON type extensionBody` |
| `extensionDeclaration` | 2 | extensoes, extensao_anonima_operadores, augment_extension — `AUGMENT EXTENSION typeIdentifierNotType typeParameters? extensionBody` |
| `methodSignature` | 1 | membros, construtores, inicializadores — `constructorSignature initializers` |
| `methodSignature` | 2 | membros, construtores, inicializadores — `factoryConstructorSignature` |
| `methodSignature` | 3 | membros, construtores, inicializadores — `STATIC? functionSignature` |
| `methodSignature` | 4 | membros, construtores, inicializadores — `STATIC? getterSignature` |
| `methodSignature` | 5 | membros, construtores, inicializadores — `STATIC? setterSignature` |
| `methodSignature` | 6 | membros, construtores, inicializadores — `operatorSignature` |
| `methodSignature` | 7 | membros, construtores, inicializadores — `constructorSignature` |
| `declaration` | 1 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL? factoryConstructorSignature` |
| `declaration` | 2 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL constantConstructorSignature` |
| `declaration` | 3 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL constructorSignature` |
| `declaration` | 4 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL? STATIC? getterSignature` |
| `declaration` | 5 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL? STATIC? setterSignature` |
| `declaration` | 6 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL? STATIC? functionSignature` |
| `declaration` | 7 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL (STATIC? finalVarOrType | COVARIANT varOrType) identifierList` |
| `declaration` | 8 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `EXTERNAL? operatorSignature` |
| `declaration` | 9 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `ABSTRACT (finalVarOrType | COVARIANT varOrType) identifierList` |
| `declaration` | 10 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `STATIC (FINAL | CONST) type? initializedIdentifierList` |
| `declaration` | 11 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `STATIC LATE FINAL type? initializedIdentifierList` |
| `declaration` | 12 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `STATIC LATE? varOrType initializedIdentifierList` |
| `declaration` | 13 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `COVARIANT LATE FINAL type? identifierList` |
| `declaration` | 14 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `COVARIANT LATE? varOrType initializedIdentifierList` |
| `declaration` | 15 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `LATE? (FINAL type? | varOrType) initializedIdentifierList` |
| `declaration` | 16 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `redirectingFactoryConstructorSignature` |
| `declaration` | 17 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `constantConstructorSignature (redirection | initializers)?` |
| `declaration` | 18 | campos_abstratos_estaticos, campo_covariante, membros, construtores — `constructorSignature (redirection | initializers)?` |
| `operator` | 1 | extensao_anonima_operadores, membros — `'~'` |
| `operator` | 2 | extensao_anonima_operadores, membros — `binaryOperator` |
| `operator` | 3 | extensao_anonima_operadores, membros — `'[' ']'` |
| `operator` | 4 | extensao_anonima_operadores, membros — `'[' ']' '='` |
| `binaryOperator` | 1 | extensao_anonima_operadores, binario_* — `multiplicativeOperator` |
| `binaryOperator` | 2 | extensao_anonima_operadores, binario_* — `additiveOperator` |
| `binaryOperator` | 3 | extensao_anonima_operadores, binario_* — `shiftOperator` |
| `binaryOperator` | 4 | extensao_anonima_operadores, binario_* — `relationalOperator` |
| `binaryOperator` | 5 | extensao_anonima_operadores, binario_* — `'=='` |
| `binaryOperator` | 6 | extensao_anonima_operadores, binario_* — `bitwiseOperator` |
| `identifierOrNew` | 1 | construtores, this_e_tearoff, misturas_enum — `identifier` |
| `identifierOrNew` | 2 | construtores, this_e_tearoff, misturas_enum — `NEW` |
| `initializerListEntry` | 1 | inicializadores — `SUPER arguments` |
| `initializerListEntry` | 2 | inicializadores — `SUPER '.' identifierOrNew arguments` |
| `initializerListEntry` | 3 | inicializadores — `fieldInitializer` |
| `initializerListEntry` | 4 | inicializadores — `assertion` |
| `initializerExpression` | 1 | inicializadores — `throwExpression` |
| `initializerExpression` | 2 | inicializadores — `assignableExpression assignmentOperator expression` |
| `initializerExpression` | 3 | inicializadores — `conditionalExpression` |
| `initializerExpression` | 4 | inicializadores — `cascade` |
| `enumEntry` | 1 | misturas_enum, padroes_constantes_e_resto — `metadata AUGMENT? identifier argumentPart?` |
| `enumEntry` | 2 | misturas_enum, padroes_constantes_e_resto — `metadata AUGMENT? identifier typeArguments? '.' identifierOrNew arguments` |
| `metadatum` | 1 | anotacao_de_diretiva, cabecalho — `constructorDesignation arguments` |
| `metadatum` | 2 | anotacao_de_diretiva, cabecalho — `identifier` |
| `metadatum` | 3 | anotacao_de_diretiva, cabecalho — `qualifiedName` |
| `expression` | 1 | expressoes, padroes, funcoes — `patternAssignment` |
| `expression` | 2 | expressoes, padroes, funcoes — `functionExpression` |
| `expression` | 3 | expressoes, padroes, funcoes — `throwExpression` |
| `expression` | 4 | expressoes, padroes, funcoes — `assignableExpression assignmentOperator expression` |
| `expression` | 5 | expressoes, padroes, funcoes — `conditionalExpression` |
| `expression` | 6 | expressoes, padroes, funcoes — `cascade` |
| `expressionWithoutCascade` | 1 | expressoes — `functionExpressionWithoutCascade` |
| `expressionWithoutCascade` | 2 | expressoes — `throwExpressionWithoutCascade` |
| `expressionWithoutCascade` | 3 | expressoes — `assignableExpression assignmentOperator expressionWithoutCascade` |
| `expressionWithoutCascade` | 4 | expressoes — `conditionalExpression` |
| `primary` | 1 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `thisExpression` |
| `primary` | 2 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `SUPER unconditionalAssignableSelector` |
| `primary` | 3 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `SUPER argumentPart` |
| `primary` | 4 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `functionPrimary` |
| `primary` | 5 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `literal` |
| `primary` | 6 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `identifier` |
| `primary` | 7 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `newExpression` |
| `primary` | 8 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `constObjectExpression` |
| `primary` | 9 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `constructorInvocation` |
| `primary` | 10 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `'(' expression ')'` |
| `primary` | 11 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `constructorTearoff` |
| `primary` | 12 | this_e_tearoff, literais via registros/colecoes/strings, switch_expressao_comando — `switchExpression` |
| `constructorInvocation` | 1 | this_e_tearoff — `typeName typeArguments '.' NEW arguments` |
| `constructorInvocation` | 2 | this_e_tearoff — `typeName '.' NEW arguments` |
| `literal` | 1 | numeros, strings, registros, colecoes, literal_simbolo — `nullLiteral` |
| `literal` | 2 | numeros, strings, registros, colecoes, literal_simbolo — `booleanLiteral` |
| `literal` | 3 | numeros, strings, registros, colecoes, literal_simbolo — `numericLiteral` |
| `literal` | 4 | numeros, strings, registros, colecoes, literal_simbolo — `stringLiteral` |
| `literal` | 5 | numeros, strings, registros, colecoes, literal_simbolo — `symbolLiteral` |
| `literal` | 6 | numeros, strings, registros, colecoes, literal_simbolo — `setOrMapLiteral` |
| `literal` | 7 | numeros, strings, registros, colecoes, literal_simbolo — `listLiteral` |
| `literal` | 8 | numeros, strings, registros, colecoes, literal_simbolo — `recordLiteral` |
| `numericLiteral` | 1 | numeros — `NUMBER` |
| `numericLiteral` | 2 | numeros — `HEX_NUMBER` |
| `booleanLiteral` | 1 | padroes_constantes_e_resto — `TRUE` |
| `booleanLiteral` | 2 | padroes_constantes_e_resto — `FALSE` |
| `recordLiteralNoConst` | 1 | registros, tipo_funcao_grupos — `'(' ')'` |
| `recordLiteralNoConst` | 2 | registros, tipo_funcao_grupos — `'(' expression ',' ')'` |
| `recordLiteralNoConst` | 3 | registros, tipo_funcao_grupos — `'(' label expression ','? ')'` |
| `recordLiteralNoConst` | 4 | registros, tipo_funcao_grupos — `'(' recordField (',' recordField)+ ','? ')'` |
| `element` | 1 | colecoes, elemento_nulo_assert — `nullAwareExpressionElement` |
| `element` | 2 | colecoes, elemento_nulo_assert — `nullAwareMapElement` |
| `element` | 3 | colecoes, elemento_nulo_assert — `expressionElement` |
| `element` | 4 | colecoes, elemento_nulo_assert — `mapElement` |
| `element` | 5 | colecoes, elemento_nulo_assert — `spreadElement` |
| `element` | 6 | colecoes, elemento_nulo_assert — `ifElement` |
| `element` | 7 | colecoes, elemento_nulo_assert — `forElement` |
| `nullAwareMapElement` | 1 | colecoes, elemento_nulo_assert — `'?' expression ':' '?'? expression` |
| `nullAwareMapElement` | 2 | colecoes, elemento_nulo_assert — `expression ':' '?' expression` |
| `functionExpressionBody` | 1 | expressoes, funcoes — `'=>' { startNonAsyncFunction(); } expression { endFunction(); }` |
| `functionExpressionBody` | 2 | expressoes, funcoes — `ASYNC '=>' { startAsyncFunction(); } expression { endFunction(); }` |
| `functionExpressionWithoutCascadeBody` | 1 | expressoes — `'=>' { startNonAsyncFunction(); } expressionWithoutCascade { endFunction(); }` |
| `functionExpressionWithoutCascadeBody` | 2 | expressoes — `ASYNC '=>' { startAsyncFunction(); } expressionWithoutCascade { endFunction(); }` |
| `functionPrimaryBody` | 1 | expressoes, funcoes — `{ startNonAsyncFunction(); } block { endFunction(); }` |
| `functionPrimaryBody` | 2 | expressoes, funcoes — `(ASYNC | ASYNC '*' | SYNC '*') { startAsyncFunction(); } block { endFunction(); }` |
| `cascade` | 1 | expressoes — `cascade '..' cascadeSection` |
| `cascade` | 2 | expressoes — `conditionalExpression ('?..' | '..') cascadeSection` |
| `cascadeSelector` | 1 | expressoes — `'[' expression ']'` |
| `cascadeSelector` | 2 | expressoes — `identifier` |
| `cascadeSectionTail` | 1 | expressoes — `cascadeAssignment` |
| `cascadeSectionTail` | 2 | expressoes — `selector* (assignableSelector cascadeAssignment)?` |
| `assignmentOperator` | 1 | atribuicao_* — `'='` |
| `assignmentOperator` | 2 | atribuicao_* — `compoundAssignmentOperator` |
| `compoundAssignmentOperator` | 1 | atribuicao_*, deslocamento_separado — `'*='` |
| `compoundAssignmentOperator` | 2 | atribuicao_*, deslocamento_separado — `'/='` |
| `compoundAssignmentOperator` | 3 | atribuicao_*, deslocamento_separado — `'~/='` |
| `compoundAssignmentOperator` | 4 | atribuicao_*, deslocamento_separado — `'%='` |
| `compoundAssignmentOperator` | 5 | atribuicao_*, deslocamento_separado — `'+='` |
| `compoundAssignmentOperator` | 6 | atribuicao_*, deslocamento_separado — `'-='` |
| `compoundAssignmentOperator` | 7 | atribuicao_*, deslocamento_separado — `'<<='` |
| `compoundAssignmentOperator` | 8 | atribuicao_*, deslocamento_separado — `'>' '>' '>' '='` |
| `compoundAssignmentOperator` | 9 | atribuicao_*, deslocamento_separado — `'>' '>' '='` |
| `compoundAssignmentOperator` | 10 | atribuicao_*, deslocamento_separado — `'&='` |
| `compoundAssignmentOperator` | 11 | atribuicao_*, deslocamento_separado — `'^='` |
| `compoundAssignmentOperator` | 12 | atribuicao_*, deslocamento_separado — `'|='` |
| `compoundAssignmentOperator` | 13 | atribuicao_*, deslocamento_separado — `'??='` |
| `equalityExpression` | 1 | binario_==, binario_!=, expressoes — `relationalExpression (equalityOperator relationalExpression)?` |
| `equalityExpression` | 2 | binario_==, binario_!=, expressoes — `SUPER equalityOperator relationalExpression` |
| `equalityOperator` | 1 | binario_==, binario_!= — `'=='` |
| `equalityOperator` | 2 | binario_==, binario_!= — `'!='` |
| `relationalExpression` | 1 | binario_*, expressoes — `bitwiseOrExpression (typeTest | typeCast | relationalOperator bitwiseOrExpression)?` |
| `relationalExpression` | 2 | binario_*, expressoes — `SUPER relationalOperator bitwiseOrExpression` |
| `relationalOperator` | 1 | binario_>, binario_>=, binario_<, binario_<=, deslocamento_separado — `'>' '='` |
| `relationalOperator` | 2 | binario_>, binario_>=, binario_<, binario_<=, deslocamento_separado — `'>'` |
| `relationalOperator` | 3 | binario_>, binario_>=, binario_<, binario_<=, deslocamento_separado — `'<='` |
| `relationalOperator` | 4 | binario_>, binario_>=, binario_<, binario_<=, deslocamento_separado — `'<'` |
| `bitwiseOrExpression` | 1 | binario_| — `bitwiseXorExpression ('|' bitwiseXorExpression)*` |
| `bitwiseOrExpression` | 2 | binario_| — `SUPER ('|' bitwiseXorExpression)+` |
| `bitwiseXorExpression` | 1 | binario_^ — `bitwiseAndExpression ('^' bitwiseAndExpression)*` |
| `bitwiseXorExpression` | 2 | binario_^ — `SUPER ('^' bitwiseAndExpression)+` |
| `bitwiseAndExpression` | 1 | binario_& — `shiftExpression ('&' shiftExpression)*` |
| `bitwiseAndExpression` | 2 | binario_& — `SUPER ('&' shiftExpression)+` |
| `bitwiseOperator` | 1 | binario_&, binario_^, binario_| — `'&'` |
| `bitwiseOperator` | 2 | binario_&, binario_^, binario_| — `'^'` |
| `bitwiseOperator` | 3 | binario_&, binario_^, binario_| — `'|'` |
| `shiftExpression` | 1 | binario_<<, binario_>>, binario_>>>, deslocamento_separado — `additiveExpression (shiftOperator additiveExpression)*` |
| `shiftExpression` | 2 | binario_<<, binario_>>, binario_>>>, deslocamento_separado — `SUPER (shiftOperator additiveExpression)+` |
| `shiftOperator` | 1 | binario_<<, binario_>>, binario_>>>, deslocamento_separado — `'<<'` |
| `shiftOperator` | 2 | binario_<<, binario_>>, binario_>>>, deslocamento_separado — `'>' '>' '>'` |
| `shiftOperator` | 3 | binario_<<, binario_>>, binario_>>>, deslocamento_separado — `'>' '>'` |
| `additiveExpression` | 1 | binario_+, binario_- — `multiplicativeExpression (additiveOperator multiplicativeExpression)*` |
| `additiveExpression` | 2 | binario_+, binario_- — `SUPER (additiveOperator multiplicativeExpression)+` |
| `additiveOperator` | 1 | binario_+, binario_- — `'+'` |
| `additiveOperator` | 2 | binario_+, binario_- — `'-'` |
| `multiplicativeExpression` | 1 | binario_*, binario_/, binario_~/, binario_% — `unaryExpression (multiplicativeOperator unaryExpression)*` |
| `multiplicativeExpression` | 2 | binario_*, binario_/, binario_~/, binario_% — `SUPER (multiplicativeOperator unaryExpression)+` |
| `multiplicativeOperator` | 1 | binario_*, binario_/, binario_~/, binario_% — `'*'` |
| `multiplicativeOperator` | 2 | binario_*, binario_/, binario_~/, binario_% — `'/'` |
| `multiplicativeOperator` | 3 | binario_*, binario_/, binario_~/, binario_% — `'%'` |
| `multiplicativeOperator` | 4 | binario_*, binario_/, binario_~/, binario_% — `'~/'` |
| `unaryExpression` | 1 | await_e_incremento, expressoes — `prefixOperator unaryExpression` |
| `unaryExpression` | 2 | await_e_incremento, expressoes — `awaitExpression` |
| `unaryExpression` | 3 | await_e_incremento, expressoes — `postfixExpression` |
| `unaryExpression` | 4 | await_e_incremento, expressoes — `(minusOperator | tildeOperator) SUPER` |
| `unaryExpression` | 5 | await_e_incremento, expressoes — `incrementOperator assignableExpression` |
| `prefixOperator` | 1 | await_e_incremento, expressoes — `minusOperator` |
| `prefixOperator` | 2 | await_e_incremento, expressoes — `negationOperator` |
| `prefixOperator` | 3 | await_e_incremento, expressoes — `tildeOperator` |
| `postfixExpression` | 1 | await_e_incremento, seletor_* — `assignableExpression postfixOperator` |
| `postfixExpression` | 2 | await_e_incremento, seletor_* — `primary selector*` |
| `selector` | 1 | seletor_* — `'!'` |
| `selector` | 2 | seletor_* — `assignableSelector` |
| `selector` | 3 | seletor_* — `argumentPart` |
| `selector` | 4 | seletor_* — `typeArguments` |
| `incrementOperator` | 1 | await_e_incremento — `'++'` |
| `incrementOperator` | 2 | await_e_incremento — `'--'` |
| `assignableExpression` | 1 | atribuicao_*, await_e_incremento — `SUPER unconditionalAssignableSelector` |
| `assignableExpression` | 2 | atribuicao_*, await_e_incremento — `primary assignableSelectorPart` |
| `assignableExpression` | 3 | atribuicao_*, await_e_incremento — `identifier` |
| `unconditionalAssignableSelector` | 1 | seletor_* — `'[' expression ']'` |
| `unconditionalAssignableSelector` | 2 | seletor_* — `'.' identifier` |
| `assignableSelector` | 1 | seletor_* — `unconditionalAssignableSelector` |
| `assignableSelector` | 2 | seletor_* — `'?.' identifier` |
| `assignableSelector` | 3 | seletor_* — `'?' '[' expression ']'` |
| `identifier` | 1 | identificadores, dynamic_local, late_local — `IDENTIFIER` |
| `identifier` | 2 | identificadores, dynamic_local, late_local — `builtInIdentifier` |
| `identifier` | 3 | identificadores, dynamic_local, late_local — `otherIdentifier` |
| `identifier` | 4 | identificadores, dynamic_local, late_local — `{ asyncEtcPredicate(getCurrentToken().getType()) }? (AWAIT|YIELD)` |
| `qualifiedName` | 1 | anotacao_de_diretiva, this_e_tearoff — `typeIdentifier '.' identifierOrNew` |
| `qualifiedName` | 2 | anotacao_de_diretiva, this_e_tearoff — `typeIdentifier '.' typeIdentifier '.' identifierOrNew` |
| `typeIdentifierNotType` | 1 | identificadores, dynamic_local — `IDENTIFIER` |
| `typeIdentifierNotType` | 2 | identificadores, dynamic_local — `DYNAMIC` |
| `typeIdentifierNotType` | 3 | identificadores, dynamic_local — `otherIdentifierNotType` |
| `typeIdentifierNotType` | 4 | identificadores, dynamic_local — `{ asyncEtcPredicate(getCurrentToken().getType()) }? (AWAIT|YIELD)` |
| `typeIdentifier` | 1 | configuracao, tipos — `typeIdentifierNotType` |
| `typeIdentifier` | 2 | configuracao, tipos — `TYPE` |
| `relationalPattern` | 1 | padroes, switch — `(equalityOperator | relationalOperator) bitwiseOrExpression` |
| `relationalPattern` | 2 | padroes, switch — `unaryPattern` |
| `unaryPattern` | 1 | padroes_constantes_e_resto, padroes — `castPattern` |
| `unaryPattern` | 2 | padroes_constantes_e_resto, padroes — `nullCheckPattern` |
| `unaryPattern` | 3 | padroes_constantes_e_resto, padroes — `nullAssertPattern` |
| `unaryPattern` | 4 | padroes_constantes_e_resto, padroes — `primaryPattern` |
| `primaryPattern` | 1 | padroes, padroes_constantes_e_resto — `constantPattern` |
| `primaryPattern` | 2 | padroes, padroes_constantes_e_resto — `variablePattern` |
| `primaryPattern` | 3 | padroes, padroes_constantes_e_resto — `parenthesizedPattern` |
| `primaryPattern` | 4 | padroes, padroes_constantes_e_resto — `listPattern` |
| `primaryPattern` | 5 | padroes, padroes_constantes_e_resto — `mapPattern` |
| `primaryPattern` | 6 | padroes, padroes_constantes_e_resto — `recordPattern` |
| `primaryPattern` | 7 | padroes, padroes_constantes_e_resto — `objectPattern` |
| `constantPattern` | 1 | padroes_constantes_e_resto — `booleanLiteral` |
| `constantPattern` | 2 | padroes_constantes_e_resto — `nullLiteral` |
| `constantPattern` | 3 | padroes_constantes_e_resto — `'-'? numericLiteral` |
| `constantPattern` | 4 | padroes_constantes_e_resto — `stringLiteral` |
| `constantPattern` | 5 | padroes_constantes_e_resto — `symbolLiteral` |
| `constantPattern` | 6 | padroes_constantes_e_resto — `identifier` |
| `constantPattern` | 7 | padroes_constantes_e_resto — `qualifiedName` |
| `constantPattern` | 8 | padroes_constantes_e_resto — `constObjectExpression` |
| `constantPattern` | 9 | padroes_constantes_e_resto — `CONST typeArguments? '[' elements? ']'` |
| `constantPattern` | 10 | padroes_constantes_e_resto — `CONST typeArguments? LBRACE elements? RBRACE` |
| `constantPattern` | 11 | padroes_constantes_e_resto — `CONST '(' expression ')'` |
| `listPatternElement` | 1 | padroes_constantes_e_resto, padroes — `pattern` |
| `listPatternElement` | 2 | padroes_constantes_e_resto, padroes — `restPattern` |
| `mapPatternEntry` | 1 | atribuicao_padrao_mapa — `expression ':' pattern` |
| `mapPatternEntry` | 2 | atribuicao_padrao_mapa — `'...'` |
| `outerPattern` | 1 | padroes, atribuicao_padrao_mapa, prefixo_for_in — `parenthesizedPattern` |
| `outerPattern` | 2 | padroes, atribuicao_padrao_mapa, prefixo_for_in — `listPattern` |
| `outerPattern` | 3 | padroes, atribuicao_padrao_mapa, prefixo_for_in — `mapPattern` |
| `outerPattern` | 4 | padroes, atribuicao_padrao_mapa, prefixo_for_in — `recordPattern` |
| `outerPattern` | 5 | padroes, atribuicao_padrao_mapa, prefixo_for_in — `objectPattern` |
| `nonLabelledStatement` | 1 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `block` |
| `nonLabelledStatement` | 2 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `localVariableDeclaration` |
| `nonLabelledStatement` | 3 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `forStatement` |
| `nonLabelledStatement` | 4 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `whileStatement` |
| `nonLabelledStatement` | 5 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `doStatement` |
| `nonLabelledStatement` | 6 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `switchStatement` |
| `nonLabelledStatement` | 7 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `ifStatement` |
| `nonLabelledStatement` | 8 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `rethrowStatement` |
| `nonLabelledStatement` | 9 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `tryStatement` |
| `nonLabelledStatement` | 10 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `breakStatement` |
| `nonLabelledStatement` | 11 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `continueStatement` |
| `nonLabelledStatement` | 12 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `returnStatement` |
| `nonLabelledStatement` | 13 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `localFunctionDeclaration` |
| `nonLabelledStatement` | 14 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `assertStatement` |
| `nonLabelledStatement` | 15 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `yieldStatement` |
| `nonLabelledStatement` | 16 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `yieldEachStatement` |
| `nonLabelledStatement` | 17 | comandos, excecoes, switch, funcoes, rotulos_e_assert, elemento_nulo_assert — `expressionStatement` |
| `localVariableDeclaration` | 1 | late_local, padroes, comandos — `metadata initializedVariableDeclaration ';'` |
| `localVariableDeclaration` | 2 | late_local, padroes, comandos — `metadata patternVariableDeclaration ';'` |
| `forLoopParts` | 1 | comandos, inicializador_for, prefixo_for_in — `forInLoopPrefix IN expression` |
| `forLoopParts` | 2 | comandos, inicializador_for, prefixo_for_in — `forInitializerStatement expression? ';' expressionList?` |
| `forInLoopPrefix` | 1 | prefixo_for_in — `metadata declaredIdentifier` |
| `forInLoopPrefix` | 2 | prefixo_for_in — `metadata outerPatternDeclarationPrefix` |
| `forInLoopPrefix` | 3 | prefixo_for_in — `identifier` |
| `forInitializerStatement` | 1 | inicializador_for, comandos — `localVariableDeclaration` |
| `forInitializerStatement` | 2 | inicializador_for, comandos — `expression? ';'` |
| `onPart` | 1 | excecoes — `catchPart block` |
| `onPart` | 2 | excecoes — `ON typeNotVoid catchPart? block` |
| `libraryNameBody` | 1 | cabecalho, augmentacao — `LIBRARY dottedIdentifierList?` |
| `libraryNameBody` | 2 | cabecalho, augmentacao — `AUGMENT LIBRARY uri` |
| `importOrExport` | 1 | configuracao, import_deferred, augmentacao, parte — `libraryImport` |
| `importOrExport` | 2 | configuracao, import_deferred, augmentacao, parte — `libraryAugmentImport` |
| `importOrExport` | 3 | configuracao, import_deferred, augmentacao, parte — `libraryExport` |
| `combinator` | 1 | import_deferred, configuracao — `SHOW identifierList` |
| `combinator` | 2 | import_deferred, configuracao — `HIDE identifierList` |
| `type` | 1 | tipos, tipo_funcao_grupos — `functionType '?'?` |
| `type` | 2 | tipos, tipo_funcao_grupos — `typeNotFunction` |
| `typeNotVoid` | 1 | tipos, excecoes — `functionType '?'?` |
| `typeNotVoid` | 2 | tipos, excecoes — `recordType '?'?` |
| `typeNotVoid` | 3 | tipos, excecoes — `typeNotVoidNotFunction '?'?` |
| `typeNotFunction` | 1 | tipos — `typeNotVoidNotFunction '?'?` |
| `typeNotFunction` | 2 | tipos — `recordType '?'?` |
| `typeNotFunction` | 3 | tipos — `VOID` |
| `typeNotVoidNotFunction` | 1 | classes, misturas_enum — `typeName typeArguments?` |
| `typeNotVoidNotFunction` | 2 | classes, misturas_enum — `typeNamedFunction` |
| `recordType` | 1 | tipos, tipo_funcao_grupos — `'(' ')'` |
| `recordType` | 2 | tipos, tipo_funcao_grupos — `'(' recordTypeFields ',' recordTypeNamedFields ')'` |
| `recordType` | 3 | tipos, tipo_funcao_grupos — `'(' recordTypeFields ','? ')'` |
| `recordType` | 4 | tipos, tipo_funcao_grupos — `'(' recordTypeNamedFields ')'` |
| `typeAlias` | 1 | tipos, typedef_antigo, tipo_funcao_grupos, augment_superior — `AUGMENT? TYPEDEF typeWithParameters '=' type ';'` |
| `typeAlias` | 2 | tipos, typedef_antigo, tipo_funcao_grupos, augment_superior — `AUGMENT? TYPEDEF functionTypeAlias` |
| `functionPrefix` | 1 | typedef_antigo — `type identifier` |
| `functionPrefix` | 2 | typedef_antigo — `identifier` |
| `parameterTypeList` | 1 | tipo_funcao_grupos, tipos — `'(' ')'` |
| `parameterTypeList` | 2 | tipo_funcao_grupos, tipos — `'(' normalParameterTypes ',' optionalParameterTypes ')'` |
| `parameterTypeList` | 3 | tipo_funcao_grupos, tipos — `'(' normalParameterTypes ','? ')'` |
| `parameterTypeList` | 4 | tipo_funcao_grupos, tipos — `'(' optionalParameterTypes ')'` |
| `normalParameterType` | 1 | tipo_funcao_grupos — `metadata typedIdentifier` |
| `normalParameterType` | 2 | tipo_funcao_grupos — `metadata type` |
| `optionalParameterTypes` | 1 | tipo_funcao_grupos — `optionalPositionalParameterTypes` |
| `optionalParameterTypes` | 2 | tipo_funcao_grupos — `namedParameterTypes` |
| `constructorDesignation` | 1 | this_e_tearoff, anotacao_de_diretiva — `typeIdentifier` |
| `constructorDesignation` | 2 | this_e_tearoff, anotacao_de_diretiva — `qualifiedName` |
| `constructorDesignation` | 3 | this_e_tearoff, anotacao_de_diretiva — `typeName typeArguments ('.' identifierOrNew)?` |
| `singleLineString` | 1 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `RAW_SINGLE_LINE_STRING` |
| `singleLineString` | 2 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `SINGLE_LINE_STRING_SQ_BEGIN_END` |
| `singleLineString` | 3 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `SINGLE_LINE_STRING_SQ_BEGIN_MID expression (SINGLE_LINE_STRING_SQ_MID_MID expression)* SIN` |
| `singleLineString` | 4 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `SINGLE_LINE_STRING_DQ_BEGIN_END` |
| `singleLineString` | 5 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `SINGLE_LINE_STRING_DQ_BEGIN_MID expression (SINGLE_LINE_STRING_DQ_MID_MID expression)* SIN` |
| `multiLineString` | 1 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `RAW_MULTI_LINE_STRING` |
| `multiLineString` | 2 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `MULTI_LINE_STRING_SQ_BEGIN_END` |
| `multiLineString` | 3 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `MULTI_LINE_STRING_SQ_BEGIN_MID expression (MULTI_LINE_STRING_SQ_MID_MID expression)* MULTI` |
| `multiLineString` | 4 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `MULTI_LINE_STRING_DQ_BEGIN_END` |
| `multiLineString` | 5 | strings, string_simples_*, string_bruta_*, string_interpolada_* — `MULTI_LINE_STRING_DQ_BEGIN_MID expression (MULTI_LINE_STRING_DQ_MID_MID expression)* MULTI` |
| `reservedWord` | 1 | comandos, excecoes, classes, identificadores — `ASSERT` |
| `reservedWord` | 2 | comandos, excecoes, classes, identificadores — `BREAK` |
| `reservedWord` | 3 | comandos, excecoes, classes, identificadores — `CASE` |
| `reservedWord` | 4 | comandos, excecoes, classes, identificadores — `CATCH` |
| `reservedWord` | 5 | comandos, excecoes, classes, identificadores — `CLASS` |
| `reservedWord` | 6 | comandos, excecoes, classes, identificadores — `CONST` |
| `reservedWord` | 7 | comandos, excecoes, classes, identificadores — `CONTINUE` |
| `reservedWord` | 8 | comandos, excecoes, classes, identificadores — `DEFAULT` |
| `reservedWord` | 9 | comandos, excecoes, classes, identificadores — `DO` |
| `reservedWord` | 10 | comandos, excecoes, classes, identificadores — `ELSE` |
| `reservedWord` | 11 | comandos, excecoes, classes, identificadores — `ENUM` |
| `reservedWord` | 12 | comandos, excecoes, classes, identificadores — `EXTENDS` |
| `reservedWord` | 13 | comandos, excecoes, classes, identificadores — `FALSE` |
| `reservedWord` | 14 | comandos, excecoes, classes, identificadores — `FINAL` |
| `reservedWord` | 15 | comandos, excecoes, classes, identificadores — `FINALLY` |
| `reservedWord` | 16 | comandos, excecoes, classes, identificadores — `FOR` |
| `reservedWord` | 17 | comandos, excecoes, classes, identificadores — `IF` |
| `reservedWord` | 18 | comandos, excecoes, classes, identificadores — `IN` |
| `reservedWord` | 19 | comandos, excecoes, classes, identificadores — `IS` |
| `reservedWord` | 20 | comandos, excecoes, classes, identificadores — `NEW` |
| `reservedWord` | 21 | comandos, excecoes, classes, identificadores — `NULL` |
| `reservedWord` | 22 | comandos, excecoes, classes, identificadores — `RETHROW` |
| `reservedWord` | 23 | comandos, excecoes, classes, identificadores — `RETURN` |
| `reservedWord` | 24 | comandos, excecoes, classes, identificadores — `SUPER` |
| `reservedWord` | 25 | comandos, excecoes, classes, identificadores — `SWITCH` |
| `reservedWord` | 26 | comandos, excecoes, classes, identificadores — `THIS` |
| `reservedWord` | 27 | comandos, excecoes, classes, identificadores — `THROW` |
| `reservedWord` | 28 | comandos, excecoes, classes, identificadores — `TRUE` |
| `reservedWord` | 29 | comandos, excecoes, classes, identificadores — `TRY` |
| `reservedWord` | 30 | comandos, excecoes, classes, identificadores — `VAR` |
| `reservedWord` | 31 | comandos, excecoes, classes, identificadores — `VOID` |
| `reservedWord` | 32 | comandos, excecoes, classes, identificadores — `WHILE` |
| `reservedWord` | 33 | comandos, excecoes, classes, identificadores — `WITH` |
| `builtInIdentifier` | 1 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `ABSTRACT` |
| `builtInIdentifier` | 2 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `AS` |
| `builtInIdentifier` | 3 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `AUGMENT` |
| `builtInIdentifier` | 4 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `COVARIANT` |
| `builtInIdentifier` | 5 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `DEFERRED` |
| `builtInIdentifier` | 6 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `DYNAMIC` |
| `builtInIdentifier` | 7 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `EXPORT` |
| `builtInIdentifier` | 8 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `EXTENSION` |
| `builtInIdentifier` | 9 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `EXTERNAL` |
| `builtInIdentifier` | 10 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `FACTORY` |
| `builtInIdentifier` | 11 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `FUNCTION` |
| `builtInIdentifier` | 12 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `GET` |
| `builtInIdentifier` | 13 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `IMPLEMENTS` |
| `builtInIdentifier` | 14 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `IMPORT` |
| `builtInIdentifier` | 15 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `INTERFACE` |
| `builtInIdentifier` | 16 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `LATE` |
| `builtInIdentifier` | 17 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `LIBRARY` |
| `builtInIdentifier` | 18 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `OPERATOR` |
| `builtInIdentifier` | 19 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `MIXIN` |
| `builtInIdentifier` | 20 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `PART` |
| `builtInIdentifier` | 21 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `REQUIRED` |
| `builtInIdentifier` | 22 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `SET` |
| `builtInIdentifier` | 23 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `STATIC` |
| `builtInIdentifier` | 24 | identificadores, dynamic_local, campos_abstratos_estaticos, anotacao_de_diretiva — `TYPEDEF` |
| `otherIdentifierNotType` | 1 | switch, funcoes, import_deferred — `ASYNC` |
| `otherIdentifierNotType` | 2 | switch, funcoes, import_deferred — `BASE` |
| `otherIdentifierNotType` | 3 | switch, funcoes, import_deferred — `HIDE` |
| `otherIdentifierNotType` | 4 | switch, funcoes, import_deferred — `OF` |
| `otherIdentifierNotType` | 5 | switch, funcoes, import_deferred — `ON` |
| `otherIdentifierNotType` | 6 | switch, funcoes, import_deferred — `SEALED` |
| `otherIdentifierNotType` | 7 | switch, funcoes, import_deferred — `SHOW` |
| `otherIdentifierNotType` | 8 | switch, funcoes, import_deferred — `SYNC` |
| `otherIdentifierNotType` | 9 | switch, funcoes, import_deferred — `WHEN` |
| `otherIdentifier` | 1 | tipos, dynamic_local — `otherIdentifierNotType` |
| `otherIdentifier` | 2 | tipos, dynamic_local — `TYPE` |

Total de alternativas com escolha: 424.
