# Escopo da análise sintática de Dart 3.6

Este documento define o contrato da análise sintática de Dart 3.6. A implementação em `src/sintatico.c` está integrada à CLI e à API pública, com a [matriz de cobertura](matriz-dart-3.6.md) e o [inventário de alternativas](matriz-alternativas-dart-3.6.md). O programa recebe um arquivo `.dart` por execução. A issue [#2](https://github.com/JoaoDavis/Compiladores/issues/2) e as fatias [#3](https://github.com/JoaoDavis/Compiladores/issues/3)–[#12](https://github.com/JoaoDavis/Compiladores/issues/12) estão concluídas.

## Referência e limite da linguagem

- Reconhecer a sintaxe completa da **versão de linguagem Dart 3.6**, sem selecionar a versão a partir de `pubspec.yaml` ou de comentários `// @dart = ...`.
- Usar como referência principal a [gramática `Dart.g` do SDK na tag `3.6.0`](https://github.com/dart-lang/sdk/blob/3.6.0/tools/spec_parser/Dart.g), identificada pelo blob Git `d4a7f9dfd0cb797a37e364c768101236f0d0e0bc`. Conferir pontos ambíguos com a [documentação de Dart](https://dart.dev/language) e as propostas aceitas para essa versão. A [especificação formal de Dart 3](https://dart.dev/resources/language/spec) ainda está em atualização; ela não substitui a gramática fixada onde divergir.
- Tratar `BOM` e `SCRIPT_TAG`, quando presentes no início conforme o contrato léxico, como elementos de entrada que antecedem a unidade Dart, sem transformá-los em declarações da AST.
- Considerar o arquivo isolado uma unidade de análise. Reconhecer a sintaxe de `library`, `import`, `export`, `part` e `part of`, mas não abrir arquivos referenciados nem resolver URIs, bibliotecas ou nomes.
- Uma construção gramaticalmente válida pode ser rejeitada por uma etapa posterior: esta fase não resolve nomes, infere ou verifica tipos, avalia constantes, verifica acessibilidade nem valida regras que exigem conhecer o contexto semântico. Ainda assim, a posição de uma construção na gramática importa: um comando solto no nível superior não se torna válido só porque sua forma interna é reconhecível.

## Inventário de cobertura

Os casos executáveis de unidade completa estão na
[matriz de cobertura sintática](matriz-dart-3.6.md).

Cada família abaixo abrange todas as alternativas aplicáveis da gramática fixada, inclusive combinações e formas aninhadas. Os exemplos são amostras, não uma lista exaustiva de formas aceitas.

| Família | Cobertura exigida | Amostra |
|---|---|---|
| Unidade e diretivas | Unidade vazia ou com metadados, diretivas de biblioteca, importação, exportação e partes; combinadores e prefixos | `import 'a.dart' as a show Item;` |
| Declarações superiores | Variáveis, funções, getters, setters, `typedef`, classes, mixins, enums, extensões e extension types; modificadores e anotações permitidos em 3.6 | `sealed class Forma {}` |
| Membros e parâmetros | Campos, métodos, operadores, construtores, factories, inicializadores, parâmetros posicionais/nomeados e respectivos modificadores | `C(this.x, {required this.y});` |
| Tipos | Tipos nomeados e parametrizados, parâmetros e argumentos genéricos, tipos de função, de registro e anuláveis | `Map<String, List<int?>>` |
| Comandos | Blocos, declarações locais, seleção, iteração, `switch`, tratamento de exceções, controle de fluxo, `assert`, funções assíncronas e geradores | `for (final x in xs) { print(x); }` |
| Padrões | Formas de padrão, guardas e seus lugares gramaticais em declarações, atribuições, `if-case`, `switch` e laços | `if (obj case [int x, ...]) {}` |
| Expressões | Literais, chamadas, acesso a membros e índices, operadores com precedência e associatividade, condicionais, atribuições, cascatas, funções anônimas, instanciamentos e expressões `switch` | `obj?..update(1)..save()` |
| Coleções e registros | Listas, conjuntos, mapas, registros e elementos de controle de fluxo ou expansão aceitos em 3.6 | `[1, if (ok) 2, ...resto]` |
| Strings | Strings brutas, multilinha, adjacentes e interpoladas, com expressões aninhadas | `'valor: ${f(x)}'` |

O parser deve distinguir pelo **lexema e pelo contexto** as palavras classificadas uniformemente como `PALAVRA_RESERVADA` pelo lexer. O mesmo vale para símbolos cujo papel depende da produção, como `?`, `:`, `!`, `=>` e `>`.

## Estado concluído

- O parser usa C11, consome o resultado de `analisar_lexico` e expõe `analisar_sintatico` e `liberar_resultado_sintatico`. A CLI mostra as tabelas léxicas, a tabela sintática e um resumo. Execute `leitor_arquivo_txt --ast arquivo.dart` para ver também a árvore, com faixas em bytes e marcas de recuperação. Pela API, `NO_GUARDA` segue o `NO_PADRAO` e tem como filho a expressão após `when`.
- A gramática `Dart.g` da tag `3.6.0` é a fonte de verdade para **validade sintática**. As famílias das issues [#4](https://github.com/JoaoDavis/Compiladores/issues/4)–[#11](https://github.com/JoaoDavis/Compiladores/issues/11) e a matriz de conformidade da [#12](https://github.com/JoaoDavis/Compiladores/issues/12) estão preenchidas e executadas pela suíte CLI/API.
- A [matriz de cobertura](matriz-dart-3.6.md) e o [inventário de alternativas](matriz-alternativas-dart-3.6.md) associam cada alternativa aplicável a pares válidos/inválidos, com verificação de categorias, filhos e faixas quando relevantes. Diferenças léxicas encontradas estão documentadas e corrigidas em “Diferenças corrigidas”.
- Fechamentos genéricos (`>`, `>>`, `>>>` e formas com `=`) preservam offsets originais; os mesmos tokens permanecem operadores de deslocamento em expressões. A AST expõe distinções necessárias à etapa semântica (declarações, padrões, operadores, seletores e elementos de coleção), com faixa `[início, fim)`, linha inicial e marcação de recuperação.
- A recuperação avança em limites gramaticais; erros léxicos recuperáveis não duplicam diagnóstico sintático; falha de alocação devolve erro da API e libera a árvore parcial. Resolução de nomes, tipos e constantes permanece fora desta etapa.

**Critério de conclusão (atendido):** a matriz da issue #12 está preenchida e executada, com inventário de cada alternativa com escolha; as lacunas léxicas encontradas estão corrigidas; cenários combinados confirmam aceitação/rejeição, AST, faixas, recuperação, liberação e resumo da CLI.

## Contrato de entrada e compatibilidade léxica

- Consumir os tokens ordenados produzidos por `analisar_lexico`, usando seus offsets em bytes, comprimentos, linhas e fatias da entrada original. `EOF` encerra a análise. Espaços e comentários já foram omitidos.
- A camada de integração deve adaptar qualquer diferença entre o catálogo léxico e a gramática de Dart 3.6. Essas diferenças são **pré-requisitos da implementação sintática** e não autorizam reduzir silenciosamente a cobertura. Documentar cada lacuna encontrada e a alteração necessária no lexer ou no adaptador.
- Em contexto de argumentos de tipo aninhados, permitir que o parser interprete `>>` e `>>>` (e, quando a produção exigir, sequências compostas com `=`) como fechamentos de `>` sem perder os offsets originais; em expressões, preservar a leitura como operador de deslocamento.
- Para strings sem `${...}`, o lexer entrega um token único, inclusive quando há `$nome`. Para strings com `${...}`, entrega abertura, texto, marcadores, tokens da expressão e fechamento. O parser ou adaptador deve construir a mesma representação estrutural de interpolação nas duas formas, distinguindo texto literal de referências e expressões; strings brutas permanecem literais.
- Não inferir validade sintática apenas da classe ampla do token. Por exemplo, um identificador é aceito como nome de tipo somente onde a gramática o permite, e uma palavra contextual pode ser nome em um contexto e marcador gramatical em outro.

## Resultado estruturado

- Produzir uma AST para a unidade, com nós que expressem declarações, comandos, expressões, tipos, padrões, diretivas e elementos relevantes. Agrupamentos sem significado próprio não exigem nós; pontuação só precisa estar representada quando altera o significado ou a forma necessária à próxima etapa.
- Cada nó guarda sua categoria, seus filhos e uma faixa de origem `[início, fim)` em bytes, além da linha inicial. A faixa é referida ao conteúdo original, sem copiar obrigatoriamente o lexema. Não armazenar nem apresentar coluna.
- Nós de operação, atribuição, condicional, acesso, chamada e cascata expõem `operador_inicio` e `operador_fim` como faixa `[início, fim)` do operador ou seletor na entrada original. `NO_CASCATA` tem o receptor à esquerda e a seção à direita; se a seção atribui, seu filho direito é `NO_ATRIBUICAO`. Uma cadeia de cascatas associa à esquerda.
- Corpos marcados com `async`, `async*` ou `sync*` têm um filho `NO_MODIFICADOR_FUNCAO` antes do corpo, com a faixa do marcador completo. `await` unário é um `NO_OPERACAO`. As faixas de operador de `NO_FOR` e `NO_COMANDO` identificam, respectivamente, o prefixo `await` e o marcador `yield` ou `yield*`, quando presentes.
- Em entrada válida, a AST representa a unidade completa até `EOF`. Em entrada com erro recuperado, preservar partes reconhecidas e marcar explicitamente nós incompletos ou recuperados. O resultado global é **inválido** se houver qualquer erro léxico ou sintático, mesmo quando a análise alcançar `EOF`.
- A AST e os diagnósticos são dados consumíveis pelo chamador, com ciclo de vida e liberação definidos pela implementação.

## Diagnósticos e recuperação

- Cada erro sintático registra ao menos linha, token ou ponto de entrada encontrado, construção/elemento esperado quando aplicável e mensagem compreensível. Para inserção de token ausente, a posição pode ser a do próximo token ou `EOF`. Não registrar coluna.
- Exibir as tabelas léxicas existentes e, depois, uma tabela de erros sintáticos com colunas `Linha`, `Encontrado`, `Esperado` e `Mensagem`, seguida de um resumo de sucesso ou falha. Quando não houver erro sintático, informar isso explicitamente. A impressão de lexemas segue o escape já definido em `docs/analise-lexica.md`.
- Após erro, tentar sincronizar em limites de produção, por exemplo `;`, `}`, `EOF` e início inequívoco de declaração, conforme o contexto. Cada tentativa de recuperação deve avançar a entrada ou consumir uma inserção controlada para evitar repetição infinita. Buscar erros independentes posteriores sem prometer quantidade ou ordem exata de diagnósticos para entrada inválida.
- Se o lexer registrar erro recuperável, analisar os tokens restantes. Evitar diagnósticos sintáticos obviamente causados pela lacuna léxica e manter o resultado global inválido. Não duplicar como erro sintático o próprio erro léxico.
- Restrições que dependem de contexto semântico, como `break` fora de laço e `await` fora de função `async`, não são erros desta etapa quando a forma ocupa uma produção sintática permitida. Entradas estruturalmente fora de lugar, como um comando no nível superior, continuam sendo erros sintáticos.

## Critérios de aceite para conclusão

1. Uma unidade vazia produz AST de unidade válida e chega a `EOF`; `void main() {}` também é aceita.
2. Cada família do inventário tem casos válidos e inválidos representativos, incluindo formas aninhadas e combinações, comparados com a sintaxe do SDK 3.6. O conjunto de exemplos deve cobrir a gramática fixada, e não apenas os exemplos desta tabela.
3. `void main() { Map<String, List<int>> x = {}; var y = a >> b; }` reconhece fechamentos genéricos e conserva o operador de deslocamento na expressão.
4. `void main() { final s = 'a ${f({'x': 1})} b'; }` constrói a interpolação e a expressão interna sem confundir as chaves do mapa com o fim da interpolação.
5. `void main() { var x = ; print(1); }` registra erro sintático, alcança a declaração posterior quando possível, retorna AST parcial marcada e resultado inválido.
6. Um erro léxico recuperável seguido por código válido conserva os diagnósticos léxicos, tenta analisar o restante e não declara sucesso global.
7. Um programa sintaticamente válido com nome não declarado ou tipo incompatível produz AST válida nesta etapa; a validação semântica fica para depois.
8. `import 'outro.dart';` é reconhecido sem abrir `outro.dart`. Um comentário `// @dart = 3.0` não muda a gramática alvo de 3.6.
9. Qualquer recurso de Dart 3.6 que a gramática de referência aceite e que o lexer atual não represente adequadamente gera uma correção de integração documentada, não uma exceção ao escopo.

## Fora do escopo da análise sintática

- Análise semântica, resolução de módulos, geração de código e execução do programa Dart.
- Suportar versões de linguagem diferentes de 3.6 ou recursos experimentais posteriores.
- Exigir coluna nos diagnósticos.
