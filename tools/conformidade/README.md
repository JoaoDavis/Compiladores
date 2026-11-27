# Comparação de expressões com a gramática Dart 3.6

Este procedimento opcional compara a validade retornada pela API C com o
parser ANTLR gerado de `tools/spec_parser/Dart.g` do SDK Dart na tag `3.6.0`.
Para entradas válidas também verifica limites, faixas de operadores, inclusão
dos filhos nas faixas dos pais e ausência de marcas de recuperação na AST.
Ele não substitui os testes de relações específicas da AST e de CLI do CTest. Os arquivos gerados e as
dependências ficam em `build/` e não são necessários para a compilação normal.

No Windows, com Python 3, GCC, Java 8 e o compilador Java Eclipse 4.6.1:

```powershell
curl.exe -L --fail https://raw.githubusercontent.com/dart-lang/sdk/3.6.0/tools/spec_parser/Dart.g -o build/Dart.g4
git hash-object build/Dart.g4
curl.exe -L --fail https://www.antlr.org/download/antlr-4.9.3-complete.jar -o build/antlr-4.9.3-complete.jar
curl.exe -L --fail https://repo.maven.apache.org/maven2/org/eclipse/jdt/core/compiler/ecj/4.6.1/ecj-4.6.1.jar -o build/ecj-4.6.1.jar
java -jar build/antlr-4.9.3-complete.jar -visitor -o build/antlr-dart build/Dart.g4
Copy-Item tools/conformidade/ProbeLote.java build/antlr-dart/ProbeLote.java
java -jar build/ecj-4.6.1.jar -proc:none -source 1.8 -target 1.8 -cp build/antlr-4.9.3-complete.jar -d build/antlr-dart build/antlr-dart/*.java
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tools/conformidade/probe_lote.c src/lexico.c src/sintatico.c -o build/probe_lote.exe
python tools/conformidade/comparar_expressoes.py
```

Antes de gerar o parser, confira que o hash Git da gramática é
`d4a7f9dfd0cb797a37e364c768101236f0d0e0bc`. O programa imprime cada caso em
que as respostas diferem e a quantidade total de casos comparados. O corpus é
uma amostra versionada: ausência de divergências não prova cobertura integral.

Para comparar também os pares da [matriz de unidades](../../docs/matriz-dart-3.6.md),
use as mesmas classes Java geradas acima e indique seus caminhos ao executar a
suíte da CLI. Ajuste `build/issue12` para o diretório configurado com CMake.

```powershell
$env:DART_GRAMATICA_CLASSPATH = "$PWD/build/antlr-4.9.3-complete.jar;$PWD/build/antlr-dart"
ctest --test-dir build/issue12 -R sintatico_cli --output-on-failure
Remove-Item Env:DART_GRAMATICA_CLASSPATH
```

O teste compara a aceitação ou rejeição de cada unidade com o parser da
gramática. As verificações de AST e recuperação continuam sendo feitas pela
CLI e pela API do projeto.
