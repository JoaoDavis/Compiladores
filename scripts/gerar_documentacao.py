"""Gera TOKENS.md e TOKENS.docx com a mesma fonte, sem dependencias externas."""
from pathlib import Path
import re
from zipfile import ZipFile, ZIP_DEFLATED
from xml.sax.saxutils import escape
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
parts = []
tables = []
patterns = {}


def text(value):
    parts.append(value.strip() + '\n\n')


def table(headers, rows):
    rows = [list(map(str, row)) for row in rows]
    tables.append((headers, rows))
    def cell(value):
        return str(value).replace('|', r'\|').replace('\n', ' ')
    parts.append('| ' + ' | '.join(map(cell, headers)) + ' |\n')
    parts.append('| ' + ' | '.join('---' for _ in headers) + ' |\n')
    for row in rows:
        assert len(row) == len(headers)
        parts.append('| ' + ' | '.join(map(cell, row)) + ' |\n')
    parts.append('\n')


def ficha(name, regex, content, states, finals, transitions, examples=''):
    text('### ' + name)
    text('Conteúdo: ' + content)
    if regex:
        patterns[name] = regex
        text('Expressão regular (expandida):\n\n```regex\n' + regex + '\n```')
    else:
        text('Expressão regular clássica completa: não se aplica; justificativa e algoritmo abaixo.')
    text('Autômato: inicial `q0`; estados ' + states + '; finais ' + finals + '.')
    table(['Origem', 'Entrada / condição', 'Destino / ação'], transitions)
    if examples:
        text('Exemplos: ' + examples)


reserved = 'assert break case catch class const continue default do else enum extends false final finally for if in is new null rethrow return super switch this throw true try var void with while'.split()
context = 'await yield'.split()
builtin = 'abstract as covariant deferred dynamic export extension external factory Function get implements import interface late library mixin operator part required set static type typedef'.split()
free = 'async base hide of on sealed show sync when'.split()
symbols = {
    'Aritmético': '+ - * / ~/ % ++ --'.split(),
    'Comparação': '== != < > <= >='.split(),
    'Lógico': '! && ||'.split(),
    'Bits': '~ & | ^ << >> >>>'.split(),
    'Atribuição': '= += -= *= /= ~/= %= &= |= ^= <<= >>= >>>= ??='.split(),
    'Acesso e nulidade': '? : ?? ?. . .. ?..'.split(),
    'Expansão': '... ...?'.split(),
    'Outros': '=> @ #'.split(),
    'Delimitador': '( ) [ ] { } , ;'.split(),
}

