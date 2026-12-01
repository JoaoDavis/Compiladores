const PDFDocument = require("pdfkit");
const fs = require("fs");
const path = require("path");

const out = path.join(__dirname, "RELATORIO_TECNICO_COMPILADORES_DART.pdf");
const doc = new PDFDocument({
  size: "A4",
  margins: { top: 64, bottom: 64, left: 64, right: 64 },
  info: {
    Title: "Relatório Técnico - Compilador Dart 3.6",
    Author: "André Borges, João David, Samuel Vidal, Solon Rios",
    Subject: "AAI - Compiladores - COM 22026",
  },
});

const stream = fs.createWriteStream(out);
doc.pipe(stream);

const pageWidth = doc.page.width - doc.page.margins.left - doc.page.margins.right;

function ensureSpace(needed = 80) {
  if (doc.y + needed > doc.page.height - doc.page.margins.bottom) doc.addPage();
}

function h1(text) {
  ensureSpace(60);
  doc.moveDown(0.4);
  doc.font("Helvetica-Bold").fontSize(14).fillColor("#111").text(text, { width: pageWidth });
  doc.moveDown(0.35);
}

function h2(text) {
  ensureSpace(50);
  doc.moveDown(0.25);
  doc.font("Helvetica-Bold").fontSize(12).fillColor("#222").text(text, { width: pageWidth });
  doc.moveDown(0.2);
}

function p(text) {
  ensureSpace(40);
  doc.font("Helvetica").fontSize(10.5).fillColor("#111").text(text, {
    width: pageWidth,
    align: "justify",
    lineGap: 2,
  });
  doc.moveDown(0.35);
}

function bullet(text) {
  ensureSpace(36);
  doc.font("Helvetica").fontSize(10.5).fillColor("#111").text("•  " + text, {
    width: pageWidth,
    lineGap: 1.5,
  });
  doc.moveDown(0.15);
}

function code(text) {
  ensureSpace(48);
  doc.font("Courier").fontSize(8.5).fillColor("#111").text(text, {
    width: pageWidth,
    lineGap: 1,
  });
  doc.moveDown(0.35);
}

/* ========== CAPA ========== */
doc.font("Helvetica-Bold").fontSize(16).text("Ciência da Computação", { align: "center" });
doc.moveDown(0.3);
doc.font("Helvetica").fontSize(12).text("Disciplina: Compiladores", { align: "center" });
doc.text("Professora: Amanda Danielle Lima de Oliveira", { align: "center" });
doc.text("Atividade Autoinstrucional (AAI) — Valor: 10 pontos", { align: "center" });
doc.text("Data de apresentação do grupo: 01/12/2026", { align: "center" });
doc.moveDown(1.2);
doc.font("Helvetica-Bold").fontSize(18).text("Relatório Técnico", { align: "center" });
doc.moveDown(0.3);
doc.font("Helvetica-Bold").fontSize(14).text("Front-end de Compilador para Dart 3.6", { align: "center" });
doc.font("Helvetica").fontSize(11).text("Análise léxica, sintática e semântica em C11", { align: "center" });
doc.moveDown(1.4);
doc.font("Helvetica-Bold").fontSize(12).text("Integrantes do grupo", { align: "center" });
doc.moveDown(0.4);
doc.font("Helvetica").fontSize(11);
[
  "André Gonçalves Borges",
  "João David Oliveira de Carvalho",
  "Samuel Felipe de Freitas Vidal",
  "Solon Rios Soares",
].forEach((n) => doc.text(n, { align: "center" }));
doc.moveDown(1.2);
doc.font("Helvetica").fontSize(10).text("Repositório: https://github.com/JoaoDavis/Compiladores", {
  align: "center",
});
doc.text("Linguagem-alvo atribuída ao grupo: Dart", { align: "center" });

doc.addPage();

