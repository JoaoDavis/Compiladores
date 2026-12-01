# Compilador Dart 3.6 (front-end)

Analisador léxico, sintático e semântico de **Dart 3.6** em **C11**, para a AAI da disciplina de Compiladores.

**Integrantes:** André Gonçalves Borges · João David Oliveira de Carvalho · Samuel Felipe de Freitas Vidal · Solon Rios Soares

## Compilação

Requisitos: CMake ≥ 3.16, compilador C11 (GCC/Clang/MSVC), opcionalmente Ninja.

```bash
cmake -S . -B build/suite-a2
cmake --build build/suite-a2
```

O executável gerado é `leitor_arquivo_txt` (ou `leitor_arquivo_txt.exe` no Windows).

## Execução

```bash
./build/suite-a2/leitor_arquivo_txt [--ast] <arquivo.dart>
```

Exemplos de demonstração:

```bash
./build/suite-a2/leitor_arquivo_txt demo/correto.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_lexico.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_sintatico.dart
./build/suite-a2/leitor_arquivo_txt demo/erro_semantico.dart
```

## Testes

```bash
ctest --test-dir build/suite-a2 --output-on-failure
```

## Documentação

- Relatório técnico (PDF): [`docs/relatorio/RELATORIO_TECNICO_COMPILADORES_DART.pdf`](docs/relatorio/RELATORIO_TECNICO_COMPILADORES_DART.pdf)
- Glossário: [`GLOSSARY.md`](GLOSSARY.md)
- Fases: [`docs/analise-lexica.md`](docs/analise-lexica.md), [`docs/analise-sintatica.md`](docs/analise-sintatica.md), [`docs/analise-semantica.md`](docs/analise-semantica.md)