text('''# Análise léxica de Dart: classificações, regex e autômatos

Documento de referência para a implementação do compilador. O código atual lê arquivos `.txt`; este catálogo especifica o reconhecimento léxico a implementar. A referência é o Dart 3 documentado em dart.dev, incluindo separadores numéricos de Dart 3.6 ou superior. A lista de palavras segue a página oficial de palavras-chave consultada em 10/11/2026. Propostas experimentais da branch `main` do SDK não alteram automaticamente este catálogo.

## Convenções de reconhecimento

Cada ficha apresenta conteúdo, regex e autômato por transições. Uma tabela de transições é uma representação formal de autômato, equivalente a um diagrama de estados. `q0` é o inicial; os finais são indicados em cada ficha. Transições ausentes vão ao estado de rejeição `⊥`, que possui laço para qualquer entrada. Na varredura, guarde o último estado final e retorne ao fim do maior lexema válido. O caractere de separação não faz parte do token.

Regex em sintaxe compatível com Python `re`/PCRE, aplicada na posição atual (`match`, não busca livre). Para testar um lexema isolado, use `fullmatch`. O lookahead `(?!...)` verifica sem consumir; pode ser substituído no lexer pela consulta ao próximo caractere. Não use `\\b` como substituto da fronteira de identificador, pois `$` também pertence a identificadores Dart.

Prioridades de varredura: prefixos de três aspas antes de strings de uma aspa; strings prefixadas por r antes do identificador isolado r; comentários antes de operadores / e *. O BOM opcional pode vir após espaços e comentários iniciais. SCRIPT_TAG pode vir após BOM opcional, espaços e comentários iniciais, antes da unidade Dart. Dentro de strings e comentários, valem as regras do estado atual. Após reconhecer um identificador inteiro, consulte a lista de palavras.

Abreviações nas transições: `D=[0-9]`, `H=[0-9a-fA-F]`, `L=[A-Za-z_$]`, `C=[A-Za-z0-9_$]`; `EOF` é fim da entrada, `ε` é ação sem consumo. Cada ocorrência de uma submáquina deve ser instanciada no estado de origem e retornar ao destino indicado. Isso define um autômato finito expandível, não uma chamada recursiva, salvo os casos expressamente descritos com pilha.

## Catálogo completo de classificações
''')
table(['Classificação', 'O que entra'], [
    ('IDENTIFICADOR', 'Nomes de variáveis, funções e tipos; palavras da linguagem são classificadas após a leitura completa.'),
    ('PALAVRA_RESERVADA / CONTEXTUAL / INTERNA', 'Todas as palavras das fichas individuais; distinguir contexto no parser.'),
    ('INTEIRO_DECIMAL / INTEIRO_HEXADECIMAL / REAL', 'Literais numéricos, incluindo separadores _ entre dígitos.'),
    ('BOOLEANO / NULO', 'true, false e null; são palavras reservadas com valor literal.'),
    ('STRING_SIMPLES / DUPLA', 'Texto de uma linha, escapes e interpolação simples $nome.'),
    ('STRING_MULTILINHA_SIMPLES / DUPLA', 'Texto com três aspas, quebras de linha, escapes e $nome.'),
    ('STRING_BRUTA_SIMPLES / DUPLA / MULTILINHA_SIMPLES / MULTILINHA_DUPLA', 'Texto prefixado por r, sem escapes nem interpolação.'),
    ('STRING_INTERPOLADA e fragmentos', 'Texto e marcadores ${ e } intercalados com tokens de expressões.'),
    ('OPERADOR / DELIMITADOR / OUTROS_SIMBOLOS', 'Cada símbolo listado nas fichas individuais.'),
    ('ESPACO / COMENTARIO_LINHA / COMENTARIO_BLOCO', 'Separadores e comentários; normalmente descartados. Documentação pode ser preservada.'),
    ('SCRIPT_TAG / BOM', 'Cabeçalho #! inicial e marca Unicode U+FEFF inicial.'),
    ('EOF / ERRO_LEXICO', 'Condições internas do analisador, sem lexema regular consumido.'),
])
text('''Listas, mapas, conjuntos, registros, anotações e literais de símbolo como `#nome` são construções sintáticas de vários tokens. `int`, `double`, `String`, `bool`, `List`, `print` e `main` entram como identificadores. Comentários e espaços são reconhecidos pelo lexer, embora normalmente não sejam entregues ao parser. O sinal de `-42` é um operador separado.

## Identificadores e palavras
''')
ficha('IDENTIFICADOR', r'[A-Za-z_$][A-Za-z0-9_$]*', 'nome, _privado, $valor, item2.', '{q0,q1}', '{q1}', [('q0','L','q1'),('q1','C','q1')])
text('''### Fichas individuais de palavras

Cada linha define um autômato com estados `q0` até `qn`, onde `n` é o comprimento da palavra; inicial `q0`, único final `qn`. A coluna de autômato contém todas as transições. A fronteira da regex é verificada externamente ao caminho de letras: aceitar apenas se o próximo caractere não pertence a `C` ou é EOF. Alternativamente, leia IDENTIFICADOR inteiro e consulte a tabela. Assim `ifade` permanece identificador.
''')
rows = []
for category, words in [('Reservada',reserved),('Contextual',context),('Identificador interno',builtin),('Contextual livre',free)]:
    for word in words:
        path = '; '.join(f'q{i} --{c}--> q{i+1}' for i,c in enumerate(word)) + ' (F)'
        rows.append([category, '`'+word+'`', '`'+word+r'(?![A-Za-z0-9_$])`', '`'+path+'`'])
table(['Categoria','Lexema','Regex exata','Autômato'], rows)
text('''Reservadas não podem ser identificadores. `await` e `yield` têm restrições dependentes de contexto. Identificadores internos não podem nomear tipos, extensões ou prefixos de importação, mas podem identificar outros elementos. Contextuais livres podem ser usados como identificadores; o parser decide seu papel gramatical. `true`, `false` e `null` são classificados como BOOLEANO e NULO, sem emitir um segundo token PALAVRA.
''')
for name,words in [('BOOLEANO',['true','false']),('NULO',['null'])]:
    trans=[]
    for word in words:
        for i,c in enumerate(word):
            trans.append(('q0' if i==0 else word+str(i), c, word+str(i+1)))
    ficha(name,'(?:'+'|'.join(words)+r')(?![A-Za-z0-9_$])', ', '.join(words), 'q0 e os estados dos caminhos abaixo', '{'+', '.join(w+str(len(w)) for w in words)+'}',trans)