h1("1. Introdução e objetivo");
p(
  "Este relatório descreve a implementação de um front-end de compilador para a linguagem Dart, versão 3.6, desenvolvido em C11 como parte da Atividade Autoinstrucional da disciplina de Compiladores. O programa recebe um arquivo-fonte .dart por argumento de linha de comando e executa, em sequência, as três primeiras fases clássicas de um compilador: análise léxica, análise sintática e análise semântica."
);
p(
  "A saída no terminal inclui a lista de tokens reconhecidos, o diagnóstico sintático (com opção de impressão da AST via --ast) e, quando a unidade for léxica e sintaticamente válida, a verificação semântica básica com emissão de erros. O trabalho consolida, na prática, os conceitos exigidos no enunciado da AAI sem chegar à geração de código."
);

h1("2. Linguagem escolhida: Dart 3.6");
p(
  "O grupo recebeu a linguagem Dart. Adotamos como alvo a versão de linguagem 3.6, alinhada ao SDK Dart 3.6. Dart é uma linguagem orientada a objetos, com tipagem estática, suporte a programação assíncrona (async/await), padrões (patterns), registros, classes, mixins, enums, extensões e null safety. Em 3.6 destaca-se o recurso de separadores de dígitos em literais numéricos (por exemplo 1_000_000)."
);
p(
  "A referência gramatical primária do projeto é a gramática Dart.g do SDK na tag 3.6.0 (blob d4a7f9dfd0cb797a37e364c768101236f0d0e0bc). Pontos ambíguos foram conferidos com a documentação oficial em dart.dev. A especificação formal de Dart 3 ainda em atualização não substitui a gramática fixada quando houver divergência."
);
p(
  "Decisão central de escopo: cada execução analisa uma Unidade isolada — um único arquivo .dart — sem abrir arquivos referenciados por import, export, part ou part of, e sem resolver URIs. Essa decisão mantém o pipeline coerente entre as três fases e está registrada no ADR 0001 do repositório."
);

h1("3. Arquitetura e organização do código");
p(
  "O código está organizado em módulos C com cabeçalhos em include/ e implementações em src/. A compilação usa CMake (C11), com suíte de testes via CTest. O executável principal chama-se leitor_arquivo_txt."
);
bullet("src/principal.c — CLI: abre o arquivo, dispara as três fases e imprime resultados.");
bullet("src/arquivo.c / include/arquivo.h — leitura do arquivo-fonte.");
bullet("src/lexico.c / include/lexico.h — analisador léxico (scanner manual).");
bullet("src/sintatico.c / include/sintatico.h — parser LL recursivo descendente e AST.");
bullet("src/semantico.c / include/semantico.h — percurso da AST, escopos e checagens A2.");
p(
  "Em relação ao enunciado (lexer.c, parser.c, semantic.c, Makefile), o grupo manteve nomes em português (lexico, sintatico, semantico) e CMake no lugar de Makefile. Há instruções de build no README do repositório. Não se usam Lex/Flex, Yacc/Bison nem bibliotecas externas de parsing."
);

h2("3.1. Pipeline da CLI");
code(
  "Uso: leitor_arquivo_txt [--ast] <arquivo.dart>\n\n" +
    "1) Analise lexica   -> tabela de tokens + erros lexicos\n" +
    "2) Analise sintatica -> tabela de erros sintaticos + resumo\n" +
    "   (opcional --ast: imprime a AST indentada)\n" +
    "3) Analise semantica -> so se lexico e sintaxe forem validos\n" +
    "   tabela de erros semanticos + resumo"
);

h1("4. Análise léxica");
p(
  "O scanner foi implementado manualmente em C, conforme exigido. Ele percorre a entrada UTF-8 byte a byte, classifica lexemas segundo o catálogo em TOKENS.md e produz uma lista de tokens com linha, tipo e faixa [início, tamanho) na entrada original."
);
h2("4.1. Classes reconhecidas");
bullet("Identificadores e palavras reservadas/contextuais (unificadas como PALAVRA_RESERVADA, com exceções true/false/null).");
bullet("Literais numéricos: inteiro decimal, hexadecimal e real (incluindo separadores _ válidos de Dart 3.6).");
bullet("Literais de texto: strings simples, duplas, multilinha, brutas e interpoladas.");
bullet("Operadores e delimitadores (maior lexema válido em prefixos comuns).");
bullet("Comentários de linha e bloco (reconhecidos e omitidos da tabela de tokens).");
bullet("BOM, SCRIPT_TAG e EOF.");
h2("4.2. Erros e localização");
p(
  "Erros léxicos acumulam código, mensagem, linha e trecho (lexema). Exemplos: NUMERO_INVALIDO, ESCAPE_INVALIDO, STRING_NAO_TERMINADA, CARACTERE_INVALIDO, COMENTARIO_NAO_TERMINADO. A análise tenta continuar até o fim do arquivo. Limitação consciente: o enunciado pede linha e coluna; o projeto registra e exibe apenas a linha (decisão documentada em docs/analise-lexica.md)."
);
p(
  "A tabela de tokens impressa funciona como tabela inicial de classificação léxica. A Tabela de Símbolos propriamente dita, com categorias semânticas, é construída na fase semântica."
);

