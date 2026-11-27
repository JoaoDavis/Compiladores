# Matriz de expressões Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz está em construção e não
certifica conformidade integral da issue #5.

| Produção ou alternativa | Cobertura automatizada | Pendente |
|---|---|---|
| Operadores binários e de atribuição | `verificar_operadores_binarios` verifica os 35 operadores, operandos, categoria e faixa na API; a matriz verifica pares dos 21 operadores binários e dos 14 de atribuição, incluindo a rejeição de pares relacionais ou de igualdade não associativos. `verificar_operadores_maior_separados` cobre precedência, faixas e recuperação com `>` e `=` em tokens separados. A CLI verifica operadores com operandos presentes e ausentes, inclusive dois erros separados por uma cascata válida | Casos inválidos adicionais de atribuição a seletor e padrão |
| Condicional | Associação à direita, atribuição no ramo falso e cascata agrupada no ramo verdadeiro. A API distingue índice nulo de ramo com lista e verifica a faixa da lista. A CLI verifica um índice nulo no ramo verdadeiro e um condicional com lista no ramo falso | Outras combinações de ramos, erros e recuperação pela CLI |
| `throw` | Operando composto, posição inválida em operando binário | Cascatas, condicionais e recuperação pela CLI |
| Incremento | Nomes e acessos válidos; literal, coleção e agrupamentos inválidos | Demais seletores, posições, faixas e CLI |
| Instanciação explícita | Argumentos obrigatórios, faixa de chamada e designações simples, qualificadas, genéricas e nomeadas. API e CLI incluem `new p.C.new()` e rejeitam uma designação com quatro segmentos | Verificar a AST e as faixas de cada forma de designação |
| Cascatas e seletores | Chamadas, índices, atribuições, aninhamento e cascata nula. API e CLI rejeitam `obj..x.new()` e verificam a recuperação na declaração seguinte. O corpus combina seletores de cascata com chamadas, argumentos de tipo e atribuições | Verificar a AST e as faixas das combinações de seletores no corpus |
| Primárias, literais, funções e `switch` | API verifica categorias, faixas e linhas de literais; API e CLI incluem funções e `switch`; campos nomeados de registros têm nós próprios com nome e valor | Matriz de alternativas, entradas inválidas, AST e CLI |
| Strings adjacentes e registros constantes | API verifica interpolação em segmento adjacente, mistura de `$nome` e `${expressão}` com faixas e registros constantes; CLI verifica aceitação e rejeição de `const (a)` | Conferir demais alternativas, faixas e recuperação |
| Símbolos e funções anônimas | API e CLI verificam `#void`, operadores de símbolo, inclusive deslocamento separado em `#> > >`, e gerador `sync*`. Rejeitam `#=`, `sync =>` e `async* =>` | Outros operadores e formas genéricas, AST e faixas |
| Seletores e atribuições compostas | API e CLI rejeitam `a.[b]`, seletor após incremento e atribuição composta a padrão | Demais alternativas e recuperação aninhada |
| Seletores após argumentos de tipo | API verifica `f<T>[0]` e sua AST, acesso nulo, asserção e cascata; rejeita `a++<T>`. API e CLI verificam o fechamento genérico antes de operadores com `>`. A API confere as faixas e os filhos de `f<T>> b` e `f<T>>>> b` | Demais ambiguidades entre genéricos e comparações |
| Argumentos nomeados | API verifica lista, associação entre nome e valor, faixas e recuperação; CLI cobre argumentos válidos e valor ausente | Demais combinações aninhadas e genéricas |
| Atribuição de padrões | API verifica padrões de lista, mapa, registro e objeto, inclusive tipo qualificado, argumentos de função e campo abreviado; CLI verifica padrão de objeto | Outras alternativas de padrão, erros e faixas aninhadas |
| Operadores de tipo | API verifica `is!`, `as`, tipos anuláveis aninhados, condicionais e precedência. API e CLI rejeitam relação após `is !`, nulabilidade repetida e tipo com três segmentos; aceitam parâmetros de tipo com `Function<T>(T)` e nomes contextuais síncronos | Demais tipos, contextos e faixas na CLI |
| Unários e `super` | API verifica precedência de prefixos e pós-fixos, operandos ausentes e formas válidas e inválidas de `super`. API e CLI verificam `-super ?? fallback`, com o prefixo ligado antes de `??`. A API diferencia `super<T> > a` de chamada genérica ao conferir os nós de comparação e deslocamento | Outras combinações com seletores e contextos |
| `await` e `yield` contextuais | API e CLI verificam nomes em corpos síncronos, rejeição em corpos assíncronos e restauração em funções aninhadas; o parser ANTLR gerado de `Dart.g` confirma `await - a`, `await()`, `await[0]`, `await[0] = v`, `await[0]++` e `yield * a` | Outras ambiguidades e faixas com seletores aninhados |
| Guardas em coleções e `switch` | API verifica filhos, faixas, funções em guardas e vinte níveis de aninhamento; CLI verifica aceitação e recuperação de guarda incompleta | Demais combinações de padrões, guardas e funções |
| Laços em coleções e padrões | API verifica filhos e faixas de `for-in` com anotação, tipo anulável e iterável. API e CLI verificam inicializadores anotados e padrões de objeto no `for` clássico, além da retomada após prefixo inválido de `for-in` e após resto com subpadrão em mapa. A API confere categoria e operandos de índice nulo e atribuição usados como chave de mapa em padrão. O comparador inclui declarações, padrões de lista, registro e objeto, anotações com interpolação e cascatas em cabeçalhos de laço | Demais combinações aninhadas de laços e padrões |