text('## Números')
ds=r'[0-9](?:_*[0-9])*'
hs=r'[0-9a-fA-F](?:_*[0-9a-fA-F])*'
ficha('INTEIRO_DECIMAL',ds,'Dígitos decimais; um ou mais _ apenas entre dígitos.','{q0,q1,qU}','{q1}', [('q0','D','q1'),('q1','D','q1'),('q1','_','qU'),('qU','_','qU'),('qU','D','q1')], '`0`, `42`, `1_000`, `1__000`.')
ficha('INTEIRO_HEXADECIMAL','0[xX]'+hs,'Prefixo 0x ou 0X e dígitos hexadecimais.','{q0,q1,q2,q3,qU}','{q3}', [('q0','0','q1'),('q1','x ou X','q2'),('q2','H','q3'),('q3','H','q3'),('q3','_','qU'),('qU','_','qU'),('qU','H','q3')], '`0xFF`, `0X2a`, `0xAB_CD`.')
real=rf'(?:{ds}\.{ds}|\.{ds})(?:[eE][+-]?{ds})?|{ds}[eE][+-]?{ds}'
rt=[('q0','D','qI'),('q0','.','qP'),('qI','D','qI'),('qI','_','qIU'),('qIU','_','qIU'),('qIU','D','qI'),('qI','.','qP'),('qP','D','qF'),('qF','D','qF'),('qF','_','qFU'),('qFU','_','qFU'),('qFU','D','qF'),('qI ou qF','e ou E','qX'),('qX','+ ou -','qS'),('qX ou qS','D','qE'),('qE','D','qE'),('qE','_','qEU'),('qEU','_','qEU'),('qEU','D','qE')]
ficha('REAL',real,'Número com fração e/ou expoente; sinal inicial separado.','{q0,qI,qIU,qP,qF,qFU,qX,qS,qE,qEU}','{qF,qE}',rt,'`3.14`, `.5`, `1e3`, `2.5E-2`, `1_000.25`, `1e1_0`.')
text('''Os estados após `_`, ponto ou sinal do expoente não são finais. A classificação é lexical: `double x = 1;` contém INTEIRO_DECIMAL mesmo que o contexto permita convertê-lo. Regras de valor e faixa são verificadas após a identificação. Prefixos malformados (`0x`, `1e+`, `1_`) devem produzir diagnóstico adequado. O ponto de `1.toString()` pode iniciar acesso; o lexer deve preservar o último reconhecimento válido. Separadores numéricos exigem versão de linguagem >= 3.6.

## Strings e escapes

As fichas seguintes incluem `$nome`, mas não `${expressão}`. Essa separação permite descrever precisamente a parte regular e justificar a parte que exige pilha. `r` minúsculo é o prefixo bruto. Não há token separado de caractere: uma letra entre aspas é uma string.
''')
E=r'\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu\r\n])'
EM=r'\\(?:[nrbtv]|x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4}|u\{[0-9a-fA-F]{1,6}\}|[^nrbtvxu])'
I=r'\$[A-Za-z_][A-Za-z0-9_]*'
text('''### Subautômato E: escape

Fragmento auxiliar, não token entregue ao parser. Entrada `e0`; final `eF`; chamado após encontrar uma barra invertida no corpo. Seu número de estados é finito. A validação do valor Unicode ocorre na interpretação do literal.
''')
text('```regex\n'+E+'\n```')
table(['Origem','Entrada','Destino'], [('e0',chr(92),'e1'),('e1','n,r,b,t,v','eF'),('e1','x','x0'),('x0','H','x1'),('x1','H','eF'),('e1','u','u0'),('u0','H','u1'),('u1','H','u2'),('u2','H','u3'),('u3','H','eF'),('u0','{','b0'),('b0','H','b1'),('b1 até b5','H','próximo b'),('b1 até b6','}','eF'),('e1','Qualquer caractere exceto n,r,b,t,v,x,u,CR,LF','eF')])
text('Para strings multilinha, use E_M: o mesmo autômato permite também CR e LF na última transição. O escape de aspas, de barra invertida e de dólar está no último ramo. A forma curta `\\u` exige quatro dígitos; a forma com chaves exige de um a seis.')
text('### Subautômato I: interpolação simples\n\nRegex: `'+I+'`. Estados `i0,i1,i2`; inicial `i0`, final `i2`: `i0 --$--> i1`, `i1 --[A-Za-z_]--> i2`, `i2 --[A-Za-z0-9_]--> i2`. O identificador dessa forma não contém `$`.')
string_fragments = []
for raw in [False,True]:
    for multi in [False,True]:
        for quote,kind in [("'",'SIMPLES'),('"','DUPLA')]:
            delim=quote*(3 if multi else 1)
            name='STRING_'+('BRUTA_' if raw else '')+('MULTILINHA_' if multi else '')+kind
            if raw:
                unit=rf'(?!{delim})[\s\S]' if multi else '[^'+quote+r'\r\n]'
            else:
                char=r'[^\\$]' if multi else '[^'+quote+r'\\$\r\n]'
                unit=(rf'(?!{delim})' if multi else '')+'(?:'+char+'|'+(EM if multi else E)+'|'+I+')'
            pattern=('r' if raw else '')+delim+'(?:'+unit+')*'+delim
            if not raw:
                string_fragments.append((name, delim, '(?:'+unit+')*'))
            t=[]
            prev='q0'
            if raw:
                t.append(('q0','r','qR'));prev='qR'
            for j in range(len(delim)):
                target='B' if j==len(delim)-1 else 'a'+str(j+1)
                t.append((prev,quote,target));prev=target
            if multi:
                t += [('B',quote,'Q1'),('Q1',quote,'Q2'),('Q2',quote,'F')]
                if raw:
                    t += [('B,Q1,Q2','Qualquer caractere diferente das aspas','B')]
                else:
                    t += [('B,Q1,Q2','Caractere diferente das aspas, de barra invertida e de $ (inclui CR/LF)','B'),('B,Q1,Q2','E_M completo','B'),('B,Q1,Q2','I completo','B')]
            else:
                t.append(('B',quote,'F'))
                t.append(('B','Caractere diferente das aspas e de CR/LF'+('' if raw else ', barra invertida e $'),'B'))
                if not raw: t += [('B','E completo','B'),('B','I completo','B')]
            state_set={state for tr in t for group in [tr[0],tr[2]] for state in group.split(',')}
            states='{'+','.join(sorted(state_set))+'}'
            if not raw:
                states += ', mais cópias dos estados de E/E_M e I nas transições indicadas'
            ficha(name,pattern,'Delimitador '+repr(delim)+('; prefixo r, sem escapes ou interpolação.' if raw else '; escapes e $nome, com ${...} tratado na ficha seguinte.'),states,'{F}',t)