h1("5. Análise sintática");
h2("5.1. Abordagem e justificativa");
p(
  "Adotamos um analisador descendente recursivo (estilo LL), escrito à mão. A justificativa é prática e pedagógica: (i) mapeia diretamente as produções da gramática em funções C; (ii) facilita a construção incremental da AST e a recuperação por sincronização em ;, } e EOF; (iii) evita geradores automáticos, alinhado à avaliação da disciplina; (iv) permite tratar ambiguidades locais (por exemplo >> como fechamento de genéricos versus deslocamento) com sondas (lookahead controlado) sem tabela LR completa."
);
p(
  "A gramática de referência é a Dart.g 3.6.0. O parser consome os tokens do lexer e produz uma AST tipada (enum TipoNoSintatico) com categorias como NO_UNIDADE, NO_FUNCAO, NO_CLASSE, NO_IF, NO_FOR, NO_WHILE, NO_SWITCH, NO_ATRIBUICAO, NO_CHAMADA, NO_OPERACAO, NO_PADRAO, entre outras. Cada nó guarda faixa em bytes, linha inicial e marca de recuperação."
);

h2("5.2. Gramática em EBNF (recorte didático)");
p(
  "A gramática completa de Dart 3.6 é extensa. Abaixo apresentamos um recorte em EBNF que cobre o núcleo exigido pelo enunciado (declarações, atribuições, expressões, condicionais, repetição e chamadas), representativo do que o parser reconhece. A fonte de verdade permanece Dart.g 3.6.0 e as matrizes em docs/matriz-*.md."
);
code(
  "unidade        ::= { diretiva | metadado } { declaracao } EOF\n" +
    "diretiva       ::= import | export | library | part | part_of\n" +
    "declaracao     ::= classe | mixin | enum | extensao | typedef\n" +
    "                | funcao | variavel_topo\n" +
    "funcao         ::= [ tipo ] IDENT '(' [ params ] ')' [ async_mod ] bloco\n" +
    "bloco          ::= '{' { comando } '}'\n" +
    "comando        ::= decl_local | if | for | while | do_while\n" +
    "                | switch | try | return | break | continue\n" +
    "                | expressao ';' | bloco\n" +
    "decl_local     ::= (var | final | const | tipo) padrao_ou_id\n" +
    "                [ '=' expressao ] ';'\n" +
    "if             ::= 'if' '(' expressao [ 'case' padrao [ 'when' expr ] ] ')'\n" +
    "                comando [ 'else' comando ]\n" +
    "for            ::= 'for' '(' for_parts ')' comando\n" +
    "                | [ 'await' ] 'for' '(' decl 'in' expr ')' comando\n" +
    "while          ::= 'while' '(' expressao ')' comando\n" +
    "do_while       ::= 'do' comando 'while' '(' expressao ')' ';'\n" +
    "atribuicao     ::= atribuivel operador_atr expressao\n" +
    "expressao      ::= condicional\n" +
    "condicional    ::= if_null [ '?' expressao ':' expressao ]\n" +
    "if_null        ::= logico_ou { '??' logico_ou }\n" +
    "logico_ou      ::= logico_e { '||' logico_e }\n" +
    "logico_e       ::= igualdade { '&&' igualdade }\n" +
    "igualdade      ::= relacional { ('==' | '!=') relacional }\n" +
    "relacional     ::= aditiva { ('<' | '>' | '<=' | '>=') aditiva }\n" +
    "aditiva        ::= multiplicativa { ('+' | '-') multiplicativa }\n" +
    "multiplicativa ::= unaria { ('*' | '/' | '%' | '~/') unaria }\n" +
    "unaria         ::= ('!' | '-' | '~' | 'await') unaria | postfix\n" +
    "postfix        ::= primario { selecao | chamada | incremento }\n" +
    "chamada        ::= '(' [ args ] ')'\n" +
    "primario       ::= literal | IDENT | '(' expressao ')' | colecao | ..."
);
p(
  "Cobertura efetiva do parser: unidade e diretivas; declarações superiores (classes, mixins, enums, extensões, extension types, typedefs, funções, getters/setters); membros e parâmetros; tipos nomeados, genéricos, função, registro e anuláveis; comandos e controle de fluxo; padrões e guardas; expressões com precedência; coleções e strings interpoladas. A conformidade é exercitada por testes de API e CLI descritos nas matrizes do repositório."
);

