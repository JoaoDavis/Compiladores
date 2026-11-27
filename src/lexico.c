#include "lexico.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const unsigned char *s;
    size_t n, p, linha;
    ResultadoLexico *r;
    int falhou;
} Scanner;

static int em(Scanner *a, size_t p, const char *s) {
    size_t n = strlen(s);
    return p <= a->n && n <= a->n - p && memcmp(a->s + p, s, n) == 0;
}
static int atual(Scanner *a) { return a->p < a->n ? a->s[a->p] : -1; }
static int proximo(Scanner *a) { return a->p + 1 < a->n ? a->s[a->p + 1] : -1; }
static int dig(int c) { return c >= '0' && c <= '9'; }
static int hex(int c) { return dig(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
static int letra(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static int id0(int c) { return letra(c) || c == '_' || c == '$'; }
static int idn(int c) { return id0(c) || dig(c); }
static int esp(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
static void avancar(Scanner *a) {
    int c = atual(a);
    if (c < 0) return;
    ++a->p;
    if (c == '\r') ++a->linha;
    else if (c == '\n' && (a->p < 2 || a->s[a->p - 2] != '\r')) ++a->linha;
}
static int reservar(void **v, size_t *cap, size_t qtd, size_t tam) {
    void *novo;
    size_t c;
    if (qtd < *cap) return 1;
    c = *cap ? *cap * 2 : 32;
    if (c < *cap || c > (size_t)-1 / tam) return 0;
    novo = realloc(*v, c * tam);
    if (!novo) return 0;
    *v = novo; *cap = c;
    return 1;
}
static void token(Scanner *a, const char *tipo, size_t ini, size_t linha) {
    ResultadoLexico *r = a->r;
    if (!reservar((void **)&r->tokens, &r->capacidade_tokens, r->quantidade_tokens, sizeof(Token))) { a->falhou = 1; return; }
    r->tokens[r->quantidade_tokens++] = (Token){tipo, ini, a->p - ini, linha};
}
static void erro(Scanner *a, const char *cod, const char *msg, size_t ini, size_t linha) {
    ResultadoLexico *r = a->r;
    if (!reservar((void **)&r->erros, &r->capacidade_erros, r->quantidade_erros, sizeof(ErroLexico))) { a->falhou = 1; return; }
    r->erros[r->quantidade_erros++] = (ErroLexico){cod, msg, ini, a->p - ini, linha};
}
static int palavra(Scanner *a, size_t ini, const char *w) {
    return a->p - ini == strlen(w) && memcmp(a->s + ini, w, a->p - ini) == 0;
}
static const char *tipo_palavra(Scanner *a, size_t ini) {
    static const char *const palavras[] = {
        "assert","break","case","catch","class","const","continue","default","do","else","enum","extends","final","finally","for","if","in","is","new","rethrow","return","super","switch","this","throw","try","var","void","with","while",
        "await","yield","abstract","as","covariant","deferred","dynamic","export","extension","external","factory","Function","get","implements","import","interface","late","library","mixin","operator","part","required","set","static","type","typedef","async","base","hide","of","on","sealed","show","sync","when"
    };
    size_t i;
    if (palavra(a, ini, "true") || palavra(a, ini, "false")) return "BOOLEANO";
    if (palavra(a, ini, "null")) return "NULO";
    for (i = 0; i < sizeof(palavras)/sizeof(palavras[0]); ++i)
        if (palavra(a, ini, palavras[i])) return "PALAVRA_RESERVADA";
    return "IDENTIFICADOR";
}
static void digitos(Scanner *a, int hexadecimal) {
    while (hexadecimal ? hex(atual(a)) : dig(atual(a))) avancar(a);
    while (atual(a) == '_') {
        while (atual(a) == '_') avancar(a);
        if (!(hexadecimal ? hex(atual(a)) : dig(atual(a)))) break;
        while (hexadecimal ? hex(atual(a)) : dig(atual(a))) avancar(a);
    }
}
static int ultimo_digito(Scanner *a, int hexadecimal) {
    return a->p && (hexadecimal ? hex(a->s[a->p-1]) : dig(a->s[a->p-1]));
}
static void numero(Scanner *a) {
    size_t ini = a->p, linha = a->linha;
    const char *tipo = "INTEIRO_DECIMAL";
    int invalido = 0;
    if (atual(a) == '0' && (proximo(a) == 'x' || proximo(a) == 'X')) {
        avancar(a); avancar(a);
        if (!hex(atual(a))) invalido = 1;
        else { digitos(a, 1); if (!ultimo_digito(a, 1)) invalido = 1; }
        tipo = "INTEIRO_HEXADECIMAL";
        if (idn(atual(a))) invalido = 1;
    } else {
        int com_ponto = atual(a) == '.';
        if (com_ponto) { avancar(a); tipo = "REAL"; }
        digitos(a, 0);
        if (!ultimo_digito(a, 0)) invalido = 1;
        if (!com_ponto && atual(a) == '.' && dig(proximo(a))) {
            avancar(a);
            digitos(a, 0);
            tipo = "REAL";
            if (!ultimo_digito(a, 0)) invalido = 1;
        }
        if (atual(a) == 'e' || atual(a) == 'E') {
            avancar(a); if (atual(a) == '+' || atual(a) == '-') avancar(a);
            if (!dig(atual(a))) invalido = 1;
            else { digitos(a, 0); if (!ultimo_digito(a, 0)) invalido = 1; }
            tipo = "REAL";
        }
    }
    if (invalido) {
        while (idn(atual(a))) avancar(a);
        erro(a, "NUMERO_INVALIDO", "Numero malformado", ini, linha);
    } else token(a, tipo, ini, linha);
}
static int escape(Scanner *a, int multi) {
    int c, i, qtd = 0;
    avancar(a); c = atual(a);
    if (c < 0 || (!multi && (c == '\r' || c == '\n'))) return 0;
    if (c == 'x' || c == 'u') {
        int unicode = c == 'u'; avancar(a);
        if (unicode && atual(a) == '{') {
            avancar(a);
            while (qtd < 6 && hex(atual(a))) {
                ++qtd;
                avancar(a);
            }
            if (!qtd || atual(a) != '}') return 0;
            avancar(a); return 1;
        }
        for (i = 0; i < (unicode ? 4 : 2); ++i) {
            if (!hex(atual(a))) return 0;
            avancar(a);
        }
        return 1;
    }
    avancar(a); return 1;
}

static void elemento(Scanner *a);
static int utf8(Scanner *a);
static int expressao_interpolada(Scanner *a) {
    size_t profundidade = 0;
    while (a->p < a->n && !a->falhou) {
        if (atual(a) == '}' && profundidade == 0) return 1;
        if (atual(a) == '{') { size_t i=a->p,l=a->linha; avancar(a); token(a,"DELIMITADOR",i,l); ++profundidade; continue; }
        if (atual(a) == '}' && profundidade) { size_t i=a->p,l=a->linha; avancar(a); token(a,"DELIMITADOR",i,l); --profundidade; continue; }
        elemento(a);
    }
    return 0;
}

static int segunda_string_fecha_antes(Scanner s, size_t texto, size_t limite, int aspas) {
    s.p=texto;
    while (s.p<limite && atual(&s)!='\r' && atual(&s)!='\n') {
        if (atual(&s)==aspas) return 1;
        if (atual(&s)=='\\') {
            if (!escape(&s,0)) break;
        } else avancar(&s);
    }
    return 0;
}

static void string(Scanner *a, int bruta) {
    size_t ini=a->p, linha=a->linha, texto, texto_linha;
    size_t primeiro_token=a->r->quantidade_tokens, primeiro_erro=a->r->quantidade_erros;
    size_t erro_inicio=ini, erro_linha=linha, erros_antes_da_expressao=0;
    size_t primeira_interpolacao=a->n;
    int aspas, multi, interpolada=0;
    enum { SEM_DEFEITO, SEM_ASPAS_FINAIS, ESCAPE_MALFORMADO,
           UTF8_MALFORMADO, SEM_CHAVE_FINAL } defeito=SEM_DEFEITO;
    const char *tipo;
    if (bruta) avancar(a);
    aspas=atual(a); multi = a->p+2<a->n && a->s[a->p+1]==aspas && a->s[a->p+2]==aspas;
    avancar(a); if (multi) { avancar(a); avancar(a); }
    texto=a->p; texto_linha=a->linha;
    for (;;) {
        if (a->p==a->n || (!multi && (atual(a)=='\r'||atual(a)=='\n'))) {
            defeito=SEM_ASPAS_FINAIS; break;
        }
        if (atual(a)==aspas && (!multi || (a->p+2<a->n && a->s[a->p+1]==aspas && a->s[a->p+2]==aspas))) {
            size_t fim=a->p, fim_linha=a->linha;
            if (interpolada && fim>texto) token(a,"STRING_INTERPOLADA_TEXTO",texto,texto_linha);
            avancar(a); if (multi) { avancar(a); avancar(a); }
            if (interpolada) token(a,"STRING_INTERPOLADA_FECHAMENTO",fim,fim_linha);
            else {
                if (bruta) tipo=multi ? (aspas=='\'' ? "STRING_BRUTA_MULTILINHA_SIMPLES":"STRING_BRUTA_MULTILINHA_DUPLA") : (aspas=='\'' ? "STRING_BRUTA_SIMPLES":"STRING_BRUTA_DUPLA");
                else tipo=multi ? (aspas=='\'' ? "STRING_MULTILINHA_SIMPLES":"STRING_MULTILINHA_DUPLA") : (aspas=='\'' ? "STRING_SIMPLES":"STRING_DUPLA");
                token(a,tipo,ini,linha);
            }
            return;
        }
        if (!bruta && atual(a)=='\\') {
            if (!escape(a,multi)) { defeito=ESCAPE_MALFORMADO; break; }
            continue;
        }
        if (!bruta && em(a,a->p,"${")) {
            size_t marca=a->p, ml=a->linha;
            if (!interpolada) {
                primeira_interpolacao=marca;
                a->p=texto; token(a,"STRING_INTERPOLADA_ABERTURA",ini,linha); a->p=marca;
                interpolada=1;
            }
            if (marca>texto) token(a,"STRING_INTERPOLADA_TEXTO",texto,texto_linha);
            avancar(a); avancar(a); token(a,"INTERPOLACAO_INICIO",marca,ml);
            erros_antes_da_expressao=a->r->quantidade_erros;
            if (!expressao_interpolada(a)) {
                defeito=SEM_CHAVE_FINAL; erro_inicio=marca; erro_linha=ml;
                break;
            }
            marca=a->p; ml=a->linha; avancar(a); token(a,"INTERPOLACAO_FIM",marca,ml);
            texto=a->p; texto_linha=a->linha; continue;
        }
        if (!bruta && atual(a)=='$') {
            size_t marca=a->p, ml=a->linha;
            avancar(a);
            if (id0(atual(a)) && atual(a)!='$') {
                do { avancar(a); } while (idn(atual(a)) && atual(a)!='$');
            } else {
                erro(a,"INTERPOLACAO_INVALIDA","Cifrao sem identificador ou expressao",marca,ml);
            }
            continue;
        }
        if (atual(a)>=0x80 && !utf8(a)) { defeito=UTF8_MALFORMADO; break; }
        avancar(a);
    }
    if (multi && (defeito==SEM_ASPAS_FINAIS || defeito==SEM_CHAVE_FINAL) &&
        segunda_string_fecha_antes(*a, ini+bruta+3, primeira_interpolacao, aspas)) {
        /* Sem fechamento triplo, as primeiras duas aspas formam uma string vazia. */
        a->p=ini+bruta+2; a->linha=linha;
        a->r->quantidade_tokens=primeiro_token;
        a->r->quantidade_erros=primeiro_erro;
        if (bruta) tipo=aspas=='\'' ? "STRING_BRUTA_SIMPLES":"STRING_BRUTA_DUPLA";
        else tipo=aspas=='\'' ? "STRING_SIMPLES":"STRING_DUPLA";
        token(a,tipo,ini,linha);
        return;
    }
    if (defeito==ESCAPE_MALFORMADO || defeito==UTF8_MALFORMADO) {
        while (a->p<a->n && (multi || (atual(a)!='\r' && atual(a)!='\n'))) {
            if (atual(a)==aspas && (!multi || (a->p+2<a->n && a->s[a->p+1]==aspas && a->s[a->p+2]==aspas))) {
                avancar(a); if (multi) { avancar(a); avancar(a); } break;
            }
            avancar(a);
        }
        if (defeito==ESCAPE_MALFORMADO) erro(a,"ESCAPE_INVALIDO","Escape invalido",ini,linha);
        else erro(a,"CARACTERE_INVALIDO","UTF-8 invalido na string",ini,linha);
    } else {
        if (defeito==SEM_CHAVE_FINAL && !multi && a->linha != erro_linha) {
            /* A busca pela chave pode ter lido codigo alem da string incompleta. */
            a->p=erro_inicio; a->linha=erro_linha;
            while (a->p<a->n && atual(a)!='\r' && atual(a)!='\n') avancar(a);
            a->r->quantidade_erros=erros_antes_da_expressao;
        }
        if (defeito==SEM_CHAVE_FINAL)
            erro(a,"INTERPOLACAO_NAO_TERMINADA","Interpolacao nao terminada",erro_inicio,erro_linha);
        else erro(a,"STRING_NAO_TERMINADA","String nao terminada",ini,linha);
    }
    a->r->quantidade_tokens=primeiro_token;
    token(a,"STRING_INCOMPLETA",ini,linha);
}

static int utf8(Scanner *a) {
    unsigned c=a->s[a->p], d, k, i;
    if (c<0x80) return 1;
    if (c>=0xc2 && c<=0xdf) k=2;
    else if (c>=0xe0 && c<=0xef) k=3;
    else if (c>=0xf0 && c<=0xf4) k=4;
    else return 0;
    if (k>a->n-a->p) return 0;
    for (i=1;i<k;++i) if ((a->s[a->p+i]&0xc0)!=0x80) return 0;
    d=a->s[a->p+1];
    if ((c==0xe0 && d<0xa0)||(c==0xed && d>=0xa0)||(c==0xf0 && d<0x90)||(c==0xf4 && d>=0x90)) return 0;
    return (int)k;
}
static void elemento(Scanner *a) {
    static const char *const ops[]={">>>=","...?","<<=",">>=","?" "?=","~/=","?..",">>>","...","++","--","==","!=","<=",">=","&&","||","<<",">>","+=","-=","*=","/=","%=","&=","|=","^=","?" "?","?.","..","~/","=>",NULL};
    size_t ini=a->p, linha=a->linha, i;
    int c=atual(a);
    if (esp(c)) { avancar(a); return; }
    if (em(a,ini,"//")) { while (atual(a)>=0 && atual(a)!='\r' && atual(a)!='\n') avancar(a); return; }
    if (em(a,ini,"/*")) {
        size_t profundidade=1;
        avancar(a); avancar(a);
        while (a->p<a->n && profundidade) {
            if (em(a,a->p,"/*")) { avancar(a); avancar(a); ++profundidade; }
            else if (em(a,a->p,"*/")) { avancar(a); avancar(a); --profundidade; }
            else avancar(a);
        }
        if (profundidade) erro(a,"COMENTARIO_NAO_TERMINADO","Comentario nao terminado",ini,linha);
        return;
    }
    if (c=='r' && (proximo(a)=='\'' || proximo(a)=='"')) { string(a,1); return; }
    if (c=='\'' || c=='"') { string(a,0); return; }
    if (id0(c)) { do { avancar(a); } while (idn(atual(a))); token(a,tipo_palavra(a,ini),ini,linha); return; }
    if (dig(c) || (c=='.' && dig(proximo(a)))) { numero(a); return; }
    for (i=0;ops[i];++i) if (em(a,ini,ops[i])) {
        size_t j, n=strlen(ops[i]);
        for (j=0;j<n;++j) avancar(a);
        token(a,strcmp(ops[i],"=>")==0 ? "OUTROS_SIMBOLOS":"OPERADOR",ini,linha);
        return;
    }
    if (strchr("()[]{},;",c>0?c:0) && c>0) { avancar(a); token(a,"DELIMITADOR",ini,linha); return; }
    if (c=='@'||c=='#') { avancar(a); token(a,"OUTROS_SIMBOLOS",ini,linha); return; }
    if (c>0 && strchr("+-*/%<>=!~&|^?:.",c)) { avancar(a); token(a,"OPERADOR",ini,linha); return; }
    if (c>=0x80) { int n=utf8(a), j; if (n>1) for(j=0;j<n;++j) avancar(a); else avancar(a); }
    else avancar(a);
    erro(a,"CARACTERE_INVALIDO","Caractere nao reconhecido",ini,linha);
}
static int tag_de_script(Scanner *a) {
    size_t ini = a->p, linha = a->linha;
    if (!em(a, ini, "#!")) return 0;
    while (a->p < a->n && atual(a) != '\r' && atual(a) != '\n') avancar(a);
    if (a->p == a->n) {
        a->p = ini;
        return 0;
    }
    avancar(a);
    if (a->s[a->p - 1] == '\r' && atual(a) == '\n') avancar(a);
    token(a, "SCRIPT_TAG", ini, linha);
    return 1;
}

int analisar_lexico(const unsigned char *entrada, size_t tamanho, ResultadoLexico *resultado) {
    Scanner a={entrada,tamanho,0,1,resultado,0};
    size_t tokens_preambulo;
    memset(resultado,0,sizeof(*resultado));
    tokens_preambulo = 0;
    while (a.p<a.n && !a.falhou) {
        if (!resultado->quantidade_tokens && !resultado->quantidade_erros &&
            em(&a, a.p, "\xef\xbb\xbf")) {
            size_t inicio = a.p, linha = a.linha;
            avancar(&a);
            avancar(&a);
            avancar(&a);
            token(&a, "BOM", inicio, linha);
            tokens_preambulo = 1;
            continue;
        }
        if (resultado->quantidade_tokens == tokens_preambulo &&
            !resultado->quantidade_erros && tag_de_script(&a)) continue;
        elemento(&a);
    }
    if (!a.falhou) token(&a,"EOF",a.p,a.linha);
    if (a.falhou) { liberar_resultado_lexico(resultado); return 0; }
    return 1;
}
void liberar_resultado_lexico(ResultadoLexico *r) {
    free(r->tokens); free(r->erros); memset(r,0,sizeof(*r));
}
void imprimir_lexema(const unsigned char *s, size_t n) {
    size_t i;
    for (i=0;i<n;++i) {
        unsigned c=s[i];
        if (c=='\\') fputs("\\\\",stdout);
        else if (c=='\r') fputs("\\r",stdout);
        else if (c=='\n') fputs("\\n",stdout);
        else if (c=='\t') fputs("\\t",stdout);
        else if (c<32 || c==127) printf("\\x%02X",c);
        else if (c>=128) {
            Scanner v={s,n,i,1,NULL,0};
            int k=utf8(&v), j;
            if (k<=1) printf("\\x%02X",c);
            else { for (j=0;j<k;++j) putchar(s[i+j]); i+=(size_t)k-1; }
        } else putchar((int)c);
    }
}
static void imprimir_linha(size_t linha) {
    char digitos[3*sizeof(size_t)+1];
    size_t n=0;
    do { digitos[n++]=(char)('0'+linha%10); linha/=10; } while (linha);
    while (n) putchar(digitos[--n]);
}
void imprimir_resultado_lexico(const unsigned char *entrada, const ResultadoLexico *r) {
    size_t i;
    puts("Linha | Tipo | Lexema");
    for (i=0;i<r->quantidade_tokens;++i) {
        const Token *t=&r->tokens[i];
        imprimir_linha(t->linha); printf(" | %s | ",t->tipo);
        if (t->tamanho) imprimir_lexema(entrada+t->inicio,t->tamanho);
        putchar('\n');
    }
    puts("\nLinha | Codigo | Lexema | Mensagem");
    if (!r->quantidade_erros) puts("Nenhum erro léxico");
    for (i=0;i<r->quantidade_erros;++i) {
        const ErroLexico *e=&r->erros[i];
        imprimir_linha(e->linha); printf(" | %s | ",e->codigo);
        if (e->tamanho) imprimir_lexema(entrada+e->inicio,e->tamanho);
        printf(" | %s\n",e->mensagem);
    }
}