text('''### STRING_INTERPOLADA: expressão entre chaves

Não existe regex clássica ou autômato finito para reconhecer a construção completa com profundidade arbitrária de expressões e strings aninhadas. A impossibilidade é do reconhecimento completo, não dos seus fragmentos regulares. Use os autômatos anteriores para texto e escapes e a máquina com pilha abaixo. Para cada forma não bruta, o delimitador d é uma ou três aspas simples ou duplas, já especificado na ficha correspondente.
''')
table(['Fragmento','Regex / conteúdo','Autômato finito'], [('ABERTURA','O delimitador literal d','Cadeia das aspas da ficha da string, até estado B.'),('TEXTO','Repetição das unidades regulares da ficha, até delimitador ou ${','Estados B,Q1,Q2 conforme forma; E e I retornam a B.'),('INTERPOLACAO_INICIO',r'\$\{','q0 --$--> q1 --{--> q2(F)'),('INTERPOLACAO_FIM',r'\}', 'q0 --}--> q1(F), somente no contexto correto.'),('FECHAMENTO','O delimitador literal d','Cadeia final da ficha da string, até F.')])
text('As regex expandidas de TEXTO, para cada forma, são as seguintes. O fragmento pode ser vazio; só emiti-lo se consumir pelo menos um caractere. Delimitadores e marcadores sempre avançam a entrada. O estado inicial de TEXTO é B; finais B e, para multilinha, Q1 e Q2. Não inclua F, pois F consome o fechamento.')
for name,delim,unit_pattern in string_fragments:
    text('#### TEXTO de '+name+'\n\n```regex\n'+unit_pattern+'\n```\n\nABERTURA e FECHAMENTO têm regex `'+re.escape(delim)+'`; seus autômatos são os caminhos de aspas da ficha '+name+'.')