h2("5.3. Erros e recuperação");
p(
  "Cada erro sintático registra linha, lexema encontrado (ou EOF), esperado e mensagem. Após erro, o parser tenta sincronizar em limites gramaticais para não travar e, quando possível, preservar trechos posteriores na AST marcada como recuperada. Erros léxicos recuperáveis não são duplicados como sintáticos, mas invalidam o resultado global."
);

doc.addPage();

h1("6. Análise semântica (fatia A2)");
p(
  "A semântica percorre a AST somente quando léxico e sintaxe são válidos. A fatia entregue (A2) cobre escopos (unidade, tipo, função/método, bloco, parâmetros), declaração e uso de nomes, redeclaração no mesmo escopo, resolução de tipos anotados via Ambiente Embutido unido às declarações da Unidade, e compatibilidade simples (identidade de tipo resolvido; dynamic aceita e é aceito)."
);
h2("6.1. Ambiente Embutido");
p(
  "Em vez de abrir dart:core, o compilador expõe um conjunto fechado: void, dynamic, Object, Null, bool, int, double, num, String, List, Map, Set, Record e a função print. Usos que dependeriam de outra unidade ou de prefixo/show de import geram o diagnóstico nome_externo, distinto de nao_declarado."
);
h2("6.2. Verificações obrigatórias do enunciado");
bullet("Declaração antes do uso: diagnosticado como nao_declarado (ou nome_externo quando aplicável).");
bullet("Compatibilidade de tipos em atribuições, retornos e argumentos: tipo_incompativel sob identidade + dynamic.");
bullet("Redeclaração no mesmo escopo: redeclaracao.");
bullet("Escopos aninhados: blocos internos podem redeclarar nomes sem conflito com o escopo externo.");
bullet("Aridade e tipos em chamadas: tipos de argumentos são checados na fatia A2; aridade/membros de seletores (.x, .m()) ficam parcialmente fora (membros são registrados na tabela, mas seletores não emitem membro_ausente nesta fatia).");
p(
  "var/final/const sem anotação entram na tabela com tipo dynamic (sem inferência do inicializador). A CLI imprime Linha | Codigo | Encontrado | Mensagem e o resumo semantica valida/invalida."
);

h1("7. Decisões de projeto");
bullet("Unidade isolada: não resolver imports/parts (ADR 0001).");
bullet("Scanner e parser manuais em C11, sem geradores.");
bullet("Parser LL recursivo descendente com sondas para ambiguidades locais.");
bullet("Localização por linha (sem coluna), consistente nas três fases.");
bullet("Semântica em fatias: A2 entregue; inferência, subtipagem ampla e null-safety completo ficam para depois.");
bullet("Testes automatizados de API (teste_sintatico, teste_semantico) e CLI (CMake/CTest), além de casos demo/ para apresentação.");
bullet("Documentação de domínio em GLOSSARY.md, ADRs e docs/analise-*.md.");

