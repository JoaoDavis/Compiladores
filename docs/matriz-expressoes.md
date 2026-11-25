# Matriz de expressões Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz está em construção e não
certifica conformidade integral da issue #5.

| Produção ou alternativa | Cobertura automatizada | Pendente |
|---|---|---|
| Operadores binários e de atribuição | `verificar_operadores_binarios` verifica os 35 operadores, operandos, categoria e faixa na API; `verificar_matriz_precedencia` verifica pares dos 21 operadores binários, exceto repetições relacionais e de igualdade; `teste_cli.cmake` verifica cada operador e operando ausente | Alvos inválidos de atribuição e padrões; combinações não associativas |
| Condicional | Associação à direita, atribuição no ramo falso e cascata no ramo verdadeiro | Outras combinações de ramos, erros e recuperação pela CLI |
| `throw` | Operando composto, posição inválida em operando binário | Cascatas, condicionais e recuperação pela CLI |
| Incremento | Nomes e acessos válidos; literal, coleção e agrupamentos inválidos | Demais seletores, posições, faixas e CLI |
| Instanciação explícita | Argumentos obrigatórios, faixa de chamada, recuperação e CLI | Designações e argumentos genéricos e nomeados |
| Cascatas e seletores | Exemplos de chamadas, índices, atribuições, aninhamento, cascata nula e `f<int> + 1` junto de comparações | Todas as alternativas e combinações da gramática, faixas e recuperação; auditar a desambiguação de genéricos e tipos complexos |
| Primárias, literais, funções e `switch` | Exemplos representativos nos testes da API | Matriz de alternativas, entradas inválidas, AST e CLI |
| Strings adjacentes e registros constantes | API verifica interpolação em segmento adjacente e registros constantes; CLI verifica aceitação e rejeição de `const (a)` | Conferir demais alternativas, faixas e recuperação |
| Símbolos e funções anônimas | API e CLI verificam `#void`, operadores de símbolo, gerador `sync*` e rejeitam `#=`, `sync =>` e `async* =>` | Outros operadores e formas genéricas, AST e faixas |
| Seletores e atribuições compostas | API e CLI rejeitam `a.[b]`, seletor após incremento e atribuição composta a padrão | Demais alternativas e recuperação aninhada |
| Seletores após argumentos de tipo | API verifica `f<T>[0]` e sua AST, acesso nulo, asserção e cascata; rejeita `a++<T>` | Demais ambiguidades entre genéricos e comparações |
| Operadores de tipo | `is!`, `as` e rejeição de `as !T` | Tipos e operadores em todos os contextos, faixas e CLI |

Cada linha pendente precisa ser desdobrada em casos válidos e inválidos e
confrontada com a gramática antes de considerar a cobertura completa.
