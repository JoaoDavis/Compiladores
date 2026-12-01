# Unidade isolada com Ambiente Embutido

A **Análise Semântica** analisa uma **Unidade** por vez, sem abrir `import`/`part` nem resolver URIs. Em vez de `dart:core`, um **Ambiente Embutido** fechado fornece os nomes essenciais; usos que dependeriam de outra unidade geram diagnóstico de **Nome Externo**, não resolução real. Assim o pipeline permanece alinhado ao léxico/sintático e a primeira fatia (A2) fica implementável sem grafo de bibliotecas.

## Considered Options

- Resolver `dart:core` (e demais URIs) de verdade — rejeitado: muda o produto para um front-end multiarquivo.
- Silenciar nomes não locais — rejeitado: esvazia a checagem de declaração/uso.
- Tratar todo nome ausente como `nao_declarado` — rejeitado: apaga a distinção com **Nome Externo** via import.