h1("8. Casos de teste da demonstração");
p(
  "Para a apresentação ao vivo, o repositório inclui em demo/ pelo menos os três cenários pedidos pelo enunciado, além de um arquivo válido adicional:"
);
bullet("demo/correto.dart — unidade válida (léxico, sintaxe e semântica).");
bullet("demo/erro_lexico.dart — número malformado 1_ (NUMERO_INVALIDO).");
bullet("demo/erro_sintatico.dart — expressão ausente após =.");
bullet("demo/erro_semantico.dart — atribuição int <- bool (tipo_incompativel).");
bullet("demo/com_erros.dart — vários erros semânticos acumulados.");
p("Exemplo de execução (após build com CMake):");
code(
  "cmake -S . -B build/suite-a2 -G Ninja\n" +
    "cmake --build build/suite-a2\n" +
    "./build/suite-a2/leitor_arquivo_txt demo/correto.dart\n" +
    "./build/suite-a2/leitor_arquivo_txt --ast demo/erro_sintatico.dart\n" +
    "./build/suite-a2/leitor_arquivo_txt demo/erro_semantico.dart"
);

h1("9. Dificuldades encontradas");
bullet(
  "Cobertura da gramática Dart 3.6: a linguagem é ampla (padrões, records, extension types, cascatas, genéricos aninhados). Foi necessário inventariar alternativas e matrizes de conformidade para não reduzir o escopo silenciosamente."
);
bullet(
  "Integração léxico-sintático: fechamentos >>/>>> em genéricos versus operadores de deslocamento; strings interpoladas com expressões que contêm chaves; palavras contextuais cujo papel depende do contexto."
);
bullet("Recuperação de erros sem loops infinitos e sem perder trechos posteriores úteis na AST.");
bullet(
  "Semântica sem SDK real: definir Ambiente Embutido e Nome Externo para manter checagens úteis em arquivo isolado."
);
bullet("Coordenação do grupo e histórico de commits individuais no GitHub, exigidos pelo enunciado.");

h1("10. Limitações da implementação");
bullet("Sem geração de código intermediário ou nativo; o produto é um front-end de análise.");
bullet("Sem resolução real de bibliotecas, URIs ou multiarquivo.");
bullet("Sem coluna nos diagnósticos (apenas linha).");
bullet("Sem inferência de tipos a partir do inicializador; var é tratado como dynamic.");
bullet("Sem subtipagem além de identidade (ex.: int não é aceito onde se exige num nesta fatia).");
bullet("Checagem de membros/seletores e aridade completa de métodos ainda limitada na A2.");
bullet("Build principal via CMake (não Makefile clássico); nomes de arquivos em português.");
bullet(
  "Tabela de símbolos semântica é construída e consultável na API; a CLI prioriza a impressão das tabelas de erros/resumo por fase."
);

h1("11. Uso de ferramentas de IA generativa");
p(
  "Conforme permitido pelo enunciado, o grupo utilizou assistentes de IA generativa (Cursor / modelos de código) como apoio ao aprendizado e à produtividade: elaboração e revisão de documentação técnica, sugestões de casos de teste, auxílio na organização de issues/matrizes e apoio pontual em trechos de implementação. Todo o código entregue foi revisado, compilado e validado pelos integrantes por meio da suíte de testes e de execuções manuais da CLI. O grupo é integralmente responsável pelo material e está apto a explicá-lo na arguição."
);

h1("12. Conclusão");
p(
  "O projeto entrega um analisador em C11 para Dart 3.6 que reconhece tokens, constrói AST com recuperação de erros e realiza verificações semânticas básicas sobre uma Unidade isolada. Atende ao objetivo da AAI de consolidar as três primeiras fases de um compilador sobre linguagem real, com repositório público, casos de demonstração e documentação das decisões e limites."
);

h1("Referências");
bullet("Enunciado AAI — COM 22026 — Compiladores (Prof. Amanda Danielle Lima de Oliveira).");
bullet("Dart SDK 3.6.0 — tools/spec_parser/Dart.g (gramática de referência).");
bullet("Documentação da linguagem Dart: https://dart.dev/language");
bullet("Anúncio Dart 3.6: https://dart.dev/blog/announcing-dart-3-6");
bullet("Repositório do projeto: https://github.com/JoaoDavis/Compiladores");
bullet(
  "Documentos internos: GLOSSARY.md, docs/analise-lexica.md, docs/analise-sintatica.md, docs/analise-semantica.md, docs/adr/0001-unidade-isolada-ambiente-embutido.md, TOKENS.md."
);

doc.end();

stream.on("finish", () => {
  console.log("PDF gerado:", out);
});
