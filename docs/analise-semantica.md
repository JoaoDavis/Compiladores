# Escopo da análise semântica de Dart 3.6 (fatia A2)

Este documento define o contrato da **Análise Semântica** do compilador. A fatia A2 está implementada (`include/semantico.h`, `src/semantico.c`, CLI em `src/principal.c`); o texto permanece a fonte de verdade do comportamento. Termos canônicos estão em `GLOSSARY.md`. A decisão de **Unidade** isolada com **Ambiente Embutido** está em [ADR 0001](adr/0001-unidade-isolada-ambiente-embutido.md).

## Referência e limite

- Alvo: Dart 3.6, sobre a AST produzida pela [análise sintática](analise-sintatica.md).
- Analisar uma **Unidade** por execução. Não abrir `import` / `export` / `part` / `part of` nem resolver URIs.
- Não é o analyzer do SDK: sem null-safety completo, sem inferência de `var`, sem flow analysis, sem acessibilidade/`override`, sem avaliação de constantes, sem resolução real de bibliotecas.

## Pré-condição de entrada

- Só executar quando a **Análise Léxica** e a **Análise Sintática** forem válidas (`ResultadoSintatico.valido` e sem erros léxicos).
- Consumir a AST (`NoSintatico`), a entrada original (faixas em bytes) e o resultado léxico apenas se necessário para lexemas.
- Se a unidade for inválida léxica ou sintaticamente, a CLI **omite** a fase semântica (não percorre AST parcial/`recuperado`).

## Fatia A2 (primeira entrega)

Entra:

- Escopos (unidade, tipo, função/método, bloco, parâmetros).
- Declaração e uso de nomes; `redeclaracao` no mesmo escopo.
- Resolução de tipos anotados no **Ambiente Embutido** ∪ declarações da **Unidade**.
- Compatibilidade simples em atribuições, retornos e argumentos: identidade de tipo resolvido; `dynamic` aceita e é aceito.
- `var` / `final` / `const` **sem** anotação: nome entra na **Tabela de Símbolos** com tipo `dynamic` (sem inferir o inicializador).
- Diretivas de import: registrar prefixo (`as`) e nomes de `show` como origem externa; usos → `nome_externo`.

Não entra nesta fatia (explícito “para depois”):

- Inferência a partir do inicializador.
- Subtipagem além de identidade (`int`→`num`, etc.).
- Checagem de membros/seletores (`.x`, `.m()`): resolve-se só o receptor; não emitir `membro_ausente` nem arity.
- Validação de argumentos de tipo genérico além de cada argumento *resolver*; sem variância.
- `await`/`yield`/`break`/`continue` em contexto, definite assignment, promocões.

## Ambiente Embutido

Lista fechada da primeira entrega:

| Nome | Papel |
|---|---|
| `void` | Tipo |
| `dynamic` | Tipo (absorve compatibilidade) |
| `Object` | Tipo |
| `Null` | Tipo |
| `bool` | Tipo |
| `int` | Tipo |
| `double` | Tipo |
| `num` | Tipo |
| `String` | Tipo |
| `List` | Tipo nominal |
| `Map` | Tipo nominal |
| `Set` | Tipo nominal |
| `Record` | Tipo nominal, quando aparecer como nome |
| `print` | Função de topo |

Literais `true` / `false` / `null` continuam cobertos pelo léxico; não precisam de entrada extra além dos tipos `bool` / `Null`. Qualquer outro nome de biblioteca SDK está fora desta lista.

## Identidade de tipos

- `int` ≠ `int?`; anuláveis são tipos distintos se a AST os representar.
- `List<int>` ≠ `List<String>` ≠ `List` (estrutura anotada participa da identidade).
- Argumentos de tipo em genéricos embutidos ou locais precisam resolver; não há variância nesta fatia.
- Dois tipos são compatíveis na fatia A2 se forem idênticos após resolução, ou se qualquer lado for `dynamic`.

## Nome Externo

