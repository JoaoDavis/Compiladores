# Matriz de declarações de tipos e membros Dart 3.6

Referência: `tools/spec_parser/Dart.g` na tag `3.6.0`, conforme
[escopo sintático](analise-sintatica.md). Esta matriz certifica a cobertura da
issue #8: famílias de declaração de tipo com estrutura própria na AST;
membros, parâmetros e inicializadores sem resolução de nomes; e diagnóstico
com recuperação entre membros pela API e pela CLI.

| Produção ou alternativa | Cobertura automatizada |
|---|---|
| `mixinDeclaration` / `mixinClassModifiers` | `verificar_lacunas_matriz_membros` confere `base mixin M<T> on B<T> implements I` e `abstract base mixin class MC` com filhos e faixas via `procurar_faixa`. CLI `--ast` exige `NO_MIXIN` e `NO_CLASSE` |
| `mixinApplicationClass` / `mixinApplication` | API verifica `class C<T> = B<T> with M<T>` como `NO_APLICACAO_MIXIN` com faixa, nome, genéricos, base e mixin. CLI `--ast` exige a categoria |
| `classDeclaration` com cláusulas | API confere `class D extends B with M implements I` com tipos `B`/`M`/`I` e membros. CLI `--ast` exige `NO_CLASSE` |
| `enumType` / `enumEntry` | API confere entradas simples e `b<int>.new(1)`, além de `const E.new(int v)`, com faixa do enum. CLI `--ast` exige `NO_ENUM`, `NO_ENTRADA_ENUM` e `NO_CONSTRUTOR` |
| `extensionDeclaration` | API verifica extensão anônima genérica e `extension Named on num` com setter e `operator ~`. CLI `--ast` exige `NO_EXTENSAO` e `NO_MEMBRO` |
| `extensionTypeDeclaration` / `representationDeclaration` | API confere representação anotada, interface, redirecionamento, factory, operador `<` e getter, com faixa do tipo. CLI `--ast` exige `NO_EXTENSAO_TIPO`, `NO_REPRESENTACAO`, `NO_FACTORY`, `NO_OPERADOR` e `NO_REDIRECIONAMENTO` |
| Construtores, factories e inicializadores | API cobre `this.x` / `{required this.y}`, `this.x = x` (`fieldInitializer` com `operador=`), `assert(...)`, `super.new()`, redirecionamento e factory `= Other<int>.new`. CLI `--ast` exige `NO_CONSTRUTOR`, `NO_INICIALIZADOR` com operador e `NO_PARAMETRO` |
| Campos, métodos, setters e operadores | API verifica campos, método com opcional, setter `scale`, `operator ~`, `[]` e `[]=`. CLI `--ast` exige `NO_VARIAVEL`, `NO_MEMBRO` e `NO_OPERADOR` |
| Recuperação | API exige erro na linha do inicializador incompleto e do operador `++`, getter íntegro na mesma classe e `mixin M` posterior sem `recuperado`. CLI `--ast` marca `NO_CONSTRUTOR`/`NO_INICIALIZADOR`/`NO_OPERADOR` recuperados e preserva `NO_MEMBRO` e `NO_MIXIN` |

Os pares abaixo exemplificam as produções exercitadas. As verificações de
estrutura e recuperação correspondentes estão em
[`teste_sintatico.c`](../tests/teste_sintatico.c) e
[`teste_cli.cmake`](../tests/teste_cli.cmake).

## Alternativas confrontadas com a gramática

| Produção | Aceita | Rejeita |
|---|---|---|
| `mixinDeclaration` / classe mixin | `base mixin M<T> on B<T> implements I {}`, `abstract base mixin class MC {}` | `sealed base class C {}`, `interface final class C {}` |
| `mixinApplication` / classe com cláusulas | `class C<T> = B<T> with M<T>;`, `class D extends B with M implements I { ... }` | `augment class C = B with M;` |
| `enumType` / `enumEntry` | `enum E<T> { a, b<int>.new(1); const E.new(int v); }` | `enum E {}`, `enum E { a int get value => 1; }` |
| `extensionDeclaration` | `extension <T> on List<T> { ... }`, `extension Named on num { set scale(int v) {} int operator ~() => 0; }` | `extension E {}` |
| `extensionTypeDeclaration` | `extension type const Id.new(@A int value) implements I { ... }` | `extension type Id(int x, int y) {}` |
| Construtores / factories / inicializadores | `D(...) : this.x = x, assert(x > 0), super.new();`, `factory Id.copy(int v) = Other<int>.new;` | `C() : x = ;`, `factory C() = Other();`, `C() : this.other(), x = 1;` |
| Operadores / acessores | `bool operator <(...)`, `operator ~()`, `operator []` / `[]=`, `int get ok`, `set scale` | `int operator ++(int n) => n;` |

A recuperação marca o membro incompleto e continua nos membros e declarações
seguintes quando o limite gramatical permite. A cobertura sistemática das
demais famílias está na [matriz geral](matriz-dart-3.6.md) e no
[inventário de alternativas](matriz-alternativas-dart-3.6.md).
