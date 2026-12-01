# Compilador Dart 3.6

Vocabulário do front-end que analisa uma unidade Dart 3.6 em C11, fase a fase.

## Language

**Unidade**:
Um único arquivo `.dart` analisado de forma isolada, sem abrir arquivos referenciados por diretivas.
_Avoid_: Módulo, biblioteca resolvida, programa completo

**Análise Léxica**:
Fase que classifica lexemas da **Unidade** em tokens e registra erros léxicos.
_Avoid_: Scanner (como nome de fase), tokenização

**Análise Sintática**:
Fase que consome os tokens da **Análise Léxica** e produz a AST da **Unidade**, com erros sintáticos e recuperação.
_Avoid_: Parser (como nome de fase)

**Análise Semântica**:
Fase que, sobre uma **Unidade** léxica e sintaticamente válida, verifica escopos, declaração e uso de nomes e tipos básicos sem resolver arquivos externos.
_Avoid_: Type checker (como nome único da fase), analyzer do SDK

**Nome Externo**:
Nome cuja resolução exigiria outra **Unidade**, biblioteca ou URI — fora do escopo da **Análise Semântica** nesta entrega.
_Avoid_: Import resolvido, símbolo de biblioteca

**Ambiente Embutido**:
Conjunto fechado e documentado de nomes e tipos disponibilizados em toda **Unidade** sem abrir bibliotecas (substituto local de `dart:core` nesta fase).
_Avoid_: SDK, dart:core resolvido, prelude implícito não listado

**Tabela de Símbolos**:
Registro consultável dos nomes visíveis na **Unidade** — declarações locais mais o **Ambiente Embutido** — com categoria e tipo quando a fase os conhece.
_Avoid_: Symbol table (como termo canônico), environment interno opaco sem contrato