- Uso de nome que só existiria noutro arquivo, ou via prefixo/`show` de import, gera diagnóstico **`nome_externo`**, distinto de **`nao_declarado`**.
- Import sem `as` e sem `show` não cria nomes locais usáveis; referências continuam `nao_declarado` ou `nome_externo` conforme o caso documentado na implementação de testes (prefixo/`show` → externo; identificador fantasma sem vínculo de diretiva → não declarado).

## Tabela de Símbolos

Exposta no `ResultadoSemantico` (lista ou árvore consultável), com liberação pelo chamador.

Categorias da primeira entrega:

`embutido`, `prefixo_import`, `nome_importado`, `classe`, `mixin`, `enum`, `extensao`, `typedef`, `funcao`, `getter`, `setter`, `variavel`, `parametro`, `parametro_tipo`, `membro`

Cada entrada registra ao menos: nome, categoria, tipo quando conhecido, linha/faixa de declaração, e vínculo de escopo/dono quando for `membro` ou parâmetro. Membros de tipos locais **são registrados** na tabela, mesmo sem checagem de seletor em A2.

## Diagnósticos

Política: acumular erros independentes e continuar; quando não houver erro, mensagem explícita (ex.: “Nenhum erro semântico”). Sem coluna.

| Código | Condição |
|---|---|
| `redeclaracao` | Mesmo nome declarado duas vezes no mesmo escopo |
| `nao_declarado` | Uso de nome inexistente na **Unidade** e no **Ambiente Embutido**, sem vínculo de import externo |
| `nome_externo` | Uso que depende de outra unidade / prefixo ou nome de `show` |
| `tipo_nao_resolvido` | Anotação de tipo cujo nome não resolve |
| `tipo_incompativel` | Atribuição, retorno ou argumento com tipos resolvidos incompatíveis sob a regra de identidade + `dynamic` |

Apresentação CLI (após as tabelas léxicas e o resultado sintático), colunas sugeridas:

| Linha | Código | Encontrado | Mensagem |
|---:|---|---|---|

Seguida de resumo de sucesso ou falha semântica. Escape de lexemas como em `docs/analise-lexica.md`.

## Resultado e API prevista

Arquivos: `include/semantico.h`, `src/semantico.c`.

```text
ResultadoSemantico {
  entradas da Tabela de Símbolos,
  erros[],
  quantidade_erros,
  valido
}

analisar_semantico(entrada, tamanho, lexico, sintatico, resultado)  // 0 = falha de memória
liberar_resultado_semantico(resultado)
imprimir_resultado_semantico(entrada, resultado)
```

A CLI (`src/principal.c`) só chama a semântica se léxico e sintaxe forem válidos. Exit code operacional permanece como hoje (falhas de I/O/memória); validade semântica aparece no resumo impresso, no mesmo espírito das fases anteriores.

## Integração e testes

- Espelhar `tests/teste_sintatico.c` (API) e testes CLI/CMake: unidades auto-contidas + casos com import/`nome_externo` + incompatibilidade de tipos.
- Não exigir visitor público na AST; a travessia vive na implementação semântica.

## Critérios de aceite (A2)

1. `void main() {}` — válida semanticamente; `void` e (se aplicável) `main` resolvem via embutido/declaração.
2. `void main() { int x = 1; x = true; }` — `tipo_incompativel` na segunda atribuição (`bool` vs `int`), sem coluna.
3. `void main() { var x = 1; x = true; }` — `x` é `dynamic`; segunda atribuição **não** é erro de tipo.
4. `import 'a.dart' as a; void main() { a.foo(); }` — `nome_externo` no uso de `a`/`a.foo` conforme a regra do prefixo; não abre `a.dart`.
5. `void main() { y = 1; }` — `nao_declarado` para `y`.
6. `class C { int x; } void main() { C c; c.x; }` — `C`/`c` ok; **não** exige checagem de `c.x` nesta fatia; `x` pode constar como `membro` na tabela.
7. Unidade só com erro sintático — semântica não roda / não imprime tabela semântica de análise.
8. Dois `int x;` no mesmo escopo de bloco — `redeclaracao`.

## Fora do escopo (geral)

- Resolver módulos, codegen, execução.
- Fatias posteriores (inferência, subtipagem, membros, flow, null safety completo).
- Alterar o contrato da AST sintática para anotar tipos in-place nesta entrega.