table(['Estado / contexto','Entrada','Ação e destino'], [('q0','Abertura não bruta d','Guardar d; entrar em TEXTO.'),('TEXTO','Unidade regular da ficha','Consumir; permanecer em TEXTO.'),('TEXTO','${','Empilhar contexto da string e chave da interpolação; entrar em EXPRESSAO.'),('EXPRESSAO','{ fora de comentário/string','Empilhar chave comum; emitir delimitador.'),('EXPRESSAO','} fechando chave comum','Desempilhar; continuar EXPRESSAO.'),('EXPRESSAO','} fechando interpolação','Desempilhar contexto; voltar a TEXTO da string correta.'),('EXPRESSAO','Abertura de string/comentário','Usar sua máquina; chaves em seu texto não contam.'),('EXPRESSAO','Outro token','Usar a ficha correspondente.'),('TEXTO','Fechamento d','Final F; retornar ao contexto anterior se houver.'),('TEXTO ou EXPRESSAO','EOF sem fechamento','ERRO_LEXICO.')])
text('''Estados de controle: q0, TEXTO, EXPRESSAO, F, ERRO; inicial q0, final F. A pilha é ilimitada no modelo teórico. A expressão entre chaves também precisa de análise sintática. Exemplo: `"valor: ${f({'x': 1})}"`. Um contador simples sem distinguir strings/comentários não é suficiente. Strings brutas nunca entram nessa máquina de interpolação.

## Símbolos individuais

Cada linha especifica uma regex literal e todas as transições do autômato. Inicial q0; estados q0 até qn; único final qn, com n igual ao comprimento do lexema. A união dos autômatos pode compartilhar prefixos em um trie. Estados finais intermediários são guardados para a regra do maior lexema. `:` pertence a uma única entrada; seu papel gramatical depende do parser.
''')
rows=[]
for category,items in symbols.items():
    for item in items:
        pat=re.escape(item)
        path='; '.join(f'q{i} --{c}--> q{i+1}' for i,c in enumerate(item))+' (F)'
        rows.append([category,'`'+item+'`','`'+pat+'`','`'+path+'`'])
