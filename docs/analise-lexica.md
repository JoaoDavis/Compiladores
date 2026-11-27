# Requisitos da análise léxica

Este documento registra as decisões tomadas para a análise léxica do compilador. O escopo desta etapa é somente reconhecer e classificar lexemas, registrar erros léxicos e apresentar os resultados no terminal.

## Catálogo de tokens

- Usar integralmente as classificações e regras descritas em `TOKENS.md`.
- Quando o catálogo não cobrir uma regra necessária, consultar fontes externas confiáveis.
- Exibir palavras reservadas, contextuais e internas como `PALAVRA_RESERVADA`. A exceção são `true` e `false`, exibidos como `BOOLEANO`, e `null`, exibido como `NULO`, conforme as fichas específicas de `TOKENS.md`.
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
| 1 | CARACTERE_INVALIDO | `§` | Caractere não reconhecido |

Registrar os erros encontrados e continuar a análise até o fim do arquivo sempre que possível. Quando não houver erros, exibir uma mensagem explícita, como “Nenhum erro léxico”.

Quebras de linha presentes em um lexema devem aparecer escapadas na tabela, por exemplo como `\n`, para que cada registro ocupe uma linha no terminal.

## Verificação posterior

- Definir e executar testes não faz parte desta etapa de documentação; os critérios abaixo orientam a verificação na implementação.

## Fora do escopo

- Análise sintática, análise semântica e geração de código.
- Armazenamento ou exibição de coluna.
- Exibição de espaços e comentários na tabela de tokens.

## Entrada e integração

- Receber um argumento com caminho `.dart` (sem distinguir maiúsculas de minúsculas). Erros ao abrir ou ler o arquivo são falhas operacionais, não erros léxicos.
- Ler o conteúdo uma vez, preservando bytes e comprimento, inclusive `\0`. Substituir a impressão do conteúdo bruto pelas duas tabelas. Um arquivo vazio produz somente `EOF` na linha 1.
- Interpretar o arquivo como UTF-8. Um BOM UTF-8 inicial é `BOM`; sequências UTF-8 inválidas produzem `CARACTERE_INVALIDO`. Identificadores continuam restritos ao ASCII definido no catálogo.
- Emitir um único `BOM` antes dos demais tokens da unidade, inclusive após espaços ou comentários. Reconhecer `SCRIPT_TAG` no cabeçalho, após BOM opcional, espaços ou comentários. Espaços e comentários são reconhecidos, mas não emitidos. `@` e `#` são `OUTROS_SIMBOLOS`, não erros.
- Para os símbolos do catálogo, usar `OPERADOR` nas categorias de operação, acesso, nulidade e expansão; `DELIMITADOR` para parênteses, colchetes, chaves, vírgula e ponto e vírgula; `OUTROS_SIMBOLOS` para `=>`, `@` e `#`.

## Strings e interpolação

- Uma string sem `${...}` produz um token da classe específica do catálogo, com aspas e eventual prefixo `r` no lexema. `$nome` permanece no mesmo token.
- Uma string com `${...}` produz, em ordem, `STRING_INTERPOLADA_ABERTURA` (aspas iniciais), `STRING_INTERPOLADA_TEXTO` (somente se não vazio), `INTERPOLACAO_INICIO` (`${`), os tokens da expressão, `INTERPOLACAO_FIM` (`}` correspondente), novos trechos de texto e `STRING_INTERPOLADA_FECHAMENTO` (aspas finais). Esses nomes concretizam os fragmentos ABERTURA, TEXTO e FECHAMENTO de `TOKENS.md`. Chaves comuns da expressão continuam `DELIMITADOR`.
- Strings e comentários dentro da expressão interpolada seguem suas próprias regras; chaves em seu texto não alteram o emparelhamento da interpolação. Strings brutas nunca interpolam.
- Uma expressão entre `${` e `}` pode cruzar linhas mesmo quando o texto da string usa aspas simples ou duplas sem triplicação.
- Se uma string tripla não termina, o analisador aceita duas strings adjacentes na mesma linha quando a segunda fecha antes do primeiro marcador de interpolação, como em `''''`.
- Se o lexer já tiver emitido fragmentos de uma string que não consegue terminar, substitui os fragmentos por `STRING_INCOMPLETA`, com a faixa do trecho descartado. O parser marca esse nó como recuperado.