A API diferencia `-super<T> > a` de um seletor genérico ao conferir a
comparação e seus operandos. Também verifica a chamada em `-super<T>()` e o
seletor após agrupamento em `(-super)<T>`. A CLI diagnostica `-super<T>` e
`~super<T>[0]` nas respectivas linhas e recupera a declaração válida entre elas.

Os testes exercitam `p.when<int>.new()` como chamada de construtor e rejeitam
`p.get<int>.new()`, pois `get` pode nomear um membro, mas não um tipo nessa
produção. A CLI verifica as linhas dos diagnósticos e a retomada na declaração
seguinte. O lexer classifica `augment` como `IDENTIFICADOR`, mas a gramática
o admite como identificador embutido. O parser preserva o token e interpreta
seu lexema para aceitar `p.augment()` e rejeitar `augment.new()`.

A API e a CLI distinguem `throw (value++).member` de
`throw value++.member`. A API também verifica a rejeição do seletor após
incremento em funções de seta, atribuições e condicionais, e confirma a
recuperação do argumento seguinte pela sua faixa na AST.

Foi executada uma comparação adicional de validade de 4.758 combinações de
operadores, atribuições, seletores, símbolos, coleções, registros, funções e padrões contra o parser ANTLR 4.9.3 gerado da
gramática fixada; após as correções, não houve divergências nesse conjunto.
O [procedimento de reprodução](../tools/conformidade/README.md) e o corpus estão
versionados; o comparador também verifica invariantes de faixas e recuperação
nas ASTs válidas. Essa amostra não substitui a matriz completa nem os testes
das relações específicas entre nós.

Cada linha pendente precisa ser desdobrada em casos válidos e inválidos e
confrontada com a gramática antes de considerar a cobertura completa.

A gramática lê `>` e `=` como símbolos separados nas produções de relação,
deslocamento e atribuição composta. O lexer também produz formas compactas
como `>>=`. Em expressões, o parser aceita as duas formas e a faixa do
operador vai do primeiro ao último símbolo, incluindo espaços ou comentários
entre eles. O mesmo reconhecimento é usado em símbolos e padrões relacionais.
Cada fechamento genérico consome um único `>`, e os caracteres restantes do
token podem iniciar uma comparação ou um deslocamento.