table(['Classe','Lexema','Regex exata','Autômato'],rows)
text('''`as` e `is` são palavras; `is!` pode ser `is` seguido de `!`. `[]`, `()`, `?[]`, `async*` e `sync*` são sequências de tokens. `>` em tipos genéricos requer coordenação com o parser, pois `>>` e `>>>` também são operadores. `!` pode negar booleanos ou afirmar não nulidade; `?` pode marcar tipo anulável, condição, padrão ou elemento de coleção. O lexema permanece igual. A semântica e a precedência são do parser.

## Espaços, comentários e cabeçalhos
''')
ficha('ESPACO',r'[ \t\r\n]+','Espaço ASCII, tabulação, CR e LF; descartados com atualização de posição.','{q0,q1}','{q1}',[('q0','Espaço, TAB, CR ou LF','q1'),('q1','Espaço, TAB, CR ou LF','q1')])
ficha('COMENTARIO_LINHA',r'//[^\r\n]*','// até antes de CR/LF ou EOF; inclui /// de documentação.','{q0,q1,q2}','{q2}',[('q0','/','q1'),('q1','/','q2'),('q2','Qualquer caractere exceto CR/LF','q2')])
ficha('COMENTARIO_BLOCO',None,'/* ... */, inclusive documentação /** ... */ e aninhamento.','{q0,q1,C,S,A,F}, com contador n','{F}',[('q0','/','q1'),('q1','*','C; n=1'),('C','/','S'),('C','*','A'),('C','Outro','C'),('S','*','C; incrementar n'),('S','/','S'),('S','Outro','C'),('A','/','Decrementar n; F se zero, senão C'),('A','*','A'),('A','Outro','C'),('C,S,A','EOF','Erro: comentário não terminado')])
text('''Justificativa: aberturas e fechamentos podem estar aninhados em profundidade arbitrária. Um autômato finito não armazena essa profundidade; a tabela é uma máquina com contador (equivalente ao uso de uma pilha de um símbolo). Uma regex para profundidade limitada não descreve todos os comentários Dart. Aspas dentro de comentários são texto comum.
''')
ficha('SCRIPT_TAG',r'\#![^\r\n]*(?:\r\n|\r|\n)','Linha inicial #! com quebra final; apenas no início, depois de BOM opcional.','{q0,q1,q2,qR,F}','{qR,F}',[('q0','#','q1'),('q1','!','q2'),('q2','Exceto CR/LF','q2'),('q2','CR','qR'),('q2','LF','F'),('qR','LF','F')])
ficha('BOM',r'\uFEFF','Marca de ordem de bytes U+FEFF opcional no cabeçalho, inclusive após espaços ou comentários iniciais.','{q0,F}','{F}',[('q0','U+FEFF','F')])
text('''## EOF e erros

EOF é uma condição do leitor; não consome caracteres e não deve usar uma regex vazia que provoque laço infinito. Autômato de controle: LEITURA --entrada esgotada, sem contexto aberto--> EOF_FINAL. Se houver string, comentário ou interpolação pendente: LEITURA --EOF--> ERRO. O inicial é LEITURA e os terminais são EOF_FINAL e ERRO.

ERRO_LEXICO não possui linguagem de lexemas válidos. Para cada ficha, uma transição não definida ou entrada encerrada em estado obrigatório não final resulta em rejeição; o lexer usa a posição para diagnosticar e aplicar a recuperação escolhida. Distinguir fim de um token válido de uma sequência malformada, como prefixo hexadecimal vazio. Tipos, precedência, validade de expressões e faixas numéricas não são decididos por regex.

## Exemplo de identificação

```dart
final int total = 1_000;
if (total >= 10) print('valor: $total');
```

`final` e `if`: palavras reservadas; `int`, `total` e `print`: identificadores; `=` e `>=`: operadores; `1_000` e `10`: inteiros decimais; `(`, `)` e `;`: delimitadores; `'valor: $total'`: STRING_SIMPLES com interpolação simples. Espaços e quebras são descartados. Ao final, emitir EOF.

## Referências e reprodução

- [Palavras-chave e suas categorias](https://dart.dev/language/keywords).
- [Tipos, números, separadores e strings](https://dart.dev/language/built-in-types).
- [Operadores](https://dart.dev/language/operators).
- [Especificação da linguagem](https://spec.dart.dev/DartLangSpecDraft.pdf).
- [Gramática de referência do SDK](https://github.com/dart-lang/sdk/blob/main/tools/spec_parser/Dart.g): referência auxiliar para escapes, fragmentos de strings e comentários; main contém também propostas futuras.

Para reproduzir os arquivos com a mesma fonte: `python scripts/gerar_documentacao.py`. O gerador valida as regex, as colunas das tabelas e a estrutura XML do Word antes de gravar os dois documentos.
''')


def validate():
    for pattern in patterns.values():
        re.compile(pattern)
    cases={
        'INTEIRO_DECIMAL':(['0','1_000','1__0'],['_1','1_']),
        'INTEIRO_HEXADECIMAL':(['0xA_B','0X0'],['0x','0x_F','0xG']),
        'REAL':(['.5','1.0','1e+2','1_0.2_5e-1_0'],['1','1.','1e+','1._2']),
    }
    for raw in [False,True]:
        for multi in [False,True]:
            for quote,kind in [("'",'SIMPLES'),('"','DUPLA')]:
                name='STRING_'+('BRUTA_' if raw else '')+('MULTILINHA_' if multi else '')+kind
                d=quote*(3 if multi else 1)
                prefix=('r' if raw else '')+d
                valid=[prefix+'abc'+d,prefix+d]
                invalid=[prefix+'abc']
                if multi: valid += [prefix+'a\nb'+d,prefix+quote+'x'+d]
                else: invalid += [prefix+'a\nb'+d]
                if raw: valid += [prefix+'$name '+r'\xZZ'+d]
                else:
                    valid += [prefix+'$nome '+r'\x41\u0042\u{43}'+d]
                    invalid += [prefix+r'\xZZ'+d,prefix+'${a}'+d]
                cases[name]=(valid,invalid)
    for name,(valid,invalid) in cases.items():
        for value in valid: assert re.fullmatch(patterns[name],value),(name,value)
        for value in invalid: assert not re.fullmatch(patterns[name],value),(name,value)
    for word in reserved+context+builtin+free:
        pattern=word+r'(?![A-Za-z0-9_$])'
        assert re.match(pattern,word+'(')
        assert not re.match(pattern,word+'$x')
        assert not re.match(pattern,word+'x')


