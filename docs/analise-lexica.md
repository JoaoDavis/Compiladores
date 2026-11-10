# Decisões da análise léxica

Este documento registra as decisões tomadas para a análise léxica do compilador. O escopo desta etapa é somente reconhecer e classificar lexemas, registrar erros léxicos e apresentar os resultados no terminal.

## Catálogo de tokens

- Usar integralmente as classificações e regras descritas em `TOKENS.md`.
- Quando o catálogo não cobrir uma regra necessária, consultar fontes externas confiáveis.
- Exibir todas as palavras da linguagem como `PALAVRA_RESERVADA`, incluindo as categorias contextual e interna descritas no catálogo.
- Reconhecer operadores e delimitadores segundo as regras do catálogo, escolhendo o maior lexema válido quando houver operadores com prefixos em comum.

## Localização

- Registrar o número da linha para cada token e erro.
- Não armazenar nem exibir coluna.
- A linha representa a posição inicial do token ou trecho com erro e começa em 1.

## Espaços, comentários e fim da entrada

- Reconhecer espaços, tabulações, quebras de linha e comentários para avançar a leitura e atualizar a linha.
- Omitir espaços e comentários da tabela de tokens.
- Incluir `EOF` como último token, sem lexema, na posição correspondente ao fim do arquivo.

## Tabela de tokens

Exibir no terminal uma linha por token, nesta ordem de colunas:

| Linha | Tipo | Lexema |
|---:|---|---|
| 1 | PALAVRA_RESERVADA | `final` |
| 1 | IDENTIFICADOR | `total` |
| 1 | OPERADOR | `=` |
| 1 | INTEIRO_DECIMAL | `42` |
| 1 | DELIMITADOR | `;` |
| 1 | EOF | |

Os nomes dos tipos devem seguir `TOKENS.md`, com a unificação das palavras como `PALAVRA_RESERVADA` definida acima.

## Tabela de erros léxicos

Exibir no terminal uma linha por erro, nesta ordem de colunas:

| Linha | Código | Lexema | Mensagem |
|---:|---|---|---|
| 1 | CARACTERE_INVALIDO | `@` | Caractere não reconhecido |

Registrar os erros encontrados e continuar a análise até o fim do arquivo sempre que possível. Quando não houver erros, exibir uma mensagem explícita, como “Nenhum erro léxico”.

Quebras de linha presentes em um lexema devem aparecer escapadas na tabela, por exemplo como `\n`, para que cada registro ocupe uma linha no terminal.

## Decisões pendentes

- Definir a política detalhada de recuperação para cada categoria de erro durante a implementação.
- Definir a organização interna das estruturas em C para tokens e erros. A utilização de `struct` foi considerada, mas ainda não foi fechada como decisão de implementação.
- Definir e executar testes não faz parte desta etapa de documentação.

## Fora do escopo

- Análise sintática, análise semântica e geração de código.
- Armazenamento ou exibição de coluna.
- Exibição de espaços e comentários na tabela de tokens.
- Definição completa das estratégias de recuperação de erros.