## Diagnósticos e recuperação

Em geral, um trecho inválido entra somente na tabela de erros. Na recuperação de strings, a tabela de tokens pode conservar uma string com um cifrão inválido ou emitir `STRING_INCOMPLETA` para preservar a faixa da string. O analisador deve avançar ao menos um byte em cada diagnóstico e continuar até EOF sempre que a entrada permitir.

| Código | Condição | Recuperação |
|---|---|---|
| `CARACTERE_INVALIDO` | Caractere sem token, BOM repetido ou fora do cabeçalho, ou UTF-8 inválido | Consumir a unidade inválida e retomar. |
| `NUMERO_INVALIDO` | Prefixo ou sufixo incompleto, como `0x`, `1e+`, `1_`, `0xG` | Consumir a tentativa numérica até o próximo separador ou símbolo capaz de iniciar outro token; não emitir seu prefixo válido isoladamente. |
| `ESCAPE_INVALIDO` | Escape malformado, incluindo escape Unicode com chaves fora do formato de um a seis dígitos hexadecimais | Consumir até o fechamento da string ou até antes da quebra proibida; emitir um erro para a string. |
| `STRING_NAO_TERMINADA` | String chega a quebra proibida ou EOF sem fechamento | Consumir até antes da quebra, ou até EOF; retomar na quebra quando houver. |
| `COMENTARIO_NAO_TERMINADO` | Bloco ainda aberto em EOF | Consumir até EOF; erro começa na abertura externa. |
| `INTERPOLACAO_INVALIDA` | Cifrão sem escape fora de uma string bruta e sem identificador ou `{` logo depois | O erro aponta para o cifrão. A análise da string continua. |
| `INTERPOLACAO_NAO_TERMINADA` | `${` sem chave correspondente até EOF | O erro começa em `${`. Com aspas não triplicadas, retomar na primeira quebra após esse marcador, se houver. |

Evitar diagnósticos duplicados para o mesmo trecho de string. `1.toString()` começa com `INTEIRO_DECIMAL(1)`; `1e+;` produz `NUMERO_INVALIDO(1e+)` e depois `DELIMITADOR(;)`. Mesmo depois de erro até o fim da entrada, emitir `EOF`.

## Contrato dos registros

- Token: tipo, lexema original, comprimento em bytes e linha inicial. Erro: código, lexema original, comprimento em bytes, mensagem e linha inicial. Não armazenar coluna. As listas ordenadas devem poder ser liberadas pelo chamador.
- A primeira linha é 1. `CRLF` conta como uma quebra; `CR` e `LF` isolados também. Contar quebras em strings, comentários e trechos inválidos. A linha de `EOF` é a alcançada após consumir toda a entrada.
- A apresentação escapa `\` como `\\`, CR como `\r`, LF como `\n`, tabulação como `\t` e bytes de controle ou inválidos como `\xHH`. Os lexemas guardados continuam originais.

## Critérios de aceite para a implementação

- Arquivo vazio: apenas `EOF` na linha 1 e mensagem de ausência de erros.
- `true false null final async int ifade`: tipos `BOOLEANO`, `BOOLEANO`, `NULO`, `PALAVRA_RESERVADA`, `PALAVRA_RESERVADA`, `IDENTIFICADOR`, `IDENTIFICADOR`.
- `@`, `#`, `=>`, `??=`, `...?` e `>>>=`: classes e maior lexema conforme o catálogo.
- Comentário de bloco aninhado e string multilinha atualizam a linha; comentários não aparecem na tabela.
- `"a ${f({'x': 1})} b"`: fragmentos, marcadores e tokens da expressão na ordem de entrada.
- `0x`, `1e+`, string aberta, comentário aberto e caractere inválido: erros recuperados quando possível e `EOF` final.