def docx(markdown):
    ns='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
    page_width = 11906
    margin = 1000
    content_width = page_width - 2 * margin

    def p(value,style='Normal', bold=False):
        value=value.replace('`','').replace('**','')
        runs = '<w:r><w:rPr>'+('<w:b/>' if bold else '')+'</w:rPr>'
        runs += '<w:br/>'.join('<w:t xml:space="preserve">'+escape(line)+'</w:t>' for line in value.split('\n'))
        runs += '</w:r>'
        return f'<w:p><w:pPr><w:pStyle w:val="{style}"/></w:pPr>{runs}</w:p>'

    body=[]; current=[]; code=False; counts=[]; cards=[]

    def make_table(rows, widths, header=True, mono_columns=()):
        assert sum(widths)==content_width
        borders=''.join(f'<w:{edge} w:val="single" w:sz="4" w:color="CBD5E1"/>' for edge in ['top','bottom','left','right','insideH','insideV'])
        xml = '<w:tbl><w:tblPr>'
        xml += f'<w:tblW w:w="{content_width}" w:type="dxa"/><w:tblLayout w:type="fixed"/>'
        xml += '<w:tblCellMar><w:top w:w="90" w:type="dxa"/><w:left w:w="110" w:type="dxa"/><w:bottom w:w="90" w:type="dxa"/><w:right w:w="110" w:type="dxa"/></w:tblCellMar>'
        xml += '<w:tblBorders>'+borders+'</w:tblBorders></w:tblPr>'
        xml += '<w:tblGrid>'+''.join(f'<w:gridCol w:w="{w}"/>' for w in widths)+'</w:tblGrid>'
        for index,row in enumerate(rows):
            assert len(row)==len(widths)
            is_header = header and index==0
            xml += '<w:tr><w:trPr><w:cantSplit/>'+('<w:tblHeader/>' if is_header else '')+'</w:trPr>'
            for col,(value,width) in enumerate(zip(row,widths)):
                shade = 'E2E8F0' if is_header else ('F8FAFC' if index % 2==0 else 'FFFFFF')
                xml += f'<w:tc><w:tcPr><w:tcW w:w="{width}" w:type="dxa"/><w:shd w:fill="{shade}"/><w:vAlign w:val="top"/></w:tcPr>'
                style = 'TableCode' if col in mono_columns and not is_header else 'TableText'
                xml += p(value,style,is_header)+'</w:tc>'
            xml += '</w:tr>'
        body.append(xml+'</w:tbl>')
        body.append(p('','TableGap'))

    def flush():
        if not current: return
        rows=[]
        for line in current:
            cells=re.split(r'(?<!\\)\|',line)[1:-1]
            rows.append([v.strip().replace(r'\|','|') for v in cells])
        assert all(len(row)==len(rows[0]) for row in rows)
        counts.append(len(rows))
        if rows[0] in [['Categoria','Lexema','Regex exata','Autômato'],['Classe','Lexema','Regex exata','Autômato']]:
            # O caminho completo ocupa a largura da ficha, em vez de 1/4 da página.
            for category,lexeme,pattern,path in rows[1:]:
                cards.append((lexeme,pattern,path))
                body.append(p(lexeme.replace('`','')+' — '+category,'CardTitle'))
                transitions = path.replace('`','').split('; ')
                wrapped_path = '\n'.join('; '.join(transitions[i:i+2]) for i in range(0,len(transitions),2))
                make_table([['Campo','Especificação'],['Regex',pattern],['Autômato',wrapped_path]], [1800,content_width-1800],mono_columns=(1,))
        else:
            if len(rows[0])==2:
                widths=[2800,content_width-2800]
            else:
                widths=[2200,3300,content_width-5500]
            assert len(widths)==len(rows[0])
            make_table(rows,widths)
        current.clear()
    for line in markdown.splitlines():
        if line.startswith('```'):
            flush();code=not code;continue
        if not code and line.startswith('|'):
            if not line.startswith('| ---'): current.append(line)
            continue
        flush()
        if line.startswith('#### '):body.append(p(line[5:],'Heading3'))
        elif line.startswith('### '):body.append(p(line[4:],'Heading2'))
        elif line.startswith('## '):body.append(p(line[3:],'Heading1'))
        elif line.startswith('# '):body.append(p(line[2:],'Title'))
        else:body.append(p(line,'Code' if code else 'Normal'))
    flush()
    assert counts==[len(rows)+1 for _,rows in tables]
    xml=f'<?xml version="1.0" encoding="UTF-8"?><w:document xmlns:w="{ns}" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><w:body>'+''.join(body)+f'<w:sectPr><w:footerReference w:type="default" r:id="footer"/><w:pgSz w:w="{page_width}" w:h="16838"/><w:pgMar w:top="1000" w:bottom="1000" w:left="{margin}" w:right="{margin}" w:header="400" w:footer="400"/></w:sectPr></w:body></w:document>'
    root=ET.fromstring(xml)
    nsmap={'w':ns}
    for tbl in root.findall('.//w:tbl',nsmap):
        widths=[int(c.get('{'+ns+'}w')) for c in tbl.findall('w:tblGrid/w:gridCol',nsmap)]
        assert sum(widths)==content_width
        for row in tbl.findall('w:tr',nsmap):
            assert row.find('w:trPr/w:cantSplit',nsmap) is not None
            assert len(row.findall('w:tc',nsmap))==len(widths)
    assert len(cards)==126
    # Confirmar que as fichas preservaram regex e transições da fonte.
    all_text=''.join(node.text or '' for node in root.findall('.//w:t',nsmap))
    for lexeme,pattern,path in cards:
        assert pattern.replace('`','') in all_text
        for transition in path.replace('`','').split('; '):assert transition in all_text
    styles=f'<w:styles xmlns:w="{ns}"><w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/><w:lang w:val="pt-BR"/></w:rPr></w:rPrDefault><w:pPrDefault><w:pPr><w:widowControl/></w:pPr></w:pPrDefault></w:docDefaults>'
    for name,size,bold in [('Normal',22,False),('Code',19,False),('Title',36,True),('Heading1',30,True),('Heading2',26,True),('Heading3',23,True),('TableText',21,False),('TableCode',19,False),('CardTitle',23,True),('TableGap',6,False)]:
        heading=name.startswith('Heading') or name in ['Title','CardTitle']
        spacing='<w:spacing w:before="'+('220' if heading else '0')+'" w:after="'+('100' if heading else '50')+'" w:line="260" w:lineRule="auto"/>'
        keep='<w:keepNext/>' if heading else ''
        if name=='Heading1':keep+='<w:pageBreakBefore/>'
        styles+=f'<w:style w:type="paragraph" w:styleId="{name}"><w:name w:val="{name}"/><w:pPr>{keep}{spacing}<w:wordWrap/></w:pPr><w:rPr><w:sz w:val="{size}"/>'+('<w:b/>' if bold else '')+('<w:rFonts w:ascii="Consolas" w:hAnsi="Consolas"/>' if name in ['Code','TableCode'] else '')+'</w:rPr></w:style>'
    styles+='</w:styles>'
    files={
        '[Content_Types].xml':'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/><Override PartName="/word/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml"/><Override PartName="/word/footer1.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.footer+xml"/></Types>',
        '_rels/.rels':'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="r1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/></Relationships>',
        'word/_rels/document.xml.rels':'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="styles" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/><Relationship Id="footer" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/footer" Target="footer1.xml"/></Relationships>',
        'word/footer1.xml':f'<w:ftr xmlns:w="{ns}"><w:p><w:pPr><w:jc w:val="center"/></w:pPr><w:r><w:t xml:space="preserve">Dart — Análise léxica • Página </w:t></w:r><w:fldSimple w:instr="PAGE"/></w:p></w:ftr>',
        'word/document.xml':xml, 'word/styles.xml':styles,
    }
    for value in files.values():ET.fromstring(value)
    with ZipFile(ROOT/'TOKENS.docx','w',ZIP_DEFLATED) as z:
        for name,value in files.items():z.writestr(name,value.encode('utf-8'))
    with ZipFile(ROOT/'TOKENS.docx') as z:assert z.testzip() is None


if __name__=='__main__':
    validate()
    markdown=''.join(parts).rstrip()+'\n'
    docx(markdown)
    (ROOT/'TOKENS.md').write_text(markdown,encoding='utf-8')
    print(f'Gerados Markdown e Word: {len(patterns)} classes regulares, 68 palavras, 58 simbolos; validacoes OK.')
