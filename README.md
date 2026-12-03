# Compilador Dart 3.6

Analisador léxico, sintático e semântico de **Dart 3.6** em **C11**, para a AAI da disciplina de Compiladores.

**Integrantes:** André Gonçalves Borges · João David Oliveira de Carvalho · Samuel Felipe de Freitas Vidal · Solon Rios Soares

## Windows no terminal do VS Code (PowerShell)

Abra a pasta do projeto no VS Code e execute os comandos na raiz, onde fica o `CMakeLists.txt`. Para compilar com MinGW, tenha `gcc` disponível no `PATH`.

```powershell
New-Item -ItemType Directory -Force .\build | Out-Null
gcc -std=c11 -I include src/principal.c src/arquivo.c src/lexico.c src/sintatico.c src/semantico.c -o .\build\leitor_arquivo_txt.exe
```

Use o `.exe` recém-compilado para analisar os exemplos `.dart`.

```powershell
.\build\leitor_arquivo_txt.exe .\demo\correto.dart
.\build\leitor_arquivo_txt.exe .\demo\erro_lexico.dart
.\build\leitor_arquivo_txt.exe .\demo\erro_sintatico.dart
.\build\leitor_arquivo_txt.exe .\demo\erro_semantico.dart
.\build\leitor_arquivo_txt.exe --ast .\demo\correto.dart
```

O primeiro exemplo deve indicar semântica válida. Os três seguintes devem exibir o diagnóstico da fase indicada pelo nome do arquivo. O último comando também imprime a árvore sintática.

### Compilação com CMake no Windows

Com CMake ≥ 3.16 e `mingw32-make` também no `PATH`, você pode compilar o executável pelo CMake.

```powershell
cmake -S . -B build/mingw -G 'MinGW Makefiles' -DBUILD_TESTING=OFF
cmake --build build/mingw
.\build\mingw\leitor_arquivo_txt.exe .\demo\correto.dart
```

## Linux e macOS

Requisitos de compilação com CMake ≥ 3.16 e um compilador C11, como GCC ou Clang.

```bash
cmake -S . -B build/suite-a2
cmake --build build/suite-a2
```

Para analisar os exemplos, execute os comandos abaixo na raiz do projeto.

```bash
./build/suite-a2/leitor_arquivo_txt demo/correto.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_lexico.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_sintatico.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_semantico.dart
./build/suite-a2/leitor_arquivo_txt --ast demo/correto.dart
```

Para rodar a suíte de testes após a compilação, use o diretório do build.

```bash
(cd build/suite-a2 && ctest --output-on-failure)
```

## Estrutura geral do código

O projeto implementa as três primeiras fases de um compilador para Dart 3.6: análise léxica, sintática e semântica. Ele reconhece e valida partes da linguagem, mas não gera nem executa código.

| Arquivo | Responsabilidade |
|---|---|
| `src/principal.c` | Coordena a execução, chama as fases, imprime resultados e libera a memória. |
| `src/arquivo.c` | Valida a extensão `.dart` e lê o arquivo em bytes. |
| `src/lexico.c` | Percorre a entrada e classifica tokens e erros léxicos. |
| `src/sintatico.c` | Consome os tokens, verifica a gramática e constrói a AST. |
| `src/semantico.c` | Percorre a AST, registra símbolos e realiza verificações semânticas básicas. |
| `include/` | Define as estruturas de dados e as funções públicas dos módulos. |

O fluxo de execução é sequencial. A análise semântica só é realizada quando não há erros léxicos e a análise sintática é válida. Use `--ast` para imprimir a árvore sintática.

### Tabelas

**Tabela de tokens.** O lexer lê o arquivo da esquerda para a direita. Para cada lexema reconhecido, acrescenta à lista um token com tipo, posição inicial, tamanho em bytes e linha. O lexema é representado por uma faixa da entrada original, sem cópia. Espaços e comentários são consumidos, mas não aparecem na tabela. Erros léxicos são armazenados separadamente.

**Tabela de símbolos.** Na análise semântica, as declarações encontradas na AST são registradas com informações como nome, categoria, tipo, linha e posição. A análise começa com nomes do ambiente embutido, como `int`, `String`, `List` e `print`. Os escopos determinam onde cada nome pode ser encontrado e permitem verificar usos não declarados e redeclarações no mesmo escopo.

As listas são alocadas dinamicamente. Cada fase expõe uma função para liberar os dados que produziu, por exemplo `liberar_resultado_lexico`, `liberar_resultado_sintatico` e `liberar_resultado_semantico`.

### Árvore sintática abstrata (AST)

O parser é escrito à mão no estilo descendente recursivo: funções em `src/sintatico.c` reconhecem construções da gramática, como declarações, comandos, tipos e expressões. A referência de sintaxe adotada é a gramática Dart 3.6.

Cada construção reconhecida vira um nó tipado, como `NO_FUNCAO`, `NO_CLASSE`, `NO_IF`, `NO_CHAMADA` ou `NO_OPERACAO`. Seus componentes são adicionados como nós filhos. Os nós também guardam a faixa correspondente na entrada, a linha inicial e, quando aplicável, a posição do operador. Assim, a AST representa a estrutura do programa, em vez de apenas repetir a sequência de tokens.

Quando encontra um erro sintático, o parser registra o diagnóstico e tenta continuar em pontos de sincronização, como `;`, `}` ou o fim do arquivo. Trechos afetados podem ser marcados como recuperados.

### DFD: fluxo de dados

O diagrama abaixo mostra a passagem dos dados entre os principais processos do programa:

```text
[Arquivo .dart]
      │ bytes
      ▼
(1. Leitor de arquivo)
      │ conteúdo + tamanho
      ▼
(2. Análise léxica)
      │ tokens + erros léxicos
      ▼
(3. Análise sintática)
      │ AST + erros sintáticos
      ▼
(4. Análise semântica, se léxico e sintaxe forem válidos)
      │ tabela de símbolos + erros semânticos
      ▼
[Terminal: resultados e diagnósticos]
```

Em resumo: o leitor obtém os bytes do arquivo, o lexer os classifica em tokens, o parser organiza esses tokens em uma AST e a semântica verifica nomes, escopos e compatibilidade básica de tipos. O DFD representa o fluxo entre processos; a AST representa a estrutura sintática do código analisado.

## Documentação

- Relatório técnico (PDF): [`docs/relatorio/RELATORIO_TECNICO_COMPILADORES_DART.pdf`](docs/relatorio/RELATORIO_TECNICO_COMPILADORES_DART.pdf)
- Glossário: [`GLOSSARY.md`](GLOSSARY.md)
- Fases: [`docs/analise-lexica.md`](docs/analise-lexica.md), [`docs/analise-sintatica.md`](docs/analise-sintatica.md), [`docs/analise-semantica.md`](docs/analise-semantica.md)
