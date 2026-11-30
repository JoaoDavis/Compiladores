#include "sintatico.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

typedef struct {
    size_t limite_guarda;
    size_t separadores;
    unsigned condicionais;
    unsigned profundidade;
    int contexto_async;
    int resultado;
} DecisaoCondicional;

typedef struct {
    const unsigned char *entrada;
    size_t tamanho;
    const ResultadoLexico *lexico;
    ResultadoSintatico *resultado;
    size_t posicao;
    unsigned gt_pendente;
    int igual_pendente;
    Token gt_virtual;
    unsigned profundidade;
    int tipo_em_expressao;
    unsigned profundidade_tipo;
    int sem_cascata;
    unsigned condicionais_sem_dois_pontos;
    size_t ultimo_dois_pontos;
    unsigned profundidade_sonda_condicional;
    DecisaoCondicional *cache_condicionais;
    DecisaoCondicional **cache_condicionais_compartilhado;
    int super_unario;
    int contexto_async;
    size_t seta_limite;
    int em_inicializador;
    size_t *cache_guardas;
    size_t **cache_guardas_compartilhado;
    jmp_buf falha_alocacao;
    NoSintatico **alocados;
    size_t quantidade_alocados, capacidade_alocados;
} Parser;

static const Token *atual(const Parser *p) {
    return p->gt_pendente || p->igual_pendente ?
           &p->gt_virtual : &p->lexico->tokens[p->posicao];
}

static int igual_token(const Parser *p, const Token *t, const char *s) {
    size_t n = strlen(s);
    return t->tamanho == n && t->inicio <= p->tamanho &&
           n <= p->tamanho - t->inicio &&
           memcmp(p->entrada + t->inicio, s, n) == 0;
}

static int aceita(const Parser *p, const char *s) {
    return igual_token(p, atual(p), s);
}

static int proximo(const Parser *p, const char *s) {
    if (p->gt_pendente || p->igual_pendente ||
        p->posicao + 1 >= p->lexico->quantidade_tokens) return 0;
    return igual_token(p, &p->lexico->tokens[p->posicao + 1], s);
}

static int fim(const Parser *p) {
    return strcmp(atual(p)->tipo, "EOF") == 0;
}

static int nome(const Parser *p) {
    const Token *t = atual(p);
    static const char *const fixas[] = {
        "assert", "break", "case", "catch", "class", "const", "continue",
        "default", "do", "else", "enum", "extends", "final", "finally",
        "for", "if", "in", "is", "new", "rethrow", "return", "super",
        "switch", "this", "throw", "try", "var", "void", "while", "with", NULL
    };
    size_t i;
    if (aceita(p, "await") || aceita(p, "yield")) return !p->contexto_async;
    if (strcmp(t->tipo, "IDENTIFICADOR") == 0) return 1;
    if (strcmp(t->tipo, "PALAVRA_RESERVADA") != 0) return 0;
    for (i = 0; fixas[i]; ++i)
        if (aceita(p, fixas[i])) return 0;
    return 1;
}

static const Token *consumir(Parser *p) {
    const Token *t = atual(p);
    if (p->gt_pendente) {
        --p->gt_pendente;
        if (p->gt_pendente || p->igual_pendente) {
            ++p->gt_virtual.inicio;
            if (!p->gt_pendente) p->gt_virtual.tipo = "OPERADOR";
        } else ++p->posicao;
    } else if (p->igual_pendente) {
        p->igual_pendente = 0;
        ++p->posicao;
    } else if (!fim(p)) ++p->posicao;
    return t;
}

static int tomar(Parser *p, const char *s) {
    if (!aceita(p, s)) return 0;
    consumir(p);
    return 1;
}

static void liberar_no(NoSintatico *no) {
    size_t i;
    if (!no) return;
    for (i = 0; i < no->quantidade_filhos; ++i) liberar_no(no->filhos[i]);
    free(no->filhos);
    free(no);
}

static void liberar_rastreado(Parser *p, NoSintatico *no) {
    size_t i;
    if (!no) return;
    for (i = 0; i < no->quantidade_filhos; ++i)
        liberar_rastreado(p, no->filhos[i]);
    for (i = 0; i < p->quantidade_alocados; ++i)
        if (p->alocados[i] == no) { p->alocados[i] = NULL; break; }
    free(no->filhos);
    free(no);
}

static NoSintatico *novo(Parser *p, TipoNoSintatico tipo) {
    const Token *t = atual(p);
    NoSintatico *no = calloc(1, sizeof(*no));
    if (!no) longjmp(p->falha_alocacao, 1);
    if (p->quantidade_alocados == p->capacidade_alocados) {
        size_t capacidade = p->capacidade_alocados ?
            p->capacidade_alocados * 2 : 32;
        NoSintatico **v;
        if (capacidade < p->capacidade_alocados ||
            capacidade > (size_t)-1 / sizeof(*v)) {
            free(no);
            longjmp(p->falha_alocacao, 1);
        }
        v = realloc(p->alocados, capacidade * sizeof(*v));
        if (!v) { free(no); longjmp(p->falha_alocacao, 1); }
        p->alocados = v;
        p->capacidade_alocados = capacidade;
    }
    p->alocados[p->quantidade_alocados++] = no;
    no->tipo = tipo;
    no->inicio = t->inicio;
    no->fim = t->inicio;
    no->linha = t->linha;
    return no;
}

static size_t pos_fim(const Parser *p) {
    if (p->gt_pendente || p->igual_pendente) return p->gt_virtual.inicio;
    if (p->posicao) {
        const Token *t = &p->lexico->tokens[p->posicao - 1];
        return t->inicio + t->tamanho;
    }
    return 0;
}

static void encerrar(Parser *p, NoSintatico *no) {
    if (no) {
        size_t fim_no = pos_fim(p);
        no->fim = fim_no < no->inicio ? no->inicio : fim_no;
        if (no->recuperado && no->quantidade_filhos) {
            const NoSintatico *ultimo = no->filhos[no->quantidade_filhos - 1];
            if (ultimo->fim > no->fim) no->fim = ultimo->fim;
        }
    }
}

static void marcar_operador(Parser *p, NoSintatico *no) {
    const Token *t = atual(p);
    no->operador_inicio = t->inicio;
    no->operador_fim = t->inicio + t->tamanho;
}

static void filho(Parser *p, NoSintatico *pai, NoSintatico *crianca) {
    NoSintatico **v;
    if (!crianca) return;
    if (!pai) longjmp(p->falha_alocacao, 1);
    if (pai->quantidade_filhos >= (size_t)-1 / sizeof(*v)) {
        longjmp(p->falha_alocacao, 1);
    }
    v = realloc(pai->filhos, (pai->quantidade_filhos + 1) * sizeof(*v));
    if (!v) longjmp(p->falha_alocacao, 1);
    pai->filhos = v;
    pai->filhos[pai->quantidade_filhos++] = crianca;
    if (crianca->recuperado) pai->recuperado = 1;
}

static void erro_em(Parser *p, const Token *t,
                    const char *esperado, const char *mensagem) {
    ErroSintatico *v;
    ResultadoSintatico *r = p->resultado;
    if (r->quantidade_erros >= (size_t)-1 / sizeof(*v)) {
        longjmp(p->falha_alocacao, 1);
    }
    v = realloc(r->erros, (r->quantidade_erros + 1) * sizeof(*v));
    if (!v) longjmp(p->falha_alocacao, 1);
    r->erros = v;
    r->erros[r->quantidade_erros++] =
        (ErroSintatico){t->inicio, t->tamanho, t->linha, esperado, mensagem};
    r->valido = 0;
}

static void erro(Parser *p, const char *esperado, const char *mensagem) {
    erro_em(p, atual(p), esperado, mensagem);
}

static int exigir(Parser *p, const char *s, NoSintatico *no) {
    if (tomar(p, s)) return 1;
    erro(p, s, "Token esperado ausente");
    if (no) no->recuperado = 1;
    return 0;
}

static NoSintatico *folha(Parser *p, TipoNoSintatico tipo) {
    NoSintatico *no = novo(p, tipo);
    if (!fim(p)) consumir(p);
    encerrar(p, no);
    return no;
}

static int entrar(Parser *p) {
    if (++p->profundidade <= 512) return 1;
    --p->profundidade;
    erro(p, "estrutura menos aninhada", "Limite de aninhamento excedido");
    return 0;
}

static NoSintatico *expressao(Parser *p, int min_prec);
static NoSintatico *expressao_delimitada(Parser *p, unsigned dois_pontos_reservados) {
    int anterior = p->sem_cascata;
    unsigned condicionais = p->condicionais_sem_dois_pontos;
    NoSintatico *no;
    p->sem_cascata = 0;
    p->condicionais_sem_dois_pontos = dois_pontos_reservados;
    no = expressao(p, 1);
    p->sem_cascata = anterior;
    p->condicionais_sem_dois_pontos = condicionais;
    return no;
}

static NoSintatico *expressao_embutida(Parser *p) {
    return expressao_delimitada(p, 0);
}
static NoSintatico *tipo(Parser *p);
static NoSintatico *anotacao(Parser *p);
static int precedencia(Parser *p);
static int operador_maior(const Parser *p, unsigned *tokens);
static void consumir_operador(Parser *p, NoSintatico *no);
typedef enum { PADRAO_EXTERNO, PADRAO_ANINHADO, PADRAO_COM_GUARDA } ContextoPadrao;

static NoSintatico *padrao(Parser *p);
static NoSintatico *padrao_com_precedencia(Parser *p, int minimo, ContextoPadrao contexto);
static NoSintatico *padrao_primario(Parser *p, ContextoPadrao contexto);
static int inicia_padrao_objeto(Parser *p, size_t *abertura);
static NoSintatico *parametros(Parser *p);
static int possivel_tipo(Parser *p);
static size_t nome_apos_tipo(Parser *p, int admite_caudas);
static int inicia_funcao_generica(Parser *p, int permite_seta, int exige_corpo);
static int sondar_parametros_inicializador(Parser *p);
static int argumentos_tipo_em_seletor(Parser *p, int exige_chamada);
static int argumentos_tipo_em_padrao(Parser *p);
static NoSintatico *comando(Parser *p);
static NoSintatico *bloco(Parser *p);
typedef enum {
    UNIDADE_BIBLIOTECA, UNIDADE_PARTE, UNIDADE_IMPORTACAO_EXPORTACAO,
    UNIDADE_DIRETIVA_PARTE, UNIDADE_DECLARACAO
} ItemUnidade;

static NoSintatico *declaracao(Parser *p, const Token *dono, ItemUnidade *item);
static NoSintatico *cabecalho_for(Parser *p, NoSintatico *no);
static size_t limite_guarda_switch(Parser *p);
static void recuperar_caso_expressao(Parser *p);

static NoSintatico *guarda(Parser *p, int em_switch_expressao) {
    size_t limite_anterior = p->seta_limite;
    NoSintatico *no = novo(p, NO_GUARDA);
    marcar_operador(p, no);
    consumir(p);
    if (em_switch_expressao) p->seta_limite = limite_guarda_switch(p);
    filho(p, no, expressao_embutida(p));
    p->seta_limite = limite_anterior;
    encerrar(p, no);
    return no;
}

static void ler_padrao_com_guarda(Parser *p, NoSintatico *no, int em_switch_expressao) {
    filho(p, no, padrao_com_precedencia(p, 1, PADRAO_COM_GUARDA));
    if (aceita(p, "when")) filho(p, no, guarda(p, em_switch_expressao));
}

static size_t depois_dos_parenteses(Parser *p) {
    size_t i;
    unsigned nivel = 0;
    if (!aceita(p, "(")) return 0;
    for (i = p->posicao; i < p->lexico->quantidade_tokens; ++i) {
        const Token *t = &p->lexico->tokens[i];
        if (igual_token(p, t, "(")) ++nivel;
        else if (igual_token(p, t, ")") && --nivel == 0) return i + 1;
    }
    return 0;
}

static int fecha_parenteses_seguido_de_corpo(Parser *p, int permite_seta) {
    size_t corpo = depois_dos_parenteses(p);
    const Token *t;
    if (!corpo || corpo == p->seta_limite || corpo >= p->lexico->quantidade_tokens)
        return 0;
    t = &p->lexico->tokens[corpo];
    if (!permite_seta &&
        (igual_token(p, t, "=>") ||
         (igual_token(p, t, "async") && corpo + 1 < p->lexico->quantidade_tokens &&
          igual_token(p, &p->lexico->tokens[corpo + 1], "=>")))) return 0;
    return (igual_token(p, t, "=>") || igual_token(p, t, "{") ||
            igual_token(p, t, "async") || igual_token(p, t, "sync")) &&
           (!p->em_inicializador || sondar_parametros_inicializador(p));
}

static int parece_tipo_registro(Parser *p) {
    size_t i;
    unsigned nivel = 0;
    if (!aceita(p, "(")) return 0;
    for (i = p->posicao; i < p->lexico->quantidade_tokens; ++i) {
        const Token *t = &p->lexico->tokens[i];
        if (igual_token(p, t, "(")) ++nivel;
        else if (igual_token(p, t, ")") && --nivel == 0) {
            Parser q = *p;
            if (i + 1 < p->lexico->quantidade_tokens &&
                igual_token(p, &p->lexico->tokens[i + 1], "?")) ++i;
            q.posicao = i + 1;
            return q.posicao < p->lexico->quantidade_tokens &&
                   (strcmp(atual(&q)->tipo, "IDENTIFICADOR") == 0 ||
                    aceita(&q, "Function") || (nome(&q) && proximo(&q, "in")));
        }
    }
    return 0;
}

/* O lexer junta fechamentos de genericos em >> ou >>>. Em contexto de tipo
   cada caractere > e consumido separadamente, com o offset original. */
static int fechar_generico(Parser *p, NoSintatico *no) {
    const Token *t = atual(p);
    unsigned n = 0;
    if (p->gt_pendente) { consumir(p); return 1; }
    while (n < t->tamanho && p->entrada[t->inicio + n] == '>') ++n;
    if (!n) return exigir(p, ">", no);
    if (n == t->tamanho || (n + 1 == t->tamanho &&
                            p->entrada[t->inicio + n] == '=')) {
        int tem_igual = n < t->tamanho;
        if (n == 1) consumir(p);
        else {
            p->gt_pendente = n - 1;
            p->igual_pendente = tem_igual;
            p->gt_virtual = (Token){"OPERADOR", t->inicio + 1, 1, t->linha};
        }
        if (n == 1 && tem_igual) {
            --p->posicao;
            p->igual_pendente = 1;
            p->gt_virtual = (Token){"OPERADOR", t->inicio + 1, 1, t->linha};
        }
        return 1;
    }
    return exigir(p, ">", no);
}

static int identificador_de_tipo(const Parser *p, const Token *t) {
    if (igual_token(p, t, "await") || igual_token(p, t, "yield"))
        return !p->contexto_async;
    /* O lexer entrega augment como IDENTIFICADOR; Dart o trata como built-in. */
    if (igual_token(p, t, "augment")) return 0;
    return strcmp(t->tipo, "IDENTIFICADOR") == 0 ||
           igual_token(p, t, "dynamic") || igual_token(p, t, "type") ||
           igual_token(p, t, "async") || igual_token(p, t, "sync") ||
           igual_token(p, t, "base") || igual_token(p, t, "sealed") ||
           igual_token(p, t, "when") || igual_token(p, t, "on") ||
           igual_token(p, t, "show") || igual_token(p, t, "hide") ||
           igual_token(p, t, "of");
}

static int inicia_nome_tipo(Parser *p) {
    return identificador_de_tipo(p, atual(p)) ||
           aceita(p, "void") || aceita(p, "Function");
}

static NoSintatico *lista_tipos_com_limites(Parser *p, const char *abertura,
                                          const char *fechamento, int parametros) {
    NoSintatico *no = novo(p, NO_TIPO);
    int espera_tipo = 1;
    exigir(p, abertura, no);
    while (!fim(p) && !aceita(p, fechamento) && !p->gt_pendente &&
           !(strcmp(fechamento, ">") == 0 && atual(p)->tamanho &&
             p->entrada[atual(p)->inicio] == '>')) {
        size_t antes = p->posicao;
        if (parametros) {
            const Token *nome_tipo;
            NoSintatico *parametro;
            int identificador;
            while (aceita(p, "@")) filho(p, no, anotacao(p));
            nome_tipo = atual(p);
            identificador = identificador_de_tipo(p, nome_tipo);
            if (!identificador) erro(p, "identificador de tipo", "Parametro de tipo invalido");
            parametro = tipo(p);
            if (!identificador) parametro->recuperado = 1;
            else if (parametro->fim != nome_tipo->inicio + nome_tipo->tamanho) {
                erro(p, "identificador de tipo", "Parametro de tipo invalido");
                parametro->recuperado = 1;
            }
            filho(p, no, parametro);
        } else filho(p, no, tipo(p));
        espera_tipo = 0;
        if (tomar(p, "extends")) {
            if (!parametros) {
                erro(p, "argumento de tipo", "Limite nao permitido em argumento de tipo");
                no->recuperado = 1;
            }
            if (aceita(p, "void") && !proximo(p, "Function")) {
                erro(p, "tipo diferente de void", "Limite invalido no parametro de tipo");
                no->recuperado = 1;
            }
            filho(p, no, tipo(p));
        }
        if (!tomar(p, ",")) break;
        espera_tipo = 1;
        if (p->posicao == antes) break;
    }
    if (espera_tipo) {
        erro(p, "tipo", "Tipo esperado na lista");
        no->recuperado = 1;
    }
    if (strcmp(fechamento, ">") == 0) fechar_generico(p, no);
    else exigir(p, fechamento, no);
    encerrar(p, no);
    return no;
}

static NoSintatico *lista_tipos(Parser *p, const char *abertura, const char *fechamento) {
    return lista_tipos_com_limites(p, abertura, fechamento, 1);
}

static int interrogacao_de_tipo(Parser *p) {
    Parser seguinte = *p;
    int prec;
    if (!aceita(p, "?")) return 0;
    if (!p->tipo_em_expressao || p->profundidade_tipo > 1) return 1;
    consumir(&seguinte);
    if (aceita(&seguinte, "<") && argumentos_tipo_em_padrao(&seguinte)) return 0;
    prec = precedencia(&seguinte);
    return aceita(&seguinte, "Function") ||
           fim(&seguinte) || aceita(&seguinte, ")") || aceita(&seguinte, ";") ||
           aceita(&seguinte, "?") || aceita(&seguinte, ",") || aceita(&seguinte, ":") ||
           aceita(&seguinte, "=>") ||
           aceita(&seguinte, "]") || aceita(&seguinte, "}") ||
           aceita(&seguinte, "..") || aceita(&seguinte, "?..") ||
           (prec > 0 && prec <= 8);
}

static NoSintatico *campo_de_tipo(Parser *p, int nomeado, int tipo_funcao) {
    NoSintatico *campo = novo(p, NO_PARAMETRO);
    while (aceita(p, "@")) filho(p, campo, anotacao(p));
    if (nomeado && tipo_funcao) tomar(p, "required");
    filho(p, campo, tipo(p));
    if (nome(p)) filho(p, campo, folha(p, NO_NOME));
    else if (nomeado) exigir(p, "nome", campo);
    encerrar(p, campo);
    return campo;
}

static int inicia_funcao_apos_tipo_incompleto(Parser *p) {
    Parser q = *p;
    if (!aceita(p, "void") || proximo(p, "Function") || !p->posicao ||
        atual(p)->linha <= p->lexico->tokens[p->posicao - 1].linha) return 0;
    consumir(&q);
    return nome(&q) && (proximo(&q, "(") || proximo(&q, "<"));
}

/* Registros e assinaturas compartilham campos tipados e um grupo final.
   So assinaturas admitem um grupo de posicionais opcionais. */
static void campos_de_tipo(Parser *p, NoSintatico *no, int tipo_funcao) {
    while (!fim(p) && !aceita(p, ")") && !inicia_funcao_apos_tipo_incompleto(p)) {
        int nomeados = aceita(p, "{");
        if (nomeados || (tipo_funcao && aceita(p, "["))) {
            const char *fecha = nomeados ? "}" : "]";
            NoSintatico *grupo = novo(p, NO_PARAMETRO);
            consumir(p);
            if (aceita(p, fecha)) {
                erro(p, "tipo", "Grupo de tipos vazio");
                grupo->recuperado = 1;
            }
            while (!fim(p) && !aceita(p, fecha) && !inicia_funcao_apos_tipo_incompleto(p)) {
                filho(p, grupo, campo_de_tipo(p, nomeados, tipo_funcao));
                if (!tomar(p, ",")) break;
            }
            exigir(p, fecha, grupo);
            encerrar(p, grupo);
            filho(p, no, grupo);
            break;
        }
        filho(p, no, campo_de_tipo(p, 0, tipo_funcao));
        if (!tomar(p, ",")) break;
    }
    exigir(p, ")", no);
}

static NoSintatico *tipo_com_caudas(Parser *p, int admite_caudas) {
    NoSintatico *no;
    int eh_void = aceita(p, "void");
    int sem_retorno = admite_caudas && aceita(p, "Function") &&
                      (proximo(p, "<") || proximo(p, "("));
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    ++p->profundidade_tipo;
    no = novo(p, NO_TIPO);
    if (sem_retorno) {
        /* Function seguido de parametros comeca a cauda do tipo. */
    } else if (tomar(p, "(")) {
        campos_de_tipo(p, no, 0);
    } else if (inicia_nome_tipo(p)) {
        int function_nomeado = aceita(p, "Function");
        filho(p, no, folha(p, NO_NOME));
        if (!eh_void && !function_nomeado && tomar(p, ".")) {
            function_nomeado = aceita(p, "Function");
            if (inicia_nome_tipo(p) && !aceita(p, "void"))
                filho(p, no, folha(p, NO_NOME));
            else exigir(p, "nome", no);
        }
        if (!eh_void && !function_nomeado && aceita(p, "<"))
            filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
    } else {
        erro(p, "tipo", "Tipo esperado");
        no->recuperado = 1;
    }
    if (!eh_void && interrogacao_de_tipo(p)) consumir(p);
    while (admite_caudas && aceita(p, "Function") &&
           (proximo(p, "<") || proximo(p, "("))) {
        consumir(p);
        if (aceita(p, "<")) filho(p, no, lista_tipos(p, "<", ">"));
        if (aceita(p, "(")) {
            NoSintatico *lista = novo(p, NO_PARAMETRO);
            consumir(p);
            campos_de_tipo(p, lista, 1);
            encerrar(p, lista);
            filho(p, no, lista);
        } else exigir(p, "(", no);
        if (interrogacao_de_tipo(p)) consumir(p);
    }
    encerrar(p, no);
    --p->profundidade_tipo;
    --p->profundidade;
    return no;
}

static NoSintatico *tipo(Parser *p) {
    return tipo_com_caudas(p, 1);
}

static int numero_invalido(const Token *token) {
    return strcmp(token->tipo, "NUMERO_INVALIDO") == 0;
}

static int literal(const Parser *p) {
    const char *s = atual(p)->tipo;
    return strcmp(s, "BOOLEANO") == 0 || strcmp(s, "NULO") == 0 ||
           strncmp(s, "INTEIRO_", 8) == 0 || strcmp(s, "REAL") == 0 ||
           strncmp(s, "STRING_", 7) == 0 || numero_invalido(atual(p));
}

static int operador_simbolo(const Parser *p) {
    static const char *const operadores[] = {
        "~", "*", "/", "%", "~/", "+", "-", "<<",
        "<", "<=", "==", "&", "^", "|", NULL
    };
    unsigned tokens;
    int prec;
    size_t i;
    for (i = 0; operadores[i]; ++i)
        if (aceita(p, operadores[i])) return 1;
    prec = operador_maior(p, &tokens);
    return prec == 8 || prec == 12;
}

static NoSintatico *argumentos(Parser *p) {
    NoSintatico *no = novo(p, NO_PARAMETRO);
    exigir(p, "(", no);
    while (!fim(p) && !aceita(p, ")")) {
        size_t antes = p->posicao;
        if (nome(p) && proximo(p, ":")) {
            NoSintatico *nomeado = novo(p, NO_PARAMETRO);
            filho(p, nomeado, folha(p, NO_NOME));
            consumir(p);
            filho(p, nomeado, expressao_embutida(p));
            encerrar(p, nomeado);
            filho(p, no, nomeado);
        } else filho(p, no, expressao_embutida(p));
        if (!tomar(p, ",")) break;
        if (p->posicao == antes) break;
    }
    exigir(p, ")", no);
    encerrar(p, no);
    return no;
}

/* Dart.g le > e = separadamente. O lexer tambem emite formas compactas. */
static int operador_maior(const Parser *p, unsigned *tokens) {
    Parser seguinte = *p;
    unsigned sinais = 0;
    int tem_igual = 0;
    *tokens = 0;
    while (sinais < 3) {
        const Token *t = atual(&seguinte);
        unsigned largura;
        int termina_igual;
        if (!(aceita(&seguinte, ">") || aceita(&seguinte, ">>") ||
              aceita(&seguinte, ">>>") || aceita(&seguinte, ">=") ||
              aceita(&seguinte, ">>=") || aceita(&seguinte, ">>>="))) break;
        termina_igual = p->entrada[t->inicio + t->tamanho - 1] == '=';
        largura = (unsigned)t->tamanho - (unsigned)termina_igual;
        if (sinais + largura > 3) break;
        sinais += largura;
        ++*tokens;
        consumir(&seguinte);
        if (termina_igual) {
            tem_igual = 1;
            break;
        }
    }
    if (!sinais) return 0;
    if (!tem_igual && aceita(&seguinte, "=")) {
        ++*tokens;
        tem_igual = 1;
    }
    if (sinais == 1) return 8;
    return tem_igual ? 1 : 12;
}

static void consumir_operador(Parser *p, NoSintatico *no) {
    unsigned tokens = 1;
    marcar_operador(p, no);
    if (p->entrada[no->operador_inicio] == '>') operador_maior(p, &tokens);
    while (tokens--) consumir(p);
    no->operador_fim = pos_fim(p);
}

static int precedencia(Parser *p) {
    const Token *t = atual(p);
    if (t->tamanho && t->inicio < p->tamanho && p->entrada[t->inicio] == '>') {
        unsigned tokens;
        return operador_maior(p, &tokens);
    }
    if (aceita(p, "=") || aceita(p, "+=") || aceita(p, "-=") ||
        aceita(p, "*=") || aceita(p, "/=") || aceita(p, "?" "?=") ||
        aceita(p, "<<=") ||
        aceita(p, "&=") || aceita(p, "|=") || aceita(p, "^=") ||
        aceita(p, "%=") || aceita(p, "~/=")) return 1;
    if (aceita(p, "??")) return 4;
    if (aceita(p, "||")) return 5;
    if (aceita(p, "&&")) return 6;
    if (aceita(p, "==") || aceita(p, "!=")) return 7;
    if (aceita(p, "<") || aceita(p, "<=") || aceita(p, "is") ||
        aceita(p, "as")) return 8;
    if (aceita(p, "|")) return 9;
    if (aceita(p, "^")) return 10;
    if (aceita(p, "&")) return 11;
    if (aceita(p, "<<")) return 12;
    if (aceita(p, "+") || aceita(p, "-")) return 13;
    if (aceita(p, "*") || aceita(p, "/") || aceita(p, "~/") || aceita(p, "%")) return 14;
    return 0;
}

static NoSintatico *elemento_simples_colecao(Parser *p) {
    NoSintatico *item = novo(p, NO_EXPRESSAO);
    if (aceita(p, "?")) {
        marcar_operador(p, item);
        consumir(p);
    }
    filho(p, item, expressao_embutida(p));
    encerrar(p, item);
    return item;
}

static NoSintatico *elemento_colecao(Parser *p) {
    NoSintatico *item;
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    if (aceita(p, "if")) {
        item = novo(p, NO_IF);
        consumir(p);
        exigir(p, "(", item);
        filho(p, item, expressao_embutida(p));
        if (tomar(p, "case")) {
            ler_padrao_com_guarda(p, item, 0);
        }
        exigir(p, ")", item);
        filho(p, item, elemento_colecao(p));
        if (tomar(p, "else")) filho(p, item, elemento_colecao(p));
    } else if (aceita(p, "for") ||
               (aceita(p, "await") && proximo(p, "for"))) {
        item = novo(p, NO_FOR);
        cabecalho_for(p, item);
        filho(p, item, elemento_colecao(p));
    } else if (aceita(p, "...") || aceita(p, "...?")) {
        item = novo(p, NO_EXPRESSAO);
        marcar_operador(p, item);
        consumir(p);
        filho(p, item, expressao_embutida(p));
    } else {
        item = elemento_simples_colecao(p);
        if (aceita(p, ":")) {
            if (item->operador_fim) {
                NoSintatico *chave = item;
                item = novo(p, NO_EXPRESSAO);
                item->inicio = chave->inicio;
                item->linha = chave->linha;
                filho(p, item, chave);
            }
            marcar_operador(p, item);
            consumir(p);
            filho(p, item, aceita(p, "?") ? elemento_simples_colecao(p) : expressao_embutida(p));
        }
    }
    encerrar(p, item);
    --p->profundidade;
    return item;
}

static NoSintatico *colecao(Parser *p, const char *fim_colecao) {
    NoSintatico *no = novo(p, NO_COLECAO);
    consumir(p);
    while (!fim(p) && !aceita(p, fim_colecao)) {
        size_t antes = p->posicao;
        filho(p, no, elemento_colecao(p));
        if (!tomar(p, ",")) break;
        if (p->posicao == antes) break;
    }
    exigir(p, fim_colecao, no);
    encerrar(p, no);
    return no;
}

static NoSintatico *fatia(Parser *p, TipoNoSintatico tipo,
                         size_t inicio, size_t fim_fatia, size_t linha) {
    NoSintatico *no = novo(p, tipo);
    if (no) {
        no->inicio = inicio;
        no->fim = fim_fatia;
        no->linha = linha;
    }
    return no;
}

static int cifrao_escapado(const unsigned char *texto, size_t inicio, size_t posicao) {
    size_t barras = 0;
    while (posicao > inicio && texto[posicao - 1] == '\\') {
        --posicao;
        ++barras;
    }
    return barras % 2 != 0;
}

static size_t linha_na_string(const Parser *p, const Token *t, size_t deslocamento,
                              size_t *cursor, size_t *linha) {
    while (*cursor < deslocamento) {
        unsigned char c = p->entrada[t->inicio + *cursor];
        if (c == '\r' || (c == '\n' && (*cursor == 0 ||
            p->entrada[t->inicio + *cursor - 1] != '\r'))) ++*linha;
        ++*cursor;
    }
    return *linha;
}

static int inicio_nome_interpolado(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static void fragmento_string(Parser *p, NoSintatico *no, const Token *t,
                             size_t inicio, size_t fim_texto, int interpolar) {
    size_t i, inicio_texto = inicio, cursor_linha = 0, linha = t->linha;
    if (interpolar) {
        for (i = inicio; i < fim_texto; ++i) {
            if (p->entrada[t->inicio + i] == '$' &&
                !cifrao_escapado(p->entrada, t->inicio + inicio, t->inicio + i)) {
                size_t j = i + 2;
                NoSintatico *inter;
                if (i + 1 == fim_texto || !inicio_nome_interpolado(p->entrada[t->inicio + i + 1])) {
                    no->recuperado = 1;
                    continue;
                }
                while (j < fim_texto &&
                       (inicio_nome_interpolado(p->entrada[t->inicio + j]) ||
                        (p->entrada[t->inicio + j] >= '0' && p->entrada[t->inicio + j] <= '9'))) ++j;
                if (i > inicio_texto)
                    filho(p, no, fatia(p, NO_LITERAL, t->inicio + inicio_texto,
                                       t->inicio + i, linha_na_string(p, t, inicio_texto, &cursor_linha, &linha)));
                inter = fatia(p, NO_INTERPOLACAO, t->inicio + i, t->inicio + j,
                              linha_na_string(p, t, i, &cursor_linha, &linha));
                filho(p, inter, fatia(p, NO_NOME, t->inicio + i + 1, t->inicio + j, linha));
                filho(p, no, inter);
                inicio_texto = j;
                i = j - 1;
            }
        }
    }
    if (inicio_texto < fim_texto)
        filho(p, no, fatia(p, NO_LITERAL, t->inicio + inicio_texto,
                           t->inicio + fim_texto, linha_na_string(p, t, inicio_texto, &cursor_linha, &linha)));
}

static NoSintatico *segmento_string(Parser *p) {
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    NoSintatico *no = novo(p, NO_STRING);
    if (strcmp(atual(p)->tipo, "STRING_INTERPOLADA_ABERTURA") == 0) {
        consumir(p);
        while (!fim(p) && strcmp(atual(p)->tipo, "STRING_INTERPOLADA_FECHAMENTO") != 0) {
            if (strcmp(atual(p)->tipo, "STRING_INTERPOLADA_TEXTO") == 0) {
                const Token *texto = atual(p);
                consumir(p);
                fragmento_string(p, no, texto, 0, texto->tamanho, 1);
            } else if (strcmp(atual(p)->tipo, "INTERPOLACAO_INICIO") == 0) {
                NoSintatico *inter = novo(p, NO_INTERPOLACAO);
                consumir(p);
                filho(p, inter, expressao_embutida(p));
                if (strcmp(atual(p)->tipo, "INTERPOLACAO_FIM") != 0) {
                    size_t nivel = 0;
                    erro(p, "}", "Fim da interpolacao esperado");
                    inter->recuperado = 1;
                    while (!fim(p)) {
                        const char *tipo = atual(p)->tipo;
                        if (strcmp(tipo, "INTERPOLACAO_INICIO") == 0) ++nivel;
                        if (strcmp(tipo, "INTERPOLACAO_FIM") == 0) {
                            if (!nivel) break;
                            --nivel;
                        }
                        consumir(p);
                    }
                }
                if (strcmp(atual(p)->tipo, "INTERPOLACAO_FIM") == 0) consumir(p);
                encerrar(p, inter);
                filho(p, no, inter);
            } else {
                erro(p, "fragmento de string", "Fragmento de interpolacao inesperado");
                no->recuperado = 1;
                consumir(p);
            }
        }
        if (strcmp(atual(p)->tipo, "STRING_INTERPOLADA_FECHAMENTO") == 0) consumir(p);
        else exigir(p, "fechamento de string", no);
    } else if (strcmp(atual(p)->tipo, "STRING_INCOMPLETA") == 0) {
        consumir(p);
        no->recuperado = 1;
    } else {
        const Token *t = atual(p);
        size_t prefixo = t->tamanho && (p->entrada[t->inicio] == 'r' ||
                                       p->entrada[t->inicio] == 'R') ? 1 : 0;
        size_t aspas = 1;
        if (t->tamanho >= prefixo + 6 &&
            p->entrada[t->inicio + prefixo] == p->entrada[t->inicio + prefixo + 1] &&
            p->entrada[t->inicio + prefixo] == p->entrada[t->inicio + prefixo + 2])
            aspas = 3;
        consumir(p);
        if (t->tamanho >= prefixo + 2 * aspas)
            fragmento_string(p, no, t, prefixo + aspas, t->tamanho - aspas, !prefixo);
    }
    encerrar(p, no);
    --p->profundidade;
    return no;
}

static NoSintatico *string_literal(Parser *p) {
    NoSintatico *no = segmento_string(p);
    while (strncmp(atual(p)->tipo, "STRING_", 7) == 0 &&
           strcmp(atual(p)->tipo, "STRING_INTERPOLADA_TEXTO") != 0 &&
           strcmp(atual(p)->tipo, "STRING_INTERPOLADA_FECHAMENTO") != 0)
        filho(p, no, segmento_string(p));
    encerrar(p, no);
    return no;
}

static void ler_corpo_funcao(Parser *p, NoSintatico *no, int anonima) {
    int contexto_anterior = p->contexto_async;
    int sincrona = aceita(p, "sync");
    int modificada = sincrona || aceita(p, "async");
    int geradora = 0;
    p->contexto_async = modificada;
    if (modificada) {
        NoSintatico *modificador = novo(p, NO_MODIFICADOR_FUNCAO);
        consumir(p);
        geradora = tomar(p, "*");
        encerrar(p, modificador);
        if (sincrona && !geradora) {
            erro(p, "*", "Gerador sincrono exige asterisco");
            modificador->recuperado = 1;
            no->recuperado = 1;
        }
        filho(p, no, modificador);
    }
    if (aceita(p, "=>")) {
        if (geradora || sincrona) {
            erro(p, "bloco", "Gerador exige corpo em bloco");
            no->recuperado = 1;
        }
        consumir(p);
        filho(p, no, expressao(p, 1));
        if (!anonima) exigir(p, ";", no);
    } else if (aceita(p, "{")) filho(p, no, bloco(p));
    else if (modificada || anonima) {
        exigir(p, modificada ? "corpo de funcao modificada" : "corpo de funcao", no);
        if (!anonima) tomar(p, ";");
    } else exigir(p, ";", no);
    p->contexto_async = contexto_anterior;
}

static int atribuivel_incremento(const Parser *p, const NoSintatico *no) {
    if (!no) return 0;
    if (no->tipo == NO_ACESSO) {
        const NoSintatico *ultimo = no->quantidade_filhos ?
            no->filhos[no->quantidade_filhos - 1] : NULL;
        if (ultimo && ultimo->tipo == NO_NOME && ultimo->fim - ultimo->inicio == 3 &&
            memcmp(p->entrada + ultimo->inicio, "new", 3) == 0) return 0;
        return no->operador_inicio < p->tamanho &&
               p->entrada[no->operador_inicio] != '<';
    }
    if (no->tipo != NO_NOME) return 0;
    return !((no->fim - no->inicio == 4 &&
              memcmp(p->entrada + no->inicio, "this", 4) == 0) ||
             (no->fim - no->inicio == 5 &&
              memcmp(p->entrada + no->inicio, "super", 5) == 0));
}

static int seletor_palavra_atribuivel(Parser q) {
    while (aceita(&q, "(") || aceita(&q, "[")) {
        const char *abertura = aceita(&q, "(") ? "(" : "[";
        const char *fecho = aceita(&q, "(") ? ")" : "]";
        unsigned nivel = 0;
        do {
            if (aceita(&q, abertura)) ++nivel;
            else if (aceita(&q, fecho)) --nivel;
            consumir(&q);
        } while (nivel && !fim(&q));
        if (nivel) return 0;
        while (aceita(&q, ".") || aceita(&q, "?.")) {
            consumir(&q);
            if (!nome(&q)) return 0;
            consumir(&q);
        }
    }
    return precedencia(&q) == 1 || aceita(&q, "++") || aceita(&q, "--");
}

static int inicia_unario(Parser *p) {
    return literal(p) || nome(p) || aceita(p, "this") || aceita(p, "super") ||
           aceita(p, "new") || aceita(p, "const") || aceita(p, "switch") ||
           aceita(p, "(") || aceita(p, "[") || aceita(p, "{") || aceita(p, "<") ||
           aceita(p, "#") || aceita(p, "-") || aceita(p, "~") || aceita(p, "!") ||
           aceita(p, "++") || aceita(p, "--") || aceita(p, "await");
}

static int palavra_async_como_nome(Parser *p) {
    Parser q = *p;
    if ((!aceita(p, "await") && !aceita(p, "yield")) || p->contexto_async) return 0;
    if (aceita(p, "yield") && proximo(p, "*")) return 0;
    consumir(&q);
    if (aceita(&q, "-")) return 0;
    if (aceita(&q, "!") || aceita(&q, "++") || aceita(&q, "--")) {
        Parser seguinte = q;
        consumir(&seguinte);
        if (inicia_unario(&seguinte)) return 0;
    }
    if (aceita(&q, "(") || aceita(&q, "["))
        return seletor_palavra_atribuivel(q);
    return fim(&q) || aceita(&q, ";") || aceita(&q, ",") ||
           aceita(&q, ")") || aceita(&q, "]") || aceita(&q, "}") ||
           aceita(&q, "(") || aceita(&q, "[") || aceita(&q, "++") || aceita(&q, "--") ||
           aceita(&q, ":") || aceita(&q, ".") || aceita(&q, "?.") ||
           aceita(&q, "..") || aceita(&q, "?..") ||
           aceita(&q, "?") || aceita(&q, "!") || precedencia(&q) > 0;
}

static void campo_registro(Parser *p, NoSintatico *registro) {
    if (nome(p) && proximo(p, ":")) {
        NoSintatico *campo = novo(p, NO_EXPRESSAO);
        filho(p, campo, folha(p, NO_NOME));
        consumir(p);
        filho(p, campo, expressao_embutida(p));
        encerrar(p, campo);
        filho(p, registro, campo);
    } else filho(p, registro, expressao_embutida(p));
}

static void designacao_construtor(Parser *p, NoSintatico *chamada) {
    NoSintatico *designacao = novo(p, NO_TIPO);
    int segmentos = 1;
    int pode_qualificar = 1;
    int tem_argumentos_tipo;
    if (identificador_de_tipo(p, atual(p)))
        filho(p, designacao, folha(p, NO_NOME));
    else {
        erro(p, "nome de tipo", "Designacao de construtor esperada");
        designacao->recuperado = 1;
    }
    while (tomar(p, ".")) {
        if (++segmentos > 3 || !pode_qualificar) {
            erro(p, "argumentos", "Qualificacao de construtor invalida");
            designacao->recuperado = 1;
        }
        pode_qualificar = identificador_de_tipo(p, atual(p));
        if (nome(p) || aceita(p, "new"))
            filho(p, designacao, folha(p, NO_NOME));
        else exigir(p, "nome", designacao);
    }
    tem_argumentos_tipo = aceita(p, "<");
    if (tem_argumentos_tipo) {
        if (segmentos > 2 || !pode_qualificar) {
            erro(p, "nome de tipo", "Argumentos de tipo antes do nome do construtor");
            designacao->recuperado = 1;
        }
        filho(p, designacao, lista_tipos_com_limites(p, "<", ">", 0));
    }
    encerrar(p, designacao);
    filho(p, chamada, designacao);
    if (tem_argumentos_tipo && tomar(p, ".")) {
        if (nome(p) || aceita(p, "new")) filho(p, chamada, folha(p, NO_NOME));
        else exigir(p, "nome", chamada);
    }
}

static NoSintatico *parenteses_ou_registro(Parser *p) {
    NoSintatico *no = novo(p, NO_EXPRESSAO);
    consumir(p);
    if (aceita(p, ")")) no->tipo = NO_REGISTRO;
    if (!aceita(p, ")")) {
        if (nome(p) && proximo(p, ":")) no->tipo = NO_REGISTRO;
        campo_registro(p, no);
        if (tomar(p, ",")) {
            no->tipo = NO_REGISTRO;
            while (!fim(p) && !aceita(p, ")")) {
                campo_registro(p, no);
                if (!tomar(p, ",")) break;
            }
        }
    }
    exigir(p, ")", no);
    encerrar(p, no);
    return no;
}

static NoSintatico *primaria(Parser *p, int permite_seta) {
    NoSintatico *no;
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    if (strncmp(atual(p)->tipo, "STRING_", 7) == 0) {
        no = string_literal(p);
    } else if (numero_invalido(atual(p))) {
        no = folha(p, NO_RECUPERADO);
        no->recuperado = 1;
    } else if (literal(p)) {
        no = folha(p, NO_LITERAL);
    } else if (aceita(p, "#")) {
        no = novo(p, NO_LITERAL);
        consumir(p);
        if (aceita(p, "void")) {
            filho(p, no, folha(p, NO_NOME));
        } else if (nome(p)) {
            filho(p, no, folha(p, NO_NOME));
            while (tomar(p, ".")) {
                if (nome(p)) filho(p, no, folha(p, NO_NOME));
                else exigir(p, "nome", no);
            }
        } else if (tomar(p, "[")) {
            exigir(p, "]", no);
            tomar(p, "=");
        } else if (operador_simbolo(p)) {
            consumir_operador(p, no);
        } else exigir(p, "nome de simbolo", no);
        encerrar(p, no);
    } else if (fecha_parenteses_seguido_de_corpo(p, permite_seta)) {
        no = novo(p, NO_FUNCAO);
        filho(p, no, parametros(p));
        ler_corpo_funcao(p, no, 1);
        encerrar(p, no);
    } else if (aceita(p, "[") || aceita(p, "{")) {
        no = colecao(p, aceita(p, "[") ? "]" : "}");
    } else if (aceita(p, "<") && inicia_funcao_generica(p, permite_seta, 1)) {
        no = novo(p, NO_FUNCAO);
        filho(p, no, lista_tipos(p, "<", ">"));
        filho(p, no, parametros(p));
        ler_corpo_funcao(p, no, 1);
        encerrar(p, no);
    } else if (aceita(p, "<")) {
        no = novo(p, NO_COLECAO);
        filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
        if (aceita(p, "[") || aceita(p, "{"))
            filho(p, no, colecao(p, aceita(p, "[") ? "]" : "}"));
        else exigir(p, "[ ou {", no);
        encerrar(p, no);
    } else if (aceita(p, "(")) {
        no = parenteses_ou_registro(p);
    } else if (aceita(p, "const") &&
               (proximo(p, "<") || proximo(p, "[") ||
                proximo(p, "{") || proximo(p, "("))) {
        int tem_tipos;
        no = novo(p, NO_COLECAO);
        consumir(p);
        tem_tipos = aceita(p, "<");
        if (tem_tipos) filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
        if (aceita(p, "[") || aceita(p, "{"))
            filho(p, no, colecao(p, aceita(p, "[") ? "]" : "}"));
        else if (aceita(p, "(")) {
            NoSintatico *registro = parenteses_ou_registro(p);
            no->tipo = NO_REGISTRO;
            if (tem_tipos) {
                erro(p, "registro sem argumentos de tipo", "Tipos nao permitidos em registro");
                no->recuperado = 1;
            }
            if (registro->tipo != NO_REGISTRO) {
                erro(p, "registro", "Registro constante esperado");
                no->recuperado = 1;
            }
            if (!tem_tipos && registro->tipo == NO_REGISTRO) {
                registro->inicio = no->inicio;
                registro->linha = no->linha;
                liberar_rastreado(p, no);
                no = registro;
            } else filho(p, no, registro);
        } else exigir(p, "colecao", no);
        encerrar(p, no);
    } else if (aceita(p, "new") || aceita(p, "const")) {
        no = novo(p, NO_CHAMADA);
        consumir(p);
        designacao_construtor(p, no);
        if (aceita(p, "(")) {
            marcar_operador(p, no);
            filho(p, no, argumentos(p));
        }
        else exigir(p, "(", no);
        encerrar(p, no);
    } else if (aceita(p, "switch")) {
        no = novo(p, NO_SWITCH);
        consumir(p);
        exigir(p, "(", no);
        filho(p, no, expressao_embutida(p));
        exigir(p, ")", no);
        exigir(p, "{", no);
        while (!fim(p) && !aceita(p, "}")) {
            NoSintatico *item = novo(p, NO_CASE);
            ler_padrao_com_guarda(p, item, 1);
            if (exigir(p, "=>", item)) filho(p, item, expressao_embutida(p));
            if (!fim(p) && !aceita(p, "}") && !aceita(p, ",")) {
                if (!item->recuperado) exigir(p, ",", item);
                recuperar_caso_expressao(p);
            }
            encerrar(p, item);
            filho(p, no, item);
            if (!tomar(p, ",")) break;
        }
        exigir(p, "}", no);
        encerrar(p, no);
    } else if ((nome(p) && (!aceita(p, "await") || palavra_async_como_nome(p))) ||
               aceita(p, "this") || aceita(p, "super")) {
        no = folha(p, NO_NOME);
    } else if (aceita(p, "!") || aceita(p, "~") || aceita(p, "-") ||
               aceita(p, "++") || aceita(p, "--") || aceita(p, "await") ||
               aceita(p, "throw")) {
        no = novo(p, NO_OPERACAO);
        marcar_operador(p, no);
        {
            int lancamento = aceita(p, "throw");
            int incremento = aceita(p, "++") || aceita(p, "--");
            int permite_super = aceita(p, "-") || aceita(p, "~");
            consumir(p);
            p->super_unario = permite_super && aceita(p, "super");
            filho(p, no, expressao(p, lancamento ? 1 : 15));
            if (incremento && no->quantidade_filhos &&
                !atribuivel_incremento(p, no->filhos[0])) {
                erro(p, "expressao atribuivel", "Operando de incremento invalido");
                no->recuperado = 1;
            }
        }
        encerrar(p, no);
    } else {
        no = novo(p, NO_RECUPERADO);
        erro(p, "expressao", "Expressao esperada");
        no->recuperado = 1;
        /* Delimitadores pertencem ao chamador; nao engolir a sincronizacao. */
        if (!fim(p) && !aceita(p, ";") && !aceita(p, ",") &&
            !aceita(p, ")") && !aceita(p, "]") && !aceita(p, "}") &&
            !aceita(p, ":") && !aceita(p, "=>") &&
            !aceita(p, "case") && !aceita(p, "default")) consumir(p);
        encerrar(p, no);
    }
    --p->profundidade;
    return no;
}

static Parser *criar_sonda(Parser *p) {
    Parser *sonda = malloc(sizeof(*sonda));
    ResultadoSintatico *resultado = calloc(1, sizeof(*resultado));
    if (!sonda || !resultado) {
        free(sonda);
        free(resultado);
        longjmp(p->falha_alocacao, 1);
    }
    *sonda = *p;
    sonda->resultado = resultado;
    sonda->alocados = NULL;
    sonda->quantidade_alocados = sonda->capacidade_alocados = 0;
    return sonda;
}

static void recuperar_caso_expressao(Parser *p) {
    unsigned parenteses = 0, colchetes = 0, chaves = 0, interpolacoes = 0;
    while (!fim(p)) {
        if (!chaves && !interpolacoes && aceita(p, "}")) return;
        if (!parenteses && !colchetes && !chaves && !interpolacoes &&
            (aceita(p, ",") || aceita(p, ";") ||
             aceita(p, ")") || aceita(p, "]"))) return;
        if (strcmp(atual(p)->tipo, "INTERPOLACAO_INICIO") == 0) ++interpolacoes;
        else if (strcmp(atual(p)->tipo, "INTERPOLACAO_FIM") == 0 && interpolacoes)
            --interpolacoes;
        else if (aceita(p, "(")) ++parenteses;
        else if (aceita(p, ")") && parenteses) --parenteses;
        else if (aceita(p, "[")) ++colchetes;
        else if (aceita(p, "]") && colchetes) --colchetes;
        else if (aceita(p, "{")) ++chaves;
        else if (aceita(p, "}") && chaves) --chaves;
        consumir(p);
    }
}

static void liberar_sonda(Parser *sonda, ResultadoSintatico *resultado) {
    size_t i;
    for (i = 0; i < sonda->quantidade_alocados; ++i) {
        if (sonda->alocados[i]) {
            free(sonda->alocados[i]->filhos);
            free(sonda->alocados[i]);
        }
    }
    free(sonda->alocados);
    free(resultado->erros);
    free(resultado);
    free(sonda);
}

static int sondar_parametros_inicializador(Parser *p) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    int falhou = setjmp(sonda->falha_alocacao);
    int valido = 0;
    if (!falhou) {
        sonda->em_inicializador = 0;
        parametros(sonda);
        valido = !resultado->quantidade_erros;
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static int sondar_guarda(Parser *p, size_t limite, int *profundidade_excedida) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    int falhou, valido;
    size_t i;
    sonda->seta_limite = limite;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) expressao(sonda, 1);
    valido = !falhou && !resultado->quantidade_erros &&
             sonda->posicao == limite && aceita(sonda, "=>");
    for (i = 0; i < resultado->quantidade_erros; ++i)
        if (strcmp(resultado->erros[i].mensagem, "Limite de aninhamento excedido") == 0)
            *profundidade_excedida = 1;
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static size_t limite_guarda_switch(Parser *p) {
    size_t i, limite = 0;
    size_t indice;
    int profundidade_excedida = 0;
    unsigned parenteses = 0, colchetes = 0, chaves = 0;
    if (!*p->cache_guardas_compartilhado) {
        size_t quantidade = p->lexico->quantidade_tokens;
        if (quantidade > (size_t)-1 / 8 / sizeof(size_t))
            longjmp(p->falha_alocacao, 1);
        *p->cache_guardas_compartilhado = calloc(quantidade * 8, sizeof(size_t));
        if (!*p->cache_guardas_compartilhado) longjmp(p->falha_alocacao, 1);
    }
    indice = p->posicao * 8 + (p->contexto_async ? 4 : 0) + (p->sem_cascata ? 2 : 0);
    if ((*p->cache_guardas_compartilhado)[indice] &&
        (*p->cache_guardas_compartilhado)[indice + 1] == p->profundidade + 1)
        return (*p->cache_guardas_compartilhado)[indice] - 1;
    for (i = p->posicao; i < p->lexico->quantidade_tokens; ++i) {
        const Token *t = &p->lexico->tokens[i];
        if (strcmp(t->tipo, "INTERPOLACAO_INICIO") == 0) { ++chaves; continue; }
        if (strcmp(t->tipo, "INTERPOLACAO_FIM") == 0) {
            if (chaves) --chaves;
            continue;
        }
        if (!parenteses && !colchetes && !chaves) {
            if (igual_token(p, t, ",") || igual_token(p, t, "}") ||
                igual_token(p, t, ";") || igual_token(p, t, ")") ||
                igual_token(p, t, "]") || strcmp(t->tipo, "EOF") == 0) break;
            if (igual_token(p, t, "=>") &&
                sondar_guarda(p, i, &profundidade_excedida)) limite = i;
        }
        if (igual_token(p, t, "(")) ++parenteses;
        else if (igual_token(p, t, ")") && parenteses) --parenteses;
        else if (igual_token(p, t, "[")) ++colchetes;
        else if (igual_token(p, t, "]") && colchetes) --colchetes;
        else if (igual_token(p, t, "{")) ++chaves;
        else if (igual_token(p, t, "}") && chaves) --chaves;
    }
    if (!profundidade_excedida) {
        (*p->cache_guardas_compartilhado)[indice] = limite + 1;
        (*p->cache_guardas_compartilhado)[indice + 1] = p->profundidade + 1;
    }
    return limite;
}

/* Verifica a producao sem alterar a posicao, os diagnosticos ou a AST reais. */
static int inicia_funcao_generica(Parser *p, int permite_seta, int exige_corpo) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    int falhou = setjmp(sonda->falha_alocacao);
    int encontrou_funcao = 0;
    if (!falhou) {
        NoSintatico *lista = lista_tipos(sonda, "<", ">");
        /* Mantem o caminho de funcao mesmo se a assinatura precisar de diagnostico. */
        encontrou_funcao = lista->fim > lista->inicio &&
                         p->entrada[lista->fim - 1] == '>' &&
                         (exige_corpo ? fecha_parenteses_seguido_de_corpo(sonda, permite_seta)
                                      : aceita(sonda, "("));
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return encontrou_funcao;
}

static int lista_tipos_termina_em(Parser *p, const Parser *seguinte) {
    Parser *sonda;
    ResultadoSintatico *resultado;
    int valido, falhou;
    if (proximo(p, ">")) return 0;
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    sonda->tipo_em_expressao = 0;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) lista_tipos_com_limites(sonda, "<", ">", 0);
    valido = !falhou && !resultado->quantidade_erros &&
             sonda->posicao == seguinte->posicao &&
             sonda->gt_pendente == seguinte->gt_pendente &&
             sonda->igual_pendente == seguinte->igual_pendente;
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static int argumentos_tipo_em_seletor(Parser *p, int exige_chamada) {
    size_t i;
    int nivel = 0;
    if (!aceita(p, "<")) return 0;
    for (i = p->posicao; i < p->lexico->quantidade_tokens; ++i) {
        const Token *t = &p->lexico->tokens[i];
        size_t j;
        if (nivel == 1 && igual_token(p, t, "extends")) return 0;
        if (igual_token(p, t, "<")) ++nivel;
        else if (t->tamanho && t->inicio + t->tamanho <= p->tamanho &&
                 p->entrada[t->inicio] == '>') {
            for (j = 0; nivel && j < t->tamanho && p->entrada[t->inicio + j] == '>'; ++j)
                --nivel;
            if (nivel == 0) {
                Parser seguinte = *p;
                seguinte.posicao = i;
                while (j--) fechar_generico(&seguinte, NULL);
                if (exige_chamada)
                    return aceita(&seguinte, "(") &&
                           lista_tipos_termina_em(p, &seguinte);
                t = atual(&seguinte);
                return (igual_token(p, t, "(") || igual_token(p, t, ".") ||
                       igual_token(p, t, "?.") ||
                       igual_token(p, t, "[") || igual_token(p, t, "!") ||
                       igual_token(p, t, "..") || igual_token(p, t, "?..") ||
                       igual_token(p, t, ";") || igual_token(p, t, ",") ||
                       igual_token(p, t, ")") || igual_token(p, t, "]") ||
                       igual_token(p, t, "}") || igual_token(p, t, "?") ||
                       igual_token(p, t, ":") || igual_token(p, t, "=>") ||
                       precedencia(&seguinte) > 1) &&
                       lista_tipos_termina_em(p, &seguinte);
            }
        } else if (igual_token(p, t, ";")) return 0;
    }
    return 0;
}

static int argumentos_tipo_em_padrao(Parser *p) {
    size_t i;
    int nivel = 0;
    if (!aceita(p, "<")) return 0;
    for (i = p->posicao; i < p->lexico->quantidade_tokens; ++i) {
        const Token *t = &p->lexico->tokens[i];
        size_t j;
        if (igual_token(p, t, "<")) ++nivel;
        else if (t->tamanho && t->inicio + t->tamanho <= p->tamanho &&
                 p->entrada[t->inicio] == '>') {
            for (j = 0; j < t->tamanho && p->entrada[t->inicio + j] == '>'; ++j)
                --nivel;
            if (nivel <= 0) {
                if (j != t->tamanho ||
                    i + 1 >= p->lexico->quantidade_tokens) return 0;
                t = &p->lexico->tokens[i + 1];
                return igual_token(p, t, "[") || igual_token(p, t, "{");
            }
        }
    }
    return 0;
}

static NoSintatico *continuar_expressao(Parser *p, NoSintatico *esq,
                                        int min_prec, int em_cascata);
static int operador_no(const Parser *p, const NoSintatico *no,
                       const char *operador);

static NoSintatico *secao_cascata(Parser *p) {
    NoSintatico *seletor;
    if (nome(p)) {
        seletor = folha(p, NO_NOME);
    } else if (aceita(p, "[")) {
        seletor = novo(p, NO_ACESSO);
        marcar_operador(p, seletor);
        consumir(p);
        filho(p, seletor, expressao_embutida(p));
        exigir(p, "]", seletor);
        encerrar(p, seletor);
    } else {
        seletor = novo(p, NO_RECUPERADO);
        erro(p, "membro ou indice", "Seletor de cascata esperado");
        seletor->recuperado = 1;
        if (!fim(p) && !aceita(p, ";") && !aceita(p, "}") &&
            !aceita(p, ")") && !aceita(p, ",")) consumir(p);
        encerrar(p, seletor);
        return seletor;
    }
    seletor = continuar_expressao(p, seletor, 16, 1);
    if (operador_no(p, seletor, "++") || operador_no(p, seletor, "--")) {
        erro(p, "seletor de cascata", "Incremento nao permitido em cascata");
        seletor->recuperado = 1;
    }
    if (precedencia(p) == 1) {
        NoSintatico *atribuicao = novo(p, NO_ATRIBUICAO);
        if (!atribuivel_incremento(p, seletor)) {
            erro(p, "seletor atribuivel", "Lado esquerdo invalido");
            atribuicao->recuperado = 1;
        }
        atribuicao->inicio = seletor->inicio;
        atribuicao->linha = seletor->linha;
        filho(p, atribuicao, seletor);
        consumir_operador(p, atribuicao);
        ++p->sem_cascata;
        filho(p, atribuicao, expressao(p, 1));
        --p->sem_cascata;
        encerrar(p, atribuicao);
        seletor = atribuicao;
    }
    return seletor;
}

static int operador_no(const Parser *p, const NoSintatico *no,
                       const char *operador) {
    size_t tamanho = strlen(operador);
    return no->tipo == NO_OPERACAO &&
           no->operador_fim - no->operador_inicio == tamanho &&
           memcmp(p->entrada + no->operador_inicio, operador, tamanho) == 0;
}

static int operacao_nao_associativa(const Parser *p, const NoSintatico *no,
                                   int precedencia_atual) {
    if (precedencia_atual == 7)
        return operador_no(p, no, "==") || operador_no(p, no, "!=");
    if (precedencia_atual == 8)
        return operador_no(p, no, "<") || operador_no(p, no, ">") ||
               operador_no(p, no, "<=") ||
               (no->tipo == NO_OPERACAO && no->operador_fim > no->operador_inicio &&
                p->entrada[no->operador_inicio] == '>' &&
                p->entrada[no->operador_fim - 1] == '=') ||
               (no->tipo == NO_OPERACAO && no->quantidade_filhos == 2 &&
                no->filhos[1]->tipo == NO_TIPO);
    return 0;
}

static size_t posicao_do_token(const Parser *p, size_t offset) {
    size_t inicio = 0, fim = p->lexico->quantidade_tokens;
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        const Token *token = &p->lexico->tokens[meio];
        if (token->inicio < offset) inicio = meio + 1;
        else if (token->inicio > offset) fim = meio;
        else return meio;
    }
    return p->lexico->quantidade_tokens;
}

static int no_identificador_de_tipo(const Parser *p, const NoSintatico *no) {
    size_t posicao;
    if (no->tipo != NO_NOME) return 0;
    posicao = posicao_do_token(p, no->inicio);
    return posicao < p->lexico->quantidade_tokens &&
           identificador_de_tipo(p, &p->lexico->tokens[posicao]);
}

static int nome_tipo_construtor(const Parser *p, const NoSintatico *no) {
    if (no->tipo == NO_ACESSO && no->operador_inicio < p->tamanho &&
        p->entrada[no->operador_inicio] == '<' && no->quantidade_filhos >= 1)
        no = no->filhos[0];
    if (no->tipo == NO_NOME) return no_identificador_de_tipo(p, no);
    return no->tipo == NO_ACESSO && no->quantidade_filhos == 2 &&
           no->operador_inicio < p->tamanho &&
           p->entrada[no->operador_inicio] == '.' &&
           no_identificador_de_tipo(p, no->filhos[0]) &&
           no_identificador_de_tipo(p, no->filhos[1]);
}

static int no_super(const Parser *p, const NoSintatico *no) {
    return no->tipo == NO_NOME && no->fim - no->inicio == 5 &&
           memcmp(p->entrada + no->inicio, "super", 5) == 0;
}

/* O ramo com lista precisa de um separador proprio, alem dos separadores
   reservados pelos condicionais que o envolvem. */
static void preparar_decisoes_condicionais(Parser *p) {
    size_t quantidade = p->lexico->quantidade_tokens;
    size_t nivel = 0, i;
    size_t *separadores = calloc(quantidade, sizeof(*separadores));
    DecisaoCondicional *decisoes = calloc(quantidade, sizeof(*decisoes));
    if (!decisoes || !separadores) {
        free(decisoes);
        free(separadores);
        longjmp(p->falha_alocacao, 1);
    }
    for (i = quantidade; i > 0; --i) {
        const Token *t = &p->lexico->tokens[i - 1];
        if (igual_token(p, t, ")") || igual_token(p, t, "]") ||
            igual_token(p, t, "}")) {
            separadores[++nivel] = 0;
        } else if (igual_token(p, t, "(") || igual_token(p, t, "[") ||
                   igual_token(p, t, "{") || igual_token(p, t, "${")) {
            if (nivel) --nivel;
        } else if (igual_token(p, t, ";")) {
            separadores[nivel] = 0;
        } else if (igual_token(p, t, ":")) {
            ++separadores[nivel];
        } else if (igual_token(p, t, "?")) {
            decisoes[i - 1].separadores = separadores[nivel];
        }
    }
    free(separadores);
    *p->cache_condicionais_compartilhado = decisoes;
}

static int condicional_com_lista(Parser *p) {
    Parser *sonda;
    ResultadoSintatico *resultado;
    DecisaoCondicional *decisao;
    if (p->posicao >= p->ultimo_dois_pontos ||
        p->profundidade_sonda_condicional >= 512) return 0;
    if (!*p->cache_condicionais_compartilhado) preparar_decisoes_condicionais(p);
    decisao = &(*p->cache_condicionais_compartilhado)[p->posicao];
    if (decisao->separadores <= p->condicionais_sem_dois_pontos) return 0;
    if (decisao->resultado && decisao->limite_guarda == p->seta_limite &&
        decisao->condicionais == p->condicionais_sem_dois_pontos &&
        decisao->profundidade == p->profundidade &&
        decisao->contexto_async == p->contexto_async)
        return decisao->resultado > 0;
    sonda = malloc(sizeof(*sonda));
    resultado = calloc(1, sizeof(*resultado));
    if (!sonda || !resultado) {
        free(sonda);
        free(resultado);
        longjmp(p->falha_alocacao, 1);
    }
    *sonda = *p;
    sonda->resultado = resultado;
    sonda->alocados = NULL;
    sonda->quantidade_alocados = sonda->capacidade_alocados = 0;
    if (setjmp(sonda->falha_alocacao)) {
        liberar_sonda(sonda, resultado);
        longjmp(p->falha_alocacao, 1);
    }
    ++sonda->profundidade_sonda_condicional;
    consumir(sonda);
    ++sonda->sem_cascata;
    ++sonda->condicionais_sem_dois_pontos;
    do {
        expressao(sonda, 1);
        if (resultado->quantidade_erros || !tomar(sonda, ":")) break;
        --sonda->condicionais_sem_dois_pontos;
    } while (sonda->condicionais_sem_dois_pontos);
    int valido = sonda->condicionais_sem_dois_pontos == 0 && !aceita(sonda, "?");
    liberar_sonda(sonda, resultado);
    decisao->limite_guarda = p->seta_limite;
    decisao->condicionais = p->condicionais_sem_dois_pontos;
    decisao->profundidade = p->profundidade;
    decisao->contexto_async = p->contexto_async;
    decisao->resultado = valido ? 1 : -1;
    return valido;
}

static NoSintatico *continuar_expressao(Parser *p, NoSintatico *esq,
                                        int min_prec, int em_cascata) {
    if (!esq) return NULL;
    for (;;) {
        int prec;
        int indice_nulo = aceita(p, "?") && proximo(p, "[") &&
                          (em_cascata || !condicional_com_lista(p));
        NoSintatico *no;
        if (no_super(p, esq) && !esq->recuperado &&
            (aceita(p, "?.") || indice_nulo || aceita(p, "!") ||
             aceita(p, "++") || aceita(p, "--") ||
             (min_prec <= 3 && (aceita(p, "?") || aceita(p, "..") || aceita(p, "?.."))) ||
             (min_prec <= 8 && (aceita(p, "is") || aceita(p, "as"))) ||
             (precedencia(p) >= min_prec && precedencia(p) < 7))) {
            erro(p, "seletor ou operador de super", "Uso invalido de super");
            esq->recuperado = 1;
        }
        if (esq->tipo == NO_CASCATA && !aceita(p, "..") &&
            !aceita(p, "?..")) break;
        if (min_prec <= 16 && !esq->recuperado &&
            (operador_no(p, esq, "++") || operador_no(p, esq, "--")) &&
            (aceita(p, ".") || aceita(p, "?.") || aceita(p, "[") ||
             indice_nulo || aceita(p, "(") ||
             aceita(p, "!") || aceita(p, "++") || aceita(p, "--"))) {
            erro(p, "fim da expressao pos-fixada", "Seletor apos incremento");
            esq->recuperado = 1;
        }
        if (aceita(p, "<") && 16 >= min_prec &&
            !operador_no(p, esq, "++") && !operador_no(p, esq, "--") &&
            /* O seletor pertence ao operando de um prefixo. Um prefixo
               completo so pode recebe-lo depois de ser agrupado. */
            !(esq->tipo == NO_OPERACAO && esq->quantidade_filhos == 1 &&
              esq->operador_inicio == esq->inicio) &&
            !operacao_nao_associativa(p, esq, 8) &&
            argumentos_tipo_em_seletor(p, no_super(p, esq))) {
            no = novo(p, NO_ACESSO);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            marcar_operador(p, no);
            filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
            if (aceita(p, "(")) {
                no->tipo = NO_CHAMADA;
                marcar_operador(p, no);
                filho(p, no, argumentos(p));
            }
        } else if (aceita(p, "(") && 16 >= min_prec) {
            no = novo(p, NO_CHAMADA);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            marcar_operador(p, no);
            filho(p, no, argumentos(p));
        } else if ((aceita(p, ".") || aceita(p, "?.")) && 16 >= min_prec) {
            int seletor_nulo = aceita(p, "?.");
            no = novo(p, NO_ACESSO);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            marcar_operador(p, no);
            consumir(p);
            if (aceita(p, "new") && !seletor_nulo &&
                (em_cascata || !nome_tipo_construtor(p, esq))) {
                erro(p, "nome de tipo", "Construtor exige nome de tipo");
                no->recuperado = 1;
            }
            if (nome(p) || (!seletor_nulo && aceita(p, "new")))
                filho(p, no, folha(p, NO_NOME));
            else exigir(p, "membro", no);
        } else if ((aceita(p, "[") || indice_nulo) && 16 >= min_prec) {
            no = novo(p, NO_ACESSO);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            marcar_operador(p, no);
            tomar(p, "?");
            consumir(p);
            no->operador_fim = pos_fim(p);
            filho(p, no, expressao_embutida(p));
            exigir(p, "]", no);
        } else if ((aceita(p, "++") || aceita(p, "--") || aceita(p, "!")) &&
                   16 >= min_prec) {
            no = novo(p, NO_OPERACAO);
            no->inicio = esq->inicio; no->linha = esq->linha;
            if (!aceita(p, "!") && !atribuivel_incremento(p, esq)) {
                erro(p, "expressao atribuivel", "Operando de incremento invalido");
                no->recuperado = 1;
            }
            filho(p, no, esq);
            marcar_operador(p, no);
            consumir(p);
        } else if (aceita(p, "?") && min_prec <= 3) {
            no = novo(p, NO_CONDICIONAL);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            marcar_operador(p, no);
            consumir(p);
            ++p->sem_cascata;
            ++p->condicionais_sem_dois_pontos;
            filho(p, no, expressao(p, 1));
            --p->condicionais_sem_dois_pontos;
            --p->sem_cascata;
            exigir(p, ":", no);
            ++p->sem_cascata;
            filho(p, no, expressao(p, 1));
            --p->sem_cascata;
        } else if ((aceita(p, "..") || aceita(p, "?..")) &&
                   min_prec <= 2 && !p->sem_cascata) {
            no = novo(p, NO_CASCATA);
            no->inicio = esq->inicio; no->linha = esq->linha;
            filho(p, no, esq);
            if (esq->tipo == NO_CASCATA && aceita(p, "?..")) {
                erro(p, "..", "Cascata nula apenas na primeira secao");
                no->recuperado = 1;
            }
            marcar_operador(p, no);
            consumir(p);
            filho(p, no, secao_cascata(p));
        } else if ((prec = precedencia(p)) >= min_prec && prec) {
            int operador_tipo = aceita(p, "is") || aceita(p, "as");
            no = novo(p, prec == 1 ? NO_ATRIBUICAO : NO_OPERACAO);
            no->inicio = esq->inicio; no->linha = esq->linha;
            if (operacao_nao_associativa(p, esq, prec)) {
                erro(p, "operador de outra precedencia",
                     "Operador nao associativo repetido");
                no->recuperado = 1;
            }
            if (prec == 1 && !atribuivel_incremento(p, esq)) {
                erro(p, "expressao atribuivel", "Lado esquerdo invalido");
                no->recuperado = 1;
            }
            filho(p, no, esq);
            if (aceita(p, "is") && proximo(p, "!")) {
                marcar_operador(p, no);
                consumir(p); consumir(p);
                no->operador_fim = pos_fim(p);
            } else consumir_operador(p, no);
            if (operador_tipo) {
                int anterior = p->tipo_em_expressao;
                int void_invalido = aceita(p, "void") && !proximo(p, "Function");
                NoSintatico *tipo_operando;
                p->tipo_em_expressao = 1;
                if (void_invalido)
                    erro(p, "tipo diferente de void", "Tipo invalido no operador");
                tipo_operando = tipo(p);
                if (void_invalido) tipo_operando->recuperado = 1;
                filho(p, no, tipo_operando);
                p->tipo_em_expressao = anterior;
                if (precedencia(p) > 8 || aceita(p, "(") || aceita(p, "[") ||
                    aceita(p, ".") || aceita(p, "?.") ||
                    aceita(p, "!") || aceita(p, "++") || aceita(p, "--") ||
                    (aceita(p, "?") && proximo(p, "[") && !condicional_com_lista(p))) {
                    erro(p, "operador de precedencia inferior", "Operador apos teste ou conversao de tipo");
                    no->recuperado = 1;
                }
            } else filho(p, no, expressao(p, prec + (prec == 1 ? 0 : 1)));
        } else break;
        encerrar(p, no);
        esq = no;
    }
    return esq;
}

static int padrao_seguido_atribuicao(Parser *p) {
    size_t i;
    unsigned nivel = 0;
    int objeto;
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou, valido;
    objeto = inicia_padrao_objeto(p, &i);
    if (!objeto && !aceita(p, "(") && !aceita(p, "[") && !aceita(p, "{") &&
        !(aceita(p, "<") && argumentos_tipo_em_padrao(p))) return 0;
    if (objeto) {
        nivel = 1;
        for (++i; i < p->lexico->quantidade_tokens; ++i) {
            const Token *t = &p->lexico->tokens[i];
            if (igual_token(p, t, "(")) ++nivel;
            else if (igual_token(p, t, ")") && --nivel == 0) break;
        }
        if (nivel || i + 1 >= p->lexico->quantidade_tokens ||
            !igual_token(p, &p->lexico->tokens[i + 1], "=")) return 0;
    }
    sonda = malloc(sizeof(*sonda));
    resultado = calloc(1, sizeof(*resultado));
    if (!sonda || !resultado) {
        free(sonda); free(resultado);
        longjmp(p->falha_alocacao, 1);
    }
    *sonda = *p;
    sonda->resultado = resultado;
    sonda->alocados = NULL;
    sonda->quantidade_alocados = sonda->capacidade_alocados = 0;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) padrao_primario(sonda, PADRAO_EXTERNO);
    valido = !falhou && !resultado->quantidade_erros &&
             (!objeto || sonda->posicao == i + 1) && aceita(sonda, "=");
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static NoSintatico *expressao(Parser *p, int min_prec) {
    int throw_invalido = aceita(p, "throw") && min_prec > 3;
    int permite_super = p->super_unario;
    NoSintatico *no;
    p->super_unario = 0;
    if (min_prec <= 1 && !p->sem_cascata && padrao_seguido_atribuicao(p)) {
        no = novo(p, NO_ATRIBUICAO);
        filho(p, no, padrao_primario(p, PADRAO_EXTERNO));
        marcar_operador(p, no);
        exigir(p, "=", no);
        filho(p, no, expressao(p, 1));
        encerrar(p, no);
        return no;
    }
    if (throw_invalido)
        erro(p, "expressao entre parenteses", "Throw nao permitido neste operando");
    no = primaria(p, min_prec <= 3);
    if (throw_invalido && no) no->recuperado = 1;
    no = continuar_expressao(p, no, min_prec, 0);
    if (!permite_super && no_super(p, no)) {
        erro(p, "seletor ou operador", "Super isolado nao e uma expressao");
        no->recuperado = 1;
    }
    return no;
}

static int inicia_padrao_objeto(Parser *p, size_t *abertura) {
    Parser q = *p;
    size_t i;
    int nivel = 0;
    if (!nome(&q)) return 0;
    consumir(&q);
    if (tomar(&q, ".")) {
        if (!nome(&q)) return 0;
        consumir(&q);
    }
    if (!aceita(&q, "<")) {
        if (!aceita(&q, "(")) return 0;
        if (abertura) *abertura = q.posicao;
        return 1;
    }
    for (i = q.posicao; i < q.lexico->quantidade_tokens; ++i) {
        const Token *t = &q.lexico->tokens[i];
        size_t j;
        if (igual_token(&q, t, "<")) ++nivel;
        else if (t->tamanho && q.entrada[t->inicio] == '>') {
            for (j = 0; j < t->tamanho && q.entrada[t->inicio + j] == '>'; ++j)
                --nivel;
            if (nivel <= 0) {
                if (nivel != 0 || j != t->tamanho) return 0;
                q.posicao = i + 1;
                if (!aceita(&q, "(")) return 0;
                if (abertura) *abertura = q.posicao;
                return 1;
            }
        } else if (igual_token(&q, t, ";") || igual_token(&q, t, "=")) return 0;
    }
    return 0;
}

static size_t fim_da_guarda_possivel(Parser *p) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    size_t limite = 0;
    int falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) {
        limite = limite_guarda_switch(sonda);
        if (!limite) {
            expressao_embutida(sonda);
            if (!resultado->quantidade_erros && (aceita(sonda, ")") || aceita(sonda, ":")))
                limite = sonda->posicao;
        }
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return limite;
}

static int inicia_guarda_de_padrao(Parser *p) {
    Parser q = *p;
    if (!tomar(&q, "when")) return 0;
    if (aceita(&q, "when")) {
        /* O primeiro 'when' pode ser o nome de uma variavel tipificada. */
        size_t primeiro = fim_da_guarda_possivel(&q);
        consumir(&q);
        return primeiro && primeiro >= fim_da_guarda_possivel(&q);
    }
    if (aceita(&q, "as") || aceita(&q, "!"))
        return fim_da_guarda_possivel(&q) != 0;
    return inicia_unario(&q) || aceita(&q, "throw");
}

static int inicia_variavel_tipificada(Parser *p, int admite_guarda, int final) {
    Parser q = *p;
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou, valido;
    int nome_simples = nome(p) && !proximo(p, "(") && !proximo(p, ".") &&
                       !proximo(p, "<");
    if (!aceita(p, "(")) {
        if (!inicia_nome_tipo(p)) return 0;
        consumir(&q);
        if (!nome(&q) && !aceita(&q, ".") && !aceita(&q, "<") &&
            !aceita(&q, "?") && !aceita(&q, "(")) return 0;
    }
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) tipo(sonda);
    valido = !falhou && !resultado->quantidade_erros && nome(sonda) &&
             (!admite_guarda || (final && !nome_simples) || !inicia_guarda_de_padrao(sonda));
    if (valido && aceita(sonda, "as")) {
        consumir(sonda);
        valido = (admite_guarda && inicia_guarda_de_padrao(sonda)) ||
                 (!inicia_nome_tipo(sonda) && !aceita(sonda, "("));
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static NoSintatico *padrao_primario(Parser *p, ContextoPadrao contexto) {
    NoSintatico *no = novo(p, NO_PADRAO);
    int relacional = 0;
    int inferido = contexto != PADRAO_EXTERNO && tomar(p, "var");
    int final = contexto != PADRAO_EXTERNO && !inferido && tomar(p, "final");
    int tipificado = contexto != PADRAO_EXTERNO && !inferido &&
                     inicia_variavel_tipificada(p, contexto == PADRAO_COM_GUARDA, final);
    int nome_simples = (inferido || final) && nome(p) && !proximo(p, "(") &&
                       !proximo(p, ".") && !proximo(p, "<");
    if ((inferido || final) && !tipificado && !nome_simples) {
        erro(p, "nome da variavel", "Modificador exige variavel no padrao");
        no->recuperado = 1;
    }
    if (tipificado) {
        filho(p, no, tipo(p));
        filho(p, no, folha(p, NO_NOME));
    } else if (nome_simples) {
        filho(p, no, folha(p, NO_NOME));
    } else if (aceita(p, "[") || aceita(p, "{") || aceita(p, "(")) {
        int mapa = aceita(p, "{");
        int lista = aceita(p, "[");
        const char *fecho = lista ? "]" : mapa ? "}" : ")";
        consumir(p);
        while (!fim(p) && !aceita(p, fecho)) {
            size_t antes = p->posicao;
            if (aceita(p, "...")) {
                if (!lista && !mapa) {
                    erro(p, "campo de registro", "Resto invalido em padrao de registro");
                    no->recuperado = 1;
                }
                consumir(p);
                if (!aceita(p, ",") && !aceita(p, fecho)) {
                    if (mapa) {
                        erro(p, "virgula ou fechamento", "Resto de mapa nao admite padrao");
                        no->recuperado = 1;
                    }
                    filho(p, no, padrao(p));
                }
            } else {
                if (mapa) {
                    filho(p, no, expressao_delimitada(p, 1));
                    exigir(p, ":", no);
                } else if (!lista && nome(p) && proximo(p, ":")) {
                    filho(p, no, folha(p, NO_NOME));
                    consumir(p);
                } else if (!lista) tomar(p, ":");
                if (!lista || !aceita(p, ":")) filho(p, no, padrao(p));
                if (lista && aceita(p, ":")) {
                    erro(p, "padrao de lista", "Campo nomeado invalido em padrao de lista");
                    no->recuperado = 1;
                    consumir(p);
                    filho(p, no, padrao(p));
                }
            }
            if (!tomar(p, ",")) break;
            if (p->posicao == antes) break;
        }
        exigir(p, fecho, no);
    } else if (aceita(p, "<") && argumentos_tipo_em_padrao(p)) {
        filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
        filho(p, no, padrao_primario(p, PADRAO_EXTERNO));
    } else if (aceita(p, "const") && proximo(p, "(")) {
        consumir(p);
        exigir(p, "(", no);
        filho(p, no, expressao_embutida(p));
        exigir(p, ")", no);
    } else if (aceita(p, "const")) {
        filho(p, no, primaria(p, 0));
    } else if (aceita(p, "-") && p->posicao + 1 < p->lexico->quantidade_tokens &&
               (strncmp(p->lexico->tokens[p->posicao + 1].tipo, "INTEIRO_", 8) == 0 ||
                strcmp(p->lexico->tokens[p->posicao + 1].tipo, "REAL") == 0 ||
                numero_invalido(&p->lexico->tokens[p->posicao + 1]))) {
        filho(p, no, primaria(p, 0));
    } else if (precedencia(p) == 7 ||
               (precedencia(p) == 8 && !aceita(p, "is") && !aceita(p, "as"))) {
        relacional = 1;
        consumir_operador(p, no);
        filho(p, no, expressao(p, 9));
    } else if (inicia_padrao_objeto(p, NULL) ||
               (aceita(p, "void") && proximo(p, "("))) {
        if (aceita(p, "void")) {
            erro(p, "nome de tipo", "Void invalido em padrao de objeto");
            no->recuperado = 1;
        }
        filho(p, no, tipo_com_caudas(p, 0));
        if (tomar(p, "(")) {
            while (!fim(p) && !aceita(p, ")")) {
                size_t antes = p->posicao;
                if (nome(p) && proximo(p, ":")) {
                    filho(p, no, folha(p, NO_NOME));
                    consumir(p);
                } else tomar(p, ":");
                filho(p, no, padrao(p));
                if (!tomar(p, ",")) break;
                if (p->posicao == antes) break;
            }
            exigir(p, ")", no);
        } else exigir(p, "(", no);
    } else if (strncmp(atual(p)->tipo, "STRING_", 7) == 0 || aceita(p, "#")) {
        filho(p, no, primaria(p, 0));
    } else if (nome(p) && proximo(p, ".")) {
        unsigned partes = 0;
        if (!identificador_de_tipo(p, atual(p))) {
            erro(p, "identificador de tipo", "Prefixo invalido em nome de padrao");
            no->recuperado = 1;
        }
        filho(p, no, folha(p, NO_NOME));
        while (tomar(p, ".")) {
            if (++partes > 2) {
                erro(p, "nome qualificado", "Nome de padrao muito longo");
                no->recuperado = 1;
            }
            if (aceita(p, "new")) {
                filho(p, no, folha(p, NO_NOME));
                if (aceita(p, ".")) {
                    erro(p, "fim do nome qualificado", "New deve ser a ultima parte");
                    no->recuperado = 1;
                }
            } else if (nome(p)) {
                if (proximo(p, ".") && !identificador_de_tipo(p, atual(p))) {
                    erro(p, "identificador de tipo", "Prefixo invalido em nome de padrao");
                    no->recuperado = 1;
                }
                filho(p, no, folha(p, NO_NOME));
            }
            else { exigir(p, "nome", no); break; }
        }
    } else if (numero_invalido(atual(p))) {
        filho(p, no, primaria(p, 0));
    } else if (literal(p) || nome(p) || aceita(p, "_") ||
               aceita(p, "null") || aceita(p, "true") || aceita(p, "false")) {
        filho(p, no, folha(p, literal(p) ? NO_LITERAL : NO_NOME));
    } else {
        erro(p, "padrao", "Padrao esperado");
        no->recuperado = 1;
        if (!fim(p) && !aceita(p, ",") && !aceita(p, ")") &&
            !aceita(p, "]") && !aceita(p, "}") && !aceita(p, ":") &&
            !aceita(p, "=>") && !aceita(p, "case") && !aceita(p, "default"))
            consumir(p);
    }
    if (contexto != PADRAO_EXTERNO && !relacional) {
        if (aceita(p, "as")) {
            consumir_operador(p, no);
            filho(p, no, tipo(p));
        } else if (aceita(p, "?") || aceita(p, "!")) consumir_operador(p, no);
    }
    encerrar(p, no);
    return no;
}

static NoSintatico *padrao_com_precedencia(Parser *p, int minimo, ContextoPadrao contexto) {
    NoSintatico *esq;
    if (!entrar(p)) {
        esq = folha(p, NO_RECUPERADO);
        esq->recuperado = 1;
        return esq;
    }
    esq = padrao_primario(p, contexto);
    while ((aceita(p, "||") && minimo <= 1) ||
           (aceita(p, "&&") && minimo <= 2)) {
        int precedencia_atual = aceita(p, "&&") ? 2 : 1;
        NoSintatico *no = novo(p, NO_PADRAO);
        no->inicio = esq->inicio;
        no->linha = esq->linha;
        filho(p, no, esq);
        marcar_operador(p, no);
        consumir(p);
        filho(p, no, padrao_com_precedencia(p, precedencia_atual + 1, contexto));
        encerrar(p, no);
        esq = no;
    }
    --p->profundidade;
    return esq;
}

static NoSintatico *padrao(Parser *p) {
    return padrao_com_precedencia(p, 1, PADRAO_ANINHADO);
}

static int modificador(Parser *p) {
    return aceita(p, "augment") || aceita(p, "abstract") || aceita(p, "base") ||
           aceita(p, "interface") || aceita(p, "final") ||
           aceita(p, "sealed") || aceita(p, "mixin") ||
           aceita(p, "static") || aceita(p, "external") ||
           aceita(p, "covariant") || aceita(p, "late");
}

static NoSintatico *anotacao(Parser *p) {
    NoSintatico *no = novo(p, NO_ANOTACAO);
    int generica = 0;
    consumir(p);
    if (nome(p)) filho(p, no, folha(p, NO_NOME));
    else exigir(p, "nome de anotacao", no);
    for (;;) {
        if (!generica && aceita(p, "<")) {
            filho(p, no, lista_tipos_com_limites(p, "<", ">", 0));
            generica = 1;
        }
        if (!tomar(p, ".")) break;
        if (nome(p) || aceita(p, "new"))
            filho(p, no, folha(p, NO_NOME));
        else exigir(p, "nome", no);
    }
    if (aceita(p, "(")) filho(p, no, argumentos(p));
    else if (generica) exigir(p, "(", no);
    encerrar(p, no);
    return no;
}

/* Uma declaracao com tipo termina o prefixo com um nome e um delimitador.
   A sonda deixa intactos os tokens e os diagnosticos do parser principal. */
static size_t nome_apos_tipo(Parser *p, int admite_caudas) {
    Parser q = *p;
    Parser *sonda;
    ResultadoSintatico *resultado;
    size_t posicao = p->posicao;
    int falhou;
    if (!aceita(p, "(")) {
        if (!inicia_nome_tipo(p)) return posicao;
        consumir(&q);
        if (!nome(&q) && !aceita(&q, "<") && !aceita(&q, ".") &&
            !aceita(&q, "?") && !aceita(p, "Function")) return posicao;
    }
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) {
        tipo_com_caudas(sonda, admite_caudas);
        if (!resultado->quantidade_erros && nome(sonda) &&
            (admite_caudas || aceita(sonda, "Function"))) {
            size_t candidato = sonda->posicao;
            int acessor = aceita(sonda, "get") || aceita(sonda, "set");
            consumir(sonda);
            if (acessor && nome(sonda)) consumir(sonda);
            if (aceita(sonda, "=>") || aceita(sonda, "{") || aceita(sonda, "(") || aceita(sonda, "<") || aceita(sonda, "=") ||
                aceita(sonda, ",") || aceita(sonda, ";") || aceita(sonda, "in"))
                posicao = candidato;
        }
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return posicao;
}

static int parece_funcao_local_sem_metadados(Parser *p) {
    Parser q = *p;
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou, parece;
    q.posicao = nome_apos_tipo(p, 1);
    if (q.posicao == p->posicao) q.posicao = nome_apos_tipo(p, 0);
    if (!nome(&q)) return 0;
    consumir(&q);
    if (!aceita(&q, "<")) return fecha_parenteses_seguido_de_corpo(&q, 1);
    sonda = criar_sonda(&q);
    resultado = sonda->resultado;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) lista_tipos(sonda, "<", ">");
    parece = !falhou && !resultado->quantidade_erros &&
             fecha_parenteses_seguido_de_corpo(sonda, 1);
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return parece;
}

static int parece_funcao_local(Parser *p) {
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou, parece = 0;
    if (!aceita(p, "@")) return parece_funcao_local_sem_metadados(p);
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) {
        while (aceita(sonda, "@")) anotacao(sonda);
        parece = !resultado->quantidade_erros && parece_funcao_local_sem_metadados(sonda);
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return parece;
}

static int indicio_tipo(Parser *p) {
    Parser q = *p;
    if (aceita(p, "void")) return 1;
    if (!nome(p) || p->gt_pendente) return 0;
    if (p->posicao + 1 < p->lexico->quantidade_tokens) {
        const Token *t = &p->lexico->tokens[p->posicao + 1];
        if (igual_token(p, t, "?")) {
            const Token *depois;
            if (p->posicao + 3 >= p->lexico->quantidade_tokens) return 0;
            consumir(&q);
            consumir(&q);
            if (!nome(&q)) return 0;
            depois = &p->lexico->tokens[p->posicao + 3];
            return igual_token(p, depois, "=") || igual_token(p, depois, ";") ||
                   igual_token(p, depois, ",") || igual_token(p, depois, "(");
        }
        if (igual_token(p, t, "<")) {
            size_t i;
            int nivel = 0;
            for (i = p->posicao + 1; i < p->lexico->quantidade_tokens; ++i) {
                const Token *parte = &p->lexico->tokens[i];
                size_t j;
                if (igual_token(p, parte, "<")) ++nivel;
                else if (parte->tamanho && parte->inicio < p->tamanho &&
                         p->entrada[parte->inicio] == '>') {
                    for (j = 0; j < parte->tamanho &&
                         p->entrada[parte->inicio + j] == '>'; ++j) --nivel;
                    if (nivel <= 0) {
                        if (nivel != 0 || j != parte->tamanho ||
                            i + 1 >= p->lexico->quantidade_tokens) return 0;
                        q.posicao = i + 1;
                        if (aceita(&q, "?")) consumir(&q);
                        return nome(&q);
                    }
                } else if (igual_token(p, parte, ";") ||
                           igual_token(p, parte, "=")) return 0;
            }
            return 0;
        }
        if (igual_token(p, t, "as")) {
            consumir(&q);
            consumir(&q);
            if (nome(&q) || aceita(&q, "(")) return 0;
        }
        q = *p;
        consumir(&q);
        return nome(&q) ||
               igual_token(p, t, "Function") ||
               igual_token(p, t, "get") || igual_token(p, t, "set") ||
               igual_token(p, t, "operator");
    }
    return 0;
}

static int possivel_tipo(Parser *p) {
    return nome_apos_tipo(p, 1) != p->posicao || indicio_tipo(p);
}

static int sondar_tipo_de_parametro(Parser *p, int admite_caudas, int apos_modificador) {
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou, valido;
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    if (apos_modificador) consumir(sonda);
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) tipo_com_caudas(sonda, admite_caudas);
    valido = !falhou && !resultado->quantidade_erros &&
             (admite_caudas ? nome(sonda) || aceita(sonda, "this") || aceita(sonda, "super")
                            : aceita(sonda, "Function") &&
                              (proximo(sonda, "(") || proximo(sonda, "<")));
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static int tipo_antes_de_parametro(Parser *p) {
    Parser q = *p;
    if (!aceita(p, "(")) {
        if (!inicia_nome_tipo(p)) return 0;
        consumir(&q);
        if (!nome(&q) && !aceita(&q, "this") && !aceita(&q, "super") &&
            !aceita(&q, ".") && !aceita(&q, "<") && !aceita(&q, "?") &&
            !aceita(&q, "(")) return 0;
    }
    if (sondar_tipo_de_parametro(p, 1, 0)) return 1;
    /* A palavra Function pode ser o nome de um parametro de funcao. */
    if (sondar_tipo_de_parametro(p, 0, 0)) return 2;
    return 0;
}

static void parametro_formal(Parser *p, NoSintatico *no, int opcional, int nomeado) {
    int modificador = 0, inferido = 0, generico = 0, de_campo, de_super;
    int tardio = 0, covariante = 0, forma_tipo;
    while (aceita(p, "@")) filho(p, no, anotacao(p));
    if (nomeado && aceita(p, "required") &&
        (!proximo(p, "(") || sondar_tipo_de_parametro(p, 1, 1)) &&
        !proximo(p, "<") && !proximo(p, "=") && !proximo(p, ",") &&
        !proximo(p, "}")) consumir(p);
    else if (!nomeado && aceita(p, "required")) {
        Parser q = *p;
        consumir(&q);
        if (nome(&q) || inicia_nome_tipo(&q)) {
            erro(p, "parametro simples", "Required exige parametro nomeado");
            no->recuperado = 1;
            consumir(p);
        }
    }
    if (aceita(p, "covariant") &&
        (!proximo(p, "(") || sondar_tipo_de_parametro(p, 1, 1)) && !proximo(p, "<") &&
        !proximo(p, "=") && !proximo(p, ",") && !proximo(p, ")") &&
        !proximo(p, "]") && !proximo(p, "}")) covariante = tomar(p, "covariant");
    if (aceita(p, "late")) {
        Parser q = *p;
        consumir(&q);
        if (nome(&q) || inicia_nome_tipo(&q) || aceita(&q, "var") || aceita(&q, "final") ||
            (aceita(&q, "(") && sondar_tipo_de_parametro(p, 1, 1))) {
            consumir(p);
            tardio = 1;
            modificador = 1;
        }
    }
    if (aceita(p, "final") || aceita(p, "const") || aceita(p, "var")) {
        inferido = aceita(p, "var");
        tardio = 0;
        modificador = 1;
        consumir(p);
    }
    forma_tipo = tipo_antes_de_parametro(p);
    if (forma_tipo) {
        if (inferido) {
            erro(p, "nome de parametro", "Tipo invalido apos var");
            no->recuperado = 1;
        }
        filho(p, no, tipo_com_caudas(p, forma_tipo == 1));
    } else if (tardio) {
        erro(p, "tipo de parametro", "Tipo ausente apos late");
        no->recuperado = 1;
    }
    de_campo = tomar(p, "this");
    de_super = !de_campo && tomar(p, "super");
    if ((de_campo && covariante) || (de_super && (covariante || modificador))) {
        erro(p, "parametro formal", "Modificador invalido no parametro de construtor");
        no->recuperado = 1;
    }
    if (de_campo || de_super) exigir(p, ".", no);
    if (nome(p)) filho(p, no, folha(p, NO_NOME));
    else exigir(p, "parametro", no);
    if (aceita(p, "<")) {
        generico = 1;
        filho(p, no, lista_tipos(p, "<", ">"));
    }
    if (aceita(p, "(")) {
        if (modificador && !de_campo) {
            erro(p, "parametro simples", "Modificador invalido no parametro de funcao");
            no->recuperado = 1;
        }
        filho(p, no, parametros(p));
        tomar(p, "?");
    } else if (generico) exigir(p, "(", no);
    if (aceita(p, "=") || aceita(p, ":")) {
        if (!opcional || aceita(p, ":")) {
            erro(p, "virgula ou fechamento", "Valor padrao invalido no parametro");
            no->recuperado = 1;
        }
        consumir(p);
        filho(p, no, expressao(p, 1));
    }
}

static NoSintatico *parametros(Parser *p) {
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    NoSintatico *lista = novo(p, NO_PARAMETRO);
    exigir(p, "(", lista);
    while (!fim(p) && !aceita(p, ")")) {
        size_t antes = p->posicao;
        NoSintatico *no = novo(p, NO_PARAMETRO);
        if (aceita(p, "{") &&
            ((proximo(p, "}") &&
              (p->posicao + 2 >= p->lexico->quantidade_tokens ||
               !igual_token(p, &p->lexico->tokens[p->posicao + 2], ")"))) ||
             p->posicao + 1 >= p->lexico->quantidade_tokens)) {
            liberar_rastreado(p, no);
            break;
        }
        if (aceita(p, "[") || aceita(p, "{")) {
            char fecha = aceita(p, "[") ? ']' : '}';
            const char *fecho = fecha == ']' ? "]" : "}";
            consumir(p);
            if (aceita(p, fecho)) {
                erro(p, "parametro", "Grupo de parametros vazio");
                no->recuperado = 1;
            }
            while (!fim(p) && !aceita(p, fecho)) {
                size_t item_antes = p->posicao;
                NoSintatico *item = novo(p, NO_PARAMETRO);
                parametro_formal(p, item, 1, fecha == '}');
                encerrar(p, item);
                filho(p, no, item);
                if (!tomar(p, ",")) break;
                if (p->posicao == item_antes) break;
            }
            exigir(p, fecho, no);
            if (tomar(p, ",")) {
                erro(p, ")", "Grupo opcional deve encerrar a lista de parametros");
                no->recuperado = 1;
            }
        } else {
            parametro_formal(p, no, 0, 0);
        }
        encerrar(p, no);
        filho(p, lista, no);
        if (!tomar(p, ",")) break;
        if (p->posicao == antes) break;
    }
    exigir(p, ")", lista);
    encerrar(p, lista);
    --p->profundidade;
    return lista;
}

static int inicia_padrao_declarado(Parser *p, int inferido);

static int possivel_tipo_declaracao(Parser *p) {
    return possivel_tipo(p) || parece_tipo_registro(p);
}

static NoSintatico *completar_variavel(Parser *p, NoSintatico *no, int tem_tipo,
                                      int local) {
    int constante, covariante, tardio, padrao_declarado = 0;
    while (aceita(p, "@")) filho(p, no, anotacao(p));
    covariante = tomar(p, "covariant");
    tardio = tomar(p, "late");
    if (tardio) tem_tipo = 1;
    constante = aceita(p, "const");
    if (tardio && constante) {
        erro(p, "final, var ou tipo", "late nao permite const");
        no->recuperado = 1;
    }
    if (aceita(p, "var") || aceita(p, "final") || aceita(p, "const")) {
        int inferido = aceita(p, "var");
        consumir(p);
        padrao_declarado = !constante && inicia_padrao_declarado(p, inferido);
        if (!padrao_declarado && possivel_tipo_declaracao(p)) {
            if (inferido) {
                erro(p, "nome da variavel", "Tipo invalido apos var");
                no->recuperado = 1;
            }
            filho(p, no, tipo(p));
        }
    } else if (tem_tipo) filho(p, no, tipo(p));
    if (padrao_declarado || aceita(p, "[") || aceita(p, "{") || aceita(p, "(")) {
        if (constante) {
            erro(p, "var ou final", "Padrao nao permite const");
            no->recuperado = 1;
        } else if (!local || covariante || tardio || !padrao_declarado) {
            erro(p, "declaracao local com var ou final", "Padrao fora de declaracao permitida");
            no->recuperado = 1;
        }
        filho(p, no, padrao_primario(p, PADRAO_EXTERNO));
        exigir(p, "=", no);
        filho(p, no, expressao(p, 1));
        exigir(p, ";", no);
        encerrar(p, no);
        return no;
    }
    do {
        if (nome(p)) filho(p, no, folha(p, NO_NOME));
        else { exigir(p, "nome da variavel", no); break; }
        if (tomar(p, "=")) filho(p, no, expressao(p, 1));
    } while (tomar(p, ","));
    exigir(p, ";", no);
    encerrar(p, no);
    return no;
}

static NoSintatico *variavel(Parser *p, int tem_tipo, int local) {
    return completar_variavel(p, novo(p, NO_VARIAVEL), tem_tipo, local);
}

static NoSintatico *corpo_funcao(Parser *p, NoSintatico *no) {
    ler_corpo_funcao(p, no, 0);
    encerrar(p, no);
    return no;
}

static int marcador_seguido_de_nome(Parser *p, const char *marcador) {
    Parser q = *p;
    if (!tomar(&q, marcador)) return 0;
    return nome(&q);
}

static void nome_de_construtor(Parser *p, NoSintatico *no) {
    if (identificador_de_tipo(p, atual(p)))
        filho(p, no, folha(p, NO_NOME));
    else exigir(p, "nome de tipo", no);
    if (tomar(p, ".")) {
        if (nome(p) || aceita(p, "new")) filho(p, no, folha(p, NO_NOME));
        else exigir(p, "nome do construtor", no);
    }
}

static int assinatura_de_operador(Parser *p) {
    Parser q = *p;
    if (!tomar(&q, "operator")) return 0;
    if (tomar(&q, "<")) return aceita(&q, "(");
    return !aceita(&q, "(") && !aceita(&q, "=") &&
           !aceita(&q, ";") && !aceita(&q, ",");
}

static int nome_de_metodo(Parser *p) {
    Parser q = *p;
    consumir(&q);
    return (aceita(&q, "<") && inicia_funcao_generica(&q, 0, 0)) || (aceita(&q, "(") &&
        nome_apos_tipo(&q, 1) == q.posicao && !parece_tipo_registro(&q));
}

static void lista_de_campos(Parser *p, NoSintatico *no, int admite_valor, int primeiro_lido) {
    no->tipo = NO_VARIAVEL;
    do {
        if (!primeiro_lido) {
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
            else {
                exigir(p, "nome do campo", no);
                break;
            }
        }
        primeiro_lido = 0;
        if (tomar(p, "=")) {
            if (!admite_valor) {
                erro(p, "campo sem inicializador", "Modificador nao permite inicializador de campo");
                no->recuperado = 1;
            }
            filho(p, no, expressao(p, 1));
        }
    } while (tomar(p, ","));
    exigir(p, ";", no);
    encerrar(p, no);
}

static NoSintatico *campo_com_modificador(Parser *p, NoSintatico *no,
                                         int estatico, int externo,
                                         int abstrato, int covariante) {
    int tardio = tomar(p, "late");
    int constante = tomar(p, "const");
    int final = !constante && tomar(p, "final");
    int inferido = !constante && !final && tomar(p, "var");
    /* As produções com covariant usam identifierList, sem inicializador. */
    int admite_valor = !(externo || abstrato || covariante);
    if ((constante && (tardio || !estatico || externo)) ||
        (tardio && (externo || abstrato)) ||
        (covariante && final && (!tardio || externo || abstrato))) {
        erro(p, "modificadores de campo", "Combinacao invalida em campo");
        no->recuperado = 1;
    }
    if ((!constante && !final && !inferido) ||
        ((constante || final) && possivel_tipo_declaracao(p)))
        filho(p, no, tipo(p));
    lista_de_campos(p, no, admite_valor, 0);
    return no;
}

static void operador_declarado(Parser *p, NoSintatico *no) {
    if (operador_simbolo(p)) {
        consumir_operador(p, no);
        return;
    }
    marcar_operador(p, no);
    if (tomar(p, "[")) {
        exigir(p, "]", no);
        tomar(p, "=");
    } else {
        erro(p, "operador declaravel", "Operador invalido");
        no->recuperado = 1;
        if (!fim(p) && !aceita(p, "(") && !aceita(p, ";") && !aceita(p, "}"))
            consumir(p);
    }
    no->operador_fim = pos_fim(p);
    if (no->operador_fim < no->operador_inicio)
        no->operador_fim = no->operador_inicio;
}

static void argumentos_de_construtor(Parser *p, NoSintatico *no) {
    if (tomar(p, ".")) {
        if (nome(p) || aceita(p, "new")) filho(p, no, folha(p, NO_NOME));
        else exigir(p, "nome do construtor", no);
    }
    if (aceita(p, "(")) filho(p, no, argumentos(p));
    else exigir(p, "(", no);
}

static int funcao_com_seta(const NoSintatico *no) {
    return no->tipo == NO_FUNCAO && no->quantidade_filhos >= 2 &&
           no->filhos[no->quantidade_filhos - 1]->tipo != NO_BLOCO;
}

/* Uma seta pode ocorrer dentro de uma expressao completa, por exemplo no
   lado direito de uma atribuicao, num argumento ou entre parenteses. */
static const NoSintatico *seta_em_expressao_condicional(Parser *p, const NoSintatico *no) {
    while (no && no->quantidade_filhos) {
        if (funcao_com_seta(no)) return no;
        if (no->tipo == NO_OPERACAO) {
            if (no->operador_fim - no->operador_inicio == 5 &&
                memcmp(p->entrada + no->operador_inicio, "throw", 5) == 0)
                return NULL;
            if (no->quantidade_filhos == 2) {
                const NoSintatico *direita = seta_em_expressao_condicional(p, no->filhos[1]);
                if (direita) return direita;
            }
            no = no->filhos[0];
        } else if (no->tipo == NO_CASCATA || no->tipo == NO_CONDICIONAL ||
                   no->tipo == NO_ACESSO || no->tipo == NO_CHAMADA) {
            no = no->filhos[0];
        } else return NULL;
    }
    return NULL;
}

static size_t possivel_corpo_de_construtor(Parser *p) {
    Parser q = *p;
    unsigned nivel = 0;
    while (!fim(&q)) {
        if (nivel == 0 && (aceita(&q, ";") || aceita(&q, ",") ||
                           aceita(&q, "}") || aceita(&q, "{"))) break;
        if (aceita(&q, "(") || aceita(&q, "[") || aceita(&q, "{")) ++nivel;
        if (aceita(&q, ")") || aceita(&q, "]") || aceita(&q, "}")) {
            if (!nivel) break;
            --nivel;
            if (!nivel && aceita(&q, ")") &&
                (proximo(&q, "=>") || proximo(&q, "{") ||
                 proximo(&q, "async") || proximo(&q, "sync")))
                return q.posicao + 1;
        }
        consumir(&q);
    }
    return 0;
}

static size_t limite_do_inicializador(Parser *p) {
    size_t candidato = possivel_corpo_de_construtor(p);
    Parser *sonda;
    ResultadoSintatico *resultado;
    int falhou;
    size_t limite = 0;
    if (!candidato) return 0;
    sonda = criar_sonda(p);
    resultado = sonda->resultado;
    falhou = setjmp(sonda->falha_alocacao);
    if (!falhou) {
        NoSintatico *valor = expressao_embutida(sonda);
        const NoSintatico *seta = seta_em_expressao_condicional(p, valor);
        if (seta) {
            Parser q = *p;
            q.posicao = posicao_do_token(p, seta->filhos[seta->quantidade_filhos - 2]->inicio);
            if (q.posicao < p->lexico->quantidade_tokens)
                limite = depois_dos_parenteses(&q);
        } else if (resultado->quantidade_erros ||
                   !(aceita(sonda, ";") || aceita(sonda, ",") ||
                     aceita(sonda, "{") || aceita(sonda, "=>") ||
                     aceita(sonda, "async") || aceita(sonda, "sync"))) {
            limite = candidato;
        }
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return limite;
}

static void argumentos_de_assert(Parser *p, NoSintatico *no) {
    exigir(p, "(", no);
    filho(p, no, expressao_embutida(p));
    if (tomar(p, ",") && !aceita(p, ")")) {
        filho(p, no, expressao_embutida(p));
        tomar(p, ",");
    }
    exigir(p, ")", no);
}

static int inicializadores(Parser *p, NoSintatico *no, int admite_corpo) {
    if (aceita(p, "this") && proximo(p, "(")) {
        NoSintatico *redirecao = novo(p, NO_REDIRECIONAMENTO);
        filho(p, redirecao, folha(p, NO_NOME));
        argumentos_de_construtor(p, redirecao);
        encerrar(p, redirecao);
        filho(p, no, redirecao);
        return 1;
    }
    int primeiro = 1;
    do {
        NoSintatico *ini = novo(p, NO_INICIALIZADOR);
        if (aceita(p, "super")) {
            filho(p, ini, folha(p, NO_NOME));
            argumentos_de_construtor(p, ini);
        } else if (tomar(p, "assert")) {
            argumentos_de_assert(p, ini);
        } else {
            int de_campo = 0;
            if (aceita(p, "this")) {
                filho(p, ini, folha(p, NO_NOME));
                exigir(p, ".", ini);
                de_campo = 1;
            }
            if (nome(p) || (de_campo && aceita(p, "new"))) {
                int apenas_construtor = aceita(p, "new");
                filho(p, ini, folha(p, NO_NOME));
                if (primeiro && de_campo && aceita(p, "(")) {
                    ini->tipo = NO_REDIRECIONAMENTO;
                    filho(p, ini, argumentos(p));
                    encerrar(p, ini);
                    filho(p, no, ini);
                    return 1;
                }
                if (apenas_construtor) exigir(p, "nome do campo", ini);
            } else exigir(p, "nome do campo", ini);
            if (aceita(p, "=")) {
                marcar_operador(p, ini);
                consumir(p);
                size_t limite_anterior = p->seta_limite;
                int contexto_anterior = p->em_inicializador;
                NoSintatico *valor;
                p->em_inicializador = 1;
                /* A funcao aparente pode ser o corpo do construtor. */
                if (admite_corpo) {
                    size_t limite = limite_do_inicializador(p);
                    if (limite) p->seta_limite = limite;
                }
                valor = expressao_embutida(p);
                p->seta_limite = limite_anterior;
                p->em_inicializador = contexto_anterior;
                if (seta_em_expressao_condicional(p, valor) ||
                    (valor->tipo == NO_ATRIBUICAO && valor->quantidade_filhos &&
                     valor->filhos[0]->tipo == NO_PADRAO)) {
                    erro(p, "expressao de inicializador", "Expressao invalida em inicializador");
                    ini->recuperado = 1;
                }
                filho(p, ini, valor);
            } else {
                exigir(p, "=", ini);
                if (aceita(p, "(")) filho(p, ini, argumentos(p));
            }
        }
        encerrar(p, ini);
        filho(p, no, ini);
        primeiro = 0;
    } while (tomar(p, ","));
    return 0;
}

static NoSintatico *funcao_ou_membro(Parser *p, const Token *dono) {
    int membro = dono != NULL;
    NoSintatico *no = novo(p, membro ? NO_MEMBRO : NO_FUNCAO);
    int getter = 0, setter = 0, externo = 0, tem_tipo = 0, admite_caudas = 1;
    int estatico = 0, abstrato = 0, covariante = 0, constante, factory;
    int construtor, nome_do_dono, tipo_generico = 0;
    size_t modificadores = 0;
    while (aceita(p, "@")) filho(p, no, anotacao(p));
    while ((aceita(p, "augment") || aceita(p, "static") || aceita(p, "external") ||
           aceita(p, "abstract") || aceita(p, "covariant")) &&
           !nome_de_metodo(p)) {
        if (aceita(p, "external")) {
            if (externo || estatico || abstrato || covariante) no->recuperado = 1;
            externo = 1;
        } else if (aceita(p, "static")) {
            if (estatico || abstrato || covariante) no->recuperado = 1;
            estatico = 1;
        } else if (aceita(p, "abstract")) {
            if (estatico || externo || abstrato || covariante) no->recuperado = 1;
            abstrato = 1;
        } else if (aceita(p, "covariant")) {
            if (estatico || covariante) no->recuperado = 1;
            covariante = 1;
        } else if (modificadores) no->recuperado = 1;
        ++modificadores;
        consumir(p);
    }
    if (!membro && (estatico || abstrato || covariante)) no->recuperado = 1;
    if (no->recuperado)
        erro(p, "modificadores permitidos", "Modificadores de declaracao invalidos");
    constante = membro && aceita(p, "const") && !estatico;
    if (constante) consumir(p);
    factory = marcador_seguido_de_nome(p, "factory") && tomar(p, "factory");
    if (factory && !membro) {
        erro(p, "declaracao superior", "Factory fora de declaracao de tipo");
        no->recuperado = 1;
    }
    if (!constante && !factory && (aceita(p, "late") || aceita(p, "final") ||
        aceita(p, "const") || aceita(p, "var")) &&
        !(aceita(p, "late") && nome_de_metodo(p))) {
        if (membro || externo)
            return campo_com_modificador(p, no, estatico, externo, abstrato, covariante);
        no->tipo = NO_VARIAVEL;
        return completar_variavel(p, no, 0, 0);
    }
    nome_do_dono = membro && dono->tamanho == atual(p)->tamanho &&
        memcmp(p->entrada + dono->inicio, p->entrada + atual(p)->inicio, dono->tamanho) == 0;
    construtor = constante || factory || (membro && !estatico &&
        identificador_de_tipo(p, atual(p)) &&
        (proximo(p, ".") || (nome_do_dono && proximo(p, "("))));
    if (construtor) {
        /* Um nome qualificado seguido por outro nome e um tipo de retorno. */
        if (!constante && !factory && proximo(p, ".") &&
            (nome_apos_tipo(p, 1) != p->posicao || nome_apos_tipo(p, 0) != p->posicao))
            construtor = 0;
    }
    if (construtor) {
        no->tipo = factory ? NO_FACTORY : NO_CONSTRUTOR;
        nome_de_construtor(p, no);
    } else {
        if (!marcador_seguido_de_nome(p, "get") && !marcador_seguido_de_nome(p, "set")) {
            if (nome_apos_tipo(p, 1) != p->posicao) tem_tipo = 1;
            else if (nome_apos_tipo(p, 0) != p->posicao) {
                tem_tipo = 1;
                admite_caudas = 0;
            } else tem_tipo = indicio_tipo(p) || parece_tipo_registro(p);
        }
        if (tem_tipo) filho(p, no, tipo_com_caudas(p, admite_caudas));
        if (marcador_seguido_de_nome(p, "get")) {
            consumir(p);
            getter = 1;
        } else if (marcador_seguido_de_nome(p, "set")) {
            consumir(p);
            setter = 1;
        }
        if (!getter && !setter && assinatura_de_operador(p)) {
            consumir(p);
            no->tipo = NO_OPERADOR;
            operador_declarado(p, no);
            if (!membro || estatico) {
                erro(p, "operador de instancia", "Operador fora de membro de instancia");
                no->recuperado = 1;
            }
        } else if (nome(p)) {
            filho(p, no, folha(p, NO_NOME));
        } else {
            exigir(p, "nome da declaracao", no);
        }
        if (!getter && !setter && no->tipo != NO_OPERADOR && aceita(p, "<")) {
            tipo_generico = 1;
            filho(p, no, lista_tipos(p, "<", ">"));
        }
    }
    if ((getter || setter || construtor || no->tipo == NO_OPERADOR || aceita(p, "(")) &&
        (abstrato || covariante || (estatico && construtor))) {
        erro(p, "modificadores da assinatura", "Modificador invalido na assinatura");
        no->recuperado = 1;
    }
    if (getter) {
        if (externo && !aceita(p, ";")) {
            erro(p, ";", "Declaracao external nao permite corpo");
            no->recuperado = 1;
        }
        return corpo_funcao(p, no);
    }
    if (aceita(p, "(")) {
        filho(p, no, parametros(p));
        if (aceita(p, "=") && membro) {
            NoSintatico *redirecao = novo(p, NO_REDIRECIONAMENTO);
            marcar_operador(p, redirecao);
            consumir(p);
            if (!factory || externo) {
                erro(p, "corpo de membro", "Redirecionamento com = exige factory sem external");
                no->recuperado = 1;
            }
            designacao_construtor(p, redirecao);
            encerrar(p, redirecao);
            filho(p, no, redirecao);
            if (aceita(p, "(")) {
                erro(p, ";", "Factory redirecionada nao permite argumentos");
                no->recuperado = 1;
                filho(p, no, argumentos(p));
            }
            exigir(p, ";", no);
            encerrar(p, no);
            return no;
        }
        if (tomar(p, ":")) {
            int redirecionado;
            if (membro && !factory && !tem_tipo && !estatico && !setter &&
                no->tipo == NO_MEMBRO && no->quantidade_filhos >= 2 &&
                no_identificador_de_tipo(p, no->filhos[no->quantidade_filhos - 2]))
                no->tipo = NO_CONSTRUTOR;
            if (no->tipo != NO_CONSTRUTOR || externo) {
                erro(p, "corpo de membro", "Inicializador exige construtor generativo sem external");
                no->recuperado = 1;
            }
            redirecionado = inicializadores(p, no, !constante && !externo);
            if (redirecionado && tomar(p, ",")) {
                erro(p, ";", "Redirecionamento nao permite outros inicializadores");
                no->recuperado = 1;
                inicializadores(p, no, !constante && !externo);
            }
            if (redirecionado || constante) {
                exigir(p, ";", no);
                encerrar(p, no);
                return no;
            }
        }
        if (constante && !factory && !aceita(p, ";")) {
            erro(p, ";", "Construtor constante generativo nao permite corpo");
            no->recuperado = 1;
        }
        if (externo && !aceita(p, ";")) {
            erro(p, ";", "Declaracao external nao permite corpo");
            no->recuperado = 1;
        }
        return corpo_funcao(p, no);
    }
    if (setter || construtor || tipo_generico || no->tipo == NO_OPERADOR) {
        exigir(p, "(", no);
        tomar(p, ";");
        encerrar(p, no);
        return no;
    }
    if (!tem_tipo) exigir(p, "tipo ou lista de parametros", no);
    lista_de_campos(p, no, !(externo || abstrato || covariante), 1);
    return no;
}

static int inicia_declaracao_de_tipo(Parser *p);

static int palavra_de_diretiva(const Parser *p) {
    return aceita(p, "import") || aceita(p, "export") ||
           aceita(p, "library") || aceita(p, "part");
}

typedef enum {
    DIRETIVA_BIBLIOTECA, DIRETIVA_IMPORT, DIRETIVA_EXPORT,
    DIRETIVA_PART, DIRETIVA_PART_OF, DIRETIVA_AUGMENT_LIBRARY
} TipoDiretiva;

static NoSintatico *diretiva(Parser *p, ItemUnidade *item) {
    NoSintatico *no = novo(p, NO_DIRETIVA);
    TipoDiretiva tipo = DIRETIVA_BIBLIOTECA;
    int fase = 0, prefixo_visto = 0;
    int augmentada, importacao_augmentada = 0;
    while (aceita(p, "@")) filho(p, no, anotacao(p));
    augmentada = tomar(p, "augment");
    if (tomar(p, "library")) {
        if (augmentada) tipo = DIRETIVA_AUGMENT_LIBRARY;
    } else if (tomar(p, "import")) tipo = DIRETIVA_IMPORT;
    else if (tomar(p, "export")) tipo = DIRETIVA_EXPORT;
    else if (tomar(p, "part")) tipo = tomar(p, "of") ? DIRETIVA_PART_OF : DIRETIVA_PART;
    else exigir(p, "diretiva", no);
    switch (tipo) {
        case DIRETIVA_IMPORT: case DIRETIVA_EXPORT:
            *item = UNIDADE_IMPORTACAO_EXPORTACAO; break;
        case DIRETIVA_PART: *item = UNIDADE_DIRETIVA_PARTE; break;
        case DIRETIVA_PART_OF: *item = UNIDADE_PARTE; break;
        case DIRETIVA_BIBLIOTECA: case DIRETIVA_AUGMENT_LIBRARY:
            *item = UNIDADE_BIBLIOTECA; break;
    }
    if (tipo == DIRETIVA_IMPORT) importacao_augmentada = tomar(p, "augment");
    if (augmentada && tipo != DIRETIVA_AUGMENT_LIBRARY) {
        erro(p, "library", "augment fora de lugar");
        no->recuperado = 1;
    }
    if (tipo == DIRETIVA_BIBLIOTECA && nome(p)) {
        filho(p, no, folha(p, NO_NOME));
        while (tomar(p, ".")) {
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
            else exigir(p, "nome", no);
        }
    } else if (tipo != DIRETIVA_BIBLIOTECA &&
               strncmp(atual(p)->tipo, "STRING_", 7) == 0) {
        filho(p, no, string_literal(p));
    } else if (tipo != DIRETIVA_BIBLIOTECA || !aceita(p, ";"))
        exigir(p, tipo == DIRETIVA_BIBLIOTECA ? "nome" : "URI", no);
    while (!fim(p) && !aceita(p, ";")) {
        size_t antes = p->posicao;
        if (aceita(p, "if")) {
            if ((tipo != DIRETIVA_IMPORT && tipo != DIRETIVA_EXPORT && tipo != DIRETIVA_PART) ||
                importacao_augmentada || fase != 0) {
                erro(p, "URI configuravel", "Condicao fora de lugar");
                no->recuperado = 1;
            }
            consumir(p);
            exigir(p, "(", no);
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
            else exigir(p, "identificador de configuracao", no);
            while (tomar(p, ".")) {
                if (nome(p)) filho(p, no, folha(p, NO_NOME));
                else exigir(p, "identificador de configuracao", no);
            }
            if (tomar(p, "==")) {
                if (strncmp(atual(p)->tipo, "STRING_", 7) == 0)
                    filho(p, no, string_literal(p));
                else exigir(p, "string", no);
            }
            if (!fim(p) && !aceita(p, ")")) {
                erro(p, ")", "Condicao de URI invalida");
                no->recuperado = 1;
                while (!fim(p) && !aceita(p, ")") && !aceita(p, ";"))
                    consumir(p);
            }
            exigir(p, ")", no);
            if (strncmp(atual(p)->tipo, "STRING_", 7) == 0)
                filho(p, no, string_literal(p));
            else exigir(p, "URI", no);
        } else if (aceita(p, "deferred") || aceita(p, "as")) {
            int diferido = tomar(p, "deferred");
            if (tipo != DIRETIVA_IMPORT || importacao_augmentada ||
                fase > 1 || prefixo_visto) {
                erro(p, "prefixo de importacao",
                     diferido ? "deferred fora de lugar" : "as fora de lugar");
                no->recuperado = 1;
            }
            fase = 1;
            prefixo_visto = 1;
            exigir(p, "as", no);
            if (identificador_de_tipo(p, atual(p))) filho(p, no, folha(p, NO_NOME));
            else {
                exigir(p, "prefixo", no);
                if (nome(p)) consumir(p);
            }
        } else if (aceita(p, "show") || aceita(p, "hide")) {
            if ((tipo != DIRETIVA_IMPORT && tipo != DIRETIVA_EXPORT) ||
                importacao_augmentada) {
                erro(p, ";", "Combinador fora de lugar");
                no->recuperado = 1;
            }
            fase = 2;
            consumir(p);
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
            else exigir(p, "nome", no);
            while (tomar(p, ",")) {
                if (nome(p)) filho(p, no, folha(p, NO_NOME));
                else exigir(p, "nome", no);
            }
        } else {
            if (aceita(p, "@") || aceita(p, "void") || aceita(p, "var") ||
                aceita(p, "const") || aceita(p, "final") || aceita(p, "typedef") ||
                palavra_de_diretiva(p) || inicia_declaracao_de_tipo(p) ||
                possivel_tipo_declaracao(p)) break;
            erro(p, ";", "Elemento de diretiva inesperado");
            no->recuperado = 1;
            consumir(p);
        }
        if (p->posicao == antes) break;
    }
    exigir(p, ";", no);
    encerrar(p, no);
    return no;
}

static void tipos_de_heranca(Parser *p, NoSintatico *no, int lista) {
    do {
        if (aceita(p, "void") || !inicia_nome_tipo(p)) {
            exigir(p, "nome de tipo", no);
            return;
        }
        filho(p, no, tipo_com_caudas(p, 0));
        if (p->entrada[pos_fim(p) - 1] == '?') {
            erro(p, "tipo sem ?", "Tipo anulavel em clausula de heranca");
            no->recuperado = 1;
        }
    } while (lista && tomar(p, ","));
}

static NoSintatico *representacao(Parser *p) {
    NoSintatico *no = novo(p, NO_REPRESENTACAO);
    if (tomar(p, ".")) {
        if (nome(p) || aceita(p, "new")) filho(p, no, folha(p, NO_NOME));
        else exigir(p, "nome do construtor", no);
    }
    exigir(p, "(", no);
    while (aceita(p, "@")) filho(p, no, anotacao(p));
    filho(p, no, tipo(p));
    if (nome(p)) filho(p, no, folha(p, NO_NOME));
    else exigir(p, "nome da representacao", no);
    exigir(p, ")", no);
    encerrar(p, no);
    return no;
}

static void pular_metadados(Parser *q) {
    while (tomar(q, "@")) {
        unsigned nivel;
        if (nome(q)) consumir(q);
        for (;;) {
            if (tomar(q, "<")) {
                nivel = 1;
                while (!fim(q) && nivel) {
                    const Token *t = atual(q);
                    size_t k;
                    if (aceita(q, "<")) ++nivel;
                    else if (t->tamanho && t->inicio + t->tamanho <= q->tamanho) {
                        for (k = 0; k < t->tamanho &&
                             q->entrada[t->inicio + k] == '>'; ++k)
                            if (nivel) --nivel;
                    }
                    consumir(q);
                }
            }
            if (!tomar(q, ".")) break;
            if (nome(q) || aceita(q, "new")) consumir(q);
            else break;
        }
        if (tomar(q, "(")) {
            nivel = 1;
            while (!fim(q) && nivel) {
                if (aceita(q, "(")) ++nivel;
                if (aceita(q, ")")) --nivel;
                consumir(q);
            }
        }
    }
}

static int inicia_declaracao_de_tipo(Parser *p) {
    Parser q = *p;
    pular_metadados(&q);
    while (modificador(&q) && (!aceita(&q, "mixin") || proximo(&q, "class")))
        consumir(&q);
    if (aceita(&q, "class") || aceita(&q, "enum") || aceita(&q, "typedef")) return 1;
    if (tomar(&q, "mixin")) return identificador_de_tipo(&q, atual(&q));
    if (tomar(&q, "extension")) return aceita(&q, "<") ||
                                      identificador_de_tipo(&q, atual(&q));
    return 0;
}

static NoSintatico *classe(Parser *p) {
    NoSintatico *no = novo(p, NO_CLASSE);
    int augmentada, abstrata, mixin_class = 0, selada;
    const char *modificador_classe = NULL;
    const Token *dono;

    while (aceita(p, "@")) filho(p, no, anotacao(p));
    augmentada = tomar(p, "augment");
    selada = tomar(p, "sealed");
    abstrata = !selada && tomar(p, "abstract");
    if (!selada && (aceita(p, "base") || aceita(p, "interface") || aceita(p, "final"))) {
        modificador_classe = aceita(p, "base") ? "base" :
                             aceita(p, "interface") ? "interface" : "final";
        consumir(p);
    }
    if (aceita(p, "mixin") && proximo(p, "class"))
        mixin_class = tomar(p, "mixin");
    if (tomar(p, "class")) no->tipo = NO_CLASSE;
    else if (tomar(p, "mixin")) no->tipo = NO_MIXIN;
    else if (tomar(p, "enum")) no->tipo = NO_ENUM;
    else if (tomar(p, "extension"))
        no->tipo = tomar(p, "type") ? NO_EXTENSAO_TIPO : NO_EXTENSAO;
    else {
        exigir(p, "declaracao de tipo", no);
        while (!fim(p) && !aceita(p, "{") && !aceita(p, ";") && !aceita(p, "}"))
            consumir(p);
    }
    if ((no->tipo == NO_MIXIN && (selada || abstrata ||
         (modificador_classe && strcmp(modificador_classe, "base") != 0))) ||
        (no->tipo != NO_CLASSE && no->tipo != NO_MIXIN &&
         (selada || abstrata || modificador_classe))) {
        erro(p, "modificadores permitidos", "Combinacao de modificadores invalida");
        no->recuperado = 1;
    }
    if (no->tipo == NO_EXTENSAO_TIPO && !augmentada) tomar(p, "const");
    dono = atual(p);
    if (no->tipo == NO_EXTENSAO && aceita(p, "on") && !augmentada) {
        Parser q = *p;
        consumir(&q);
        if (aceita(&q, "<") ||
            (tomar(&q, "on") && (inicia_nome_tipo(&q) || aceita(&q, "("))))
            filho(p, no, folha(p, NO_NOME));
    } else if (identificador_de_tipo(p, atual(p)))
        filho(p, no, folha(p, NO_NOME));
    else if (no->tipo != NO_EXTENSAO || augmentada) exigir(p, "nome", no);
    if (aceita(p, "<")) filho(p, no, lista_tipos(p, "<", ">"));
    if (no->tipo == NO_CLASSE && tomar(p, "=")) {
        no->tipo = NO_APLICACAO_MIXIN;
        if (augmentada) {
            erro(p, "corpo de classe", "Aplicacao de mixin nao permite augment");
            no->recuperado = 1;
        }
        tipos_de_heranca(p, no, 0);
        exigir(p, "with", no);
        tipos_de_heranca(p, no, 1);
        if (tomar(p, "implements")) tipos_de_heranca(p, no, 1);
        exigir(p, ";", no);
        encerrar(p, no);
        return no;
    }
    if (mixin_class && (selada ||
        (modificador_classe && strcmp(modificador_classe, "base") != 0))) {
        erro(p, "modificadores permitidos", "Modificadores invalidos em mixin class");
        no->recuperado = 1;
    }
    if (no->tipo == NO_EXTENSAO_TIPO && !augmentada)
        filho(p, no, representacao(p));
    if (no->tipo == NO_CLASSE && tomar(p, "extends")) tipos_de_heranca(p, no, 0);
    if ((no->tipo == NO_CLASSE || no->tipo == NO_ENUM) && tomar(p, "with"))
        tipos_de_heranca(p, no, 1);
    if (no->tipo == NO_MIXIN && tomar(p, "on")) tipos_de_heranca(p, no, 1);
    if (no->tipo == NO_EXTENSAO && !augmentada) {
        exigir(p, "on", no);
        filho(p, no, tipo(p));
    }
    if (no->tipo != NO_EXTENSAO && tomar(p, "implements")) tipos_de_heranca(p, no, 1);
    if (!aceita(p, "{") && !aceita(p, ";")) {
        exigir(p, "{", no);
        while (!fim(p) && !aceita(p, "{") && !aceita(p, ";") && !aceita(p, "}") &&
               !inicia_declaracao_de_tipo(p))
            consumir(p);
    }
    if (tomar(p, ";")) {
        erro(p, "{", "Corpo da declaracao ausente");
        no->recuperado = 1;
        encerrar(p, no);
        return no;
    }
    if (!tomar(p, "{")) {
        exigir(p, "{", no);
        encerrar(p, no);
        return no;
    }
    if (no->tipo == NO_ENUM) {
        size_t entradas = 0;
        while ((nome(p) || aceita(p, "@")) && !inicia_declaracao_de_tipo(p)) {
            NoSintatico *item = novo(p, NO_ENTRADA_ENUM);
            int argumentos_obrigatorios;
            while (aceita(p, "@")) filho(p, item, anotacao(p));
            if (marcador_seguido_de_nome(p, "augment")) consumir(p);
            if (nome(p)) filho(p, item, folha(p, NO_NOME));
            else exigir(p, "nome da entrada", item);
            argumentos_obrigatorios = aceita(p, "<");
            if (argumentos_obrigatorios)
                filho(p, item, lista_tipos_com_limites(p, "<", ">", 0));
            if (tomar(p, ".")) {
                argumentos_obrigatorios = 1;
                if (nome(p) || aceita(p, "new"))
                    filho(p, item, folha(p, NO_NOME));
                else exigir(p, "construtor", item);
            }
            if (aceita(p, "(")) filho(p, item, argumentos(p));
            else if (argumentos_obrigatorios) exigir(p, "(", item);
            encerrar(p, item);
            filho(p, no, item);
            ++entradas;
            if (!tomar(p, ",")) break;
            if (aceita(p, ";") || aceita(p, "}")) break;
        }
        if (!entradas) exigir(p, "entrada de enum", no);
        if (!aceita(p, "}")) exigir(p, ";", no);
    }
    while (!fim(p) && !aceita(p, "}")) {
        size_t antes = p->posicao;
        if (inicia_declaracao_de_tipo(p)) break;
        filho(p, no, declaracao(p, dono, NULL));
        if (p->posicao == antes) consumir(p);
    }
    exigir(p, "}", no);
    encerrar(p, no);
    return no;
}

static NoSintatico *declaracao(Parser *p, const Token *dono, ItemUnidade *item) {
    int membro = dono != NULL;
    NoSintatico *no;
    Parser q = *p;
    pular_metadados(&q);
    while (modificador(&q) && (!aceita(&q, "mixin") || proximo(&q, "class")))
        consumir(&q);
    if (!membro && palavra_de_diretiva(&q) &&
        !proximo(&q, "(") && !proximo(&q, "<")) return diretiva(p, item);
    if (!membro && (aceita(&q, "class") || aceita(&q, "mixin") ||
        aceita(&q, "enum") || aceita(&q, "extension")) && !nome_de_metodo(&q))
        return classe(p);
    if (!membro && aceita(&q, "typedef") && !nome_de_metodo(&q)) {
        no = novo(p, NO_TYPEDEF);
        while (aceita(p, "@")) filho(p, no, anotacao(p));
        tomar(p, "augment");
        exigir(p, "typedef", no);
        {
            int admite_caudas = nome_apos_tipo(p, 1) != p->posicao;
            int tem_retorno = admite_caudas || nome_apos_tipo(p, 0) != p->posicao;
            if (tem_retorno) filho(p, no, tipo_com_caudas(p, admite_caudas));
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
            else exigir(p, "nome", no);
            if (aceita(p, "<")) filho(p, no, lista_tipos(p, "<", ">"));
            if (!tem_retorno && tomar(p, "=")) filho(p, no, tipo(p));
            else if (aceita(p, "(")) filho(p, no, parametros(p));
            else exigir(p, tem_retorno ? "(" : "= ou (", no);
        }
        exigir(p, ";", no);
        encerrar(p, no);
        return no;
    }
    if (!membro && (aceita(p, "var") || aceita(p, "final") ||
        aceita(p, "const") || (aceita(p, "late") && !nome_de_metodo(p))))
        return variavel(p, 0, 0);
    if (nome(p) || inicia_nome_tipo(p) || parece_tipo_registro(p) ||
        aceita(p, "static") ||
        aceita(p, "external") || aceita(p, "factory") ||
        (membro && (aceita(p, "const") || aceita(p, "var") || aceita(p, "final"))) ||
        aceita(p, "get") || aceita(p, "set") || aceita(p, "@"))
        return funcao_ou_membro(p, dono);
    no = novo(p, NO_RECUPERADO);
    erro(p, membro ? "membro" : "declaracao superior", "Declaracao esperada");
    no->recuperado = 1;
    while (!fim(p) && !aceita(p, ";") && !aceita(p, "}") &&
           !(membro && (nome(p) || inicia_nome_tipo(p) || aceita(p, "@") ||
                        aceita(p, "var") || aceita(p, "final") || aceita(p, "const") ||
                        inicia_declaracao_de_tipo(p)))) consumir(p);
    tomar(p, ";");
    encerrar(p, no);
    return no;
}

static size_t separador_for_in(const Parser *p) {
    Parser q = *p;
    size_t nivel = 0;
    while (!fim(&q)) {
        if (strncmp(atual(&q)->tipo, "STRING_", 7) == 0) {
            consumir(&q);
            continue;
        }
        if (!nivel) {
            if (aceita(&q, "in")) return q.posicao;
            if (aceita(&q, ";")) break;
        }
        if (aceita(&q, "(") || aceita(&q, "[") || aceita(&q, "{") ||
            aceita(&q, "${")) ++nivel;
        else if (aceita(&q, ")") || aceita(&q, "]") || aceita(&q, "}")) {
            if (!nivel) break;
            --nivel;
        }
        consumir(&q);
    }
    return 0;
}

static int inicia_padrao_declarado(Parser *p, int inferido) {
    size_t abertura;
    if (aceita(p, "(")) return inferido || !parece_tipo_registro(p);
    if (aceita(p, "[") || aceita(p, "{") || argumentos_tipo_em_padrao(p)) return 1;
    if (!inicia_padrao_objeto(p, &abertura)) return 0;
    if (!inferido && aceita(p, "Function")) {
        Parser q = *p;
        q.posicao = abertura;
        return !parece_tipo_registro(&q);
    }
    return 1;
}

static void prefixo_for_in(Parser *p, NoSintatico *no, size_t separador) {
    NoSintatico *var, *alvo = NULL;
    if (nome(p) && proximo(p, "in")) {
        filho(p, no, folha(p, NO_NOME));
        return;
    }
    var = novo(p, NO_VARIAVEL);
    while (aceita(p, "@")) filho(p, var, anotacao(p));
    int covariante = tomar(p, "covariant");
    int tardio = tomar(p, "late");
    int inferido = tomar(p, "var");
    int padrao_permitido = (inferido || aceita(p, "final")) && !covariante && !tardio;
    int tipo_opcional = !inferido && (tomar(p, "final") || (!tardio && tomar(p, "const")));
    if (padrao_permitido && inicia_padrao_declarado(p, inferido)) {
        alvo = padrao_primario(p, PADRAO_EXTERNO);
    } else {
        if (!inferido && !(tipo_opcional && nome(p) && proximo(p, "in")) &&
            (inicia_nome_tipo(p) || parece_tipo_registro(p)))
            filho(p, var, tipo(p));
        if (nome(p)) alvo = folha(p, NO_NOME);
    }
    filho(p, var, alvo);
    if (p->posicao != separador || !alvo) {
        erro(p, "identificador ou declaracao", "Variavel de for-in invalida");
        var->recuperado = 1;
        while (p->posicao < separador) consumir(p);
    }
    encerrar(p, var);
    filho(p, no, var);
}

static int inicia_variavel_local(Parser *p) {
    Parser q = *p;
    if (aceita(p, "var") || aceita(p, "final")) return 1;
    if (tomar(&q, "late"))
        return aceita(&q, "var") || aceita(&q, "final") || aceita(&q, "const") ||
               nome_apos_tipo(&q, 1) != q.posicao;
    if (tomar(&q, "const"))
        return (nome(&q) && (proximo(&q, "=") || proximo(&q, ";") ||
                            proximo(&q, ","))) || nome_apos_tipo(&q, 1) != q.posicao;
    return 0;
}

static NoSintatico *cabecalho_for(Parser *p, NoSintatico *no) {
    if (aceita(p, "await")) {
        marcar_operador(p, no);
        consumir(p);
    }
    consumir(p); /* for */
    exigir(p, "(", no);
    size_t separador = separador_for_in(p);
    if (separador) {
        prefixo_for_in(p, no, separador);
        exigir(p, "in", no);
        filho(p, no, expressao_embutida(p));
        exigir(p, ")", no);
        return no;
    }
    if (!aceita(p, ";")) {
        if (inicia_variavel_local(p) || aceita(p, "@") || possivel_tipo_declaracao(p) ||
            (aceita(p, "covariant") &&
             (proximo(p, "var") || proximo(p, "final") ||
              proximo(p, "const") || proximo(p, "late")))) {
            int cascatas = p->sem_cascata;
            unsigned condicionais = p->condicionais_sem_dois_pontos;
            p->sem_cascata = 0;
            p->condicionais_sem_dois_pontos = 0;
            filho(p, no, variavel(p, 1, 1));
            p->sem_cascata = cascatas;
            p->condicionais_sem_dois_pontos = condicionais;
        } else {
            filho(p, no, expressao_embutida(p));
            exigir(p, ";", no);
        }
    } else consumir(p);
    if (!aceita(p, ";")) filho(p, no, expressao_embutida(p));
    exigir(p, ";", no);
    if (!aceita(p, ")")) {
        do { filho(p, no, expressao_embutida(p)); } while (tomar(p, ","));
    }
    exigir(p, ")", no);
    return no;
}

static int inicia_caso_switch(Parser *p) {
    Parser q = *p;
    while (nome(&q) && proximo(&q, ":")) {
        consumir(&q);
        consumir(&q);
    }
    return aceita(&q, "case") || aceita(&q, "default");
}

static int sondar_comando(Parser *p, int bloco_obrigatorio) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    int falhou = setjmp(sonda->falha_alocacao);
    int valido = 0;
    if (!falhou) {
        if (bloco_obrigatorio) bloco(sonda);
        else comando(sonda);
        valido = !resultado->quantidade_erros && sonda->posicao > p->posicao;
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static int sondar_colecao_com_chaves(Parser *p, size_t depois) {
    Parser *sonda = criar_sonda(p);
    ResultadoSintatico *resultado = sonda->resultado;
    int falhou = setjmp(sonda->falha_alocacao);
    int valido = 0;
    if (!falhou) {
        colecao(sonda, "}");
        valido = !resultado->quantidade_erros && sonda->posicao == depois;
    }
    liberar_sonda(sonda, resultado);
    if (falhou) longjmp(p->falha_alocacao, 1);
    return valido;
}

static int chaves_iniciam_expressao(Parser *p) {
    Parser q = *p;
    unsigned chaves = 0;
    do {
        if (strcmp(atual(&q)->tipo, "DELIMITADOR") == 0) {
            if (aceita(&q, "{")) ++chaves;
            else if (aceita(&q, "}")) --chaves;
        }
        consumir(&q);
    } while (chaves && !fim(&q));
    if (chaves) return 0;
    if (aceita(&q, "=") && padrao_seguido_atribuicao(p)) return 1;
    if (!aceita(&q, ";") && !aceita(&q, ".") && !aceita(&q, "?.") &&
        !aceita(&q, "..") && !aceita(&q, "?..") && !aceita(&q, "?") &&
        !aceita(&q, "(") && !aceita(&q, "[") && !aceita(&q, "!") &&
        !aceita(&q, "++") && !aceita(&q, "--") && !precedencia(&q))
        return 0;
    if (proximo(p, "}") && aceita(&q, ";")) return 0;
    if (!sondar_colecao_com_chaves(p, q.posicao)) return 0;
    /* Preserve o bloco quando o trecho seguinte tambem e um comando valido. */
    if ((aceita(&q, ";") || sondar_comando(&q, 0)) &&
        (proximo(p, "}") || sondar_comando(p, 1))) return 0;
    return 1;
}

static int switch_como_comando(Parser *p) {
    Parser q = *p;
    size_t corpo;
    consumir(&q);
    corpo = depois_dos_parenteses(&q);
    if (!corpo || corpo >= q.lexico->quantidade_tokens) return 1;
    q.posicao = corpo;
    if (!tomar(&q, "{")) return 1;
    if (!tomar(&q, "}"))
        return inicia_caso_switch(&q) || (nome(&q) && proximo(&q, ":"));
    /* Depois de um switch vazio, prefira um novo comando se o token
       que tambem pode continuar a expressao introduzir um comando valido. */
    if (aceita(&q, "as") || aceita(&q, "<") || aceita(&q, "-") ||
        aceita(&q, "!") || aceita(&q, "(") || aceita(&q, "[") ||
        aceita(&q, "++") || aceita(&q, "--"))
        return sondar_comando(&q, 0);
    return !(aceita(&q, ".") || aceita(&q, "?.") || aceita(&q, "?") ||
             aceita(&q, "..") || aceita(&q, "?..") || precedencia(&q));
}

static void comandos_ate_fecho(Parser *p, NoSintatico *no, int em_caso) {
    while (!fim(p) && !aceita(p, "}") && !(em_caso && inicia_caso_switch(p))) {
        size_t antes = p->posicao;
        filho(p, no, comando(p));
        if (p->posicao == antes) consumir(p);
    }
}

static NoSintatico *bloco(Parser *p) {
    unsigned condicionais = p->condicionais_sem_dois_pontos;
    int sem_cascata = p->sem_cascata;
    NoSintatico *no;
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    no = novo(p, NO_BLOCO);
    consumir(p);
    p->condicionais_sem_dois_pontos = 0;
    p->sem_cascata = 0;
    comandos_ate_fecho(p, no, 0);
    exigir(p, "}", no);
    p->condicionais_sem_dois_pontos = condicionais;
    p->sem_cascata = sem_cascata;
    encerrar(p, no);
    --p->profundidade;
    return no;
}

static void bloco_de_excecao(Parser *p, NoSintatico *no) {
    if (aceita(p, "{")) filho(p, no, bloco(p));
    else exigir(p, "{", no);
}

static int yield_como_comando(Parser *p) {
    if (!aceita(p, "yield") || palavra_async_como_nome(p)) return 0;
    if (nome(p)) {
        /* Uma declaracao local pode usar yield como tipo fora de corpos marcados. */
        Parser q = *p;
        q.posicao = nome_apos_tipo(p, 1);
        if (q.posicao != p->posicao) {
            consumir(&q);
            if (aceita(&q, "=") || aceita(&q, ",") || aceita(&q, ";")) return 0;
        }
    }
    return 1;
}

static NoSintatico *comando(Parser *p) {
    NoSintatico *no;
    const Token *inicio = atual(p);
    if (fim(p) || aceita(p, "}") || aceita(p, "else") ||
        aceita(p, "catch") || aceita(p, "finally") || inicia_caso_switch(p)) {
        no = novo(p, NO_RECUPERADO);
        erro(p, "comando", "Comando esperado");
        no->recuperado = 1;
        encerrar(p, no);
        return no;
    }
    if (aceita(p, "{") && !chaves_iniciam_expressao(p)) return bloco(p);
    if (!entrar(p)) return folha(p, NO_RECUPERADO);
    if (nome(p) && proximo(p, ":")) {
        no = novo(p, NO_COMANDO);
        filho(p, no, folha(p, NO_NOME));
        consumir(p);
        filho(p, no, comando(p));
    } else if (tomar(p, "if")) {
        no = novo(p, NO_IF);
        exigir(p, "(", no);
        filho(p, no, expressao(p, 1));
        if (tomar(p, "case")) {
            ler_padrao_com_guarda(p, no, 0);
        }
        exigir(p, ")", no);
        filho(p, no, comando(p));
        if (tomar(p, "else")) filho(p, no, comando(p));
    } else if (aceita(p, "for") || (aceita(p, "await") && proximo(p, "for"))) {
        no = novo(p, NO_FOR);
        cabecalho_for(p, no);
        filho(p, no, comando(p));
    } else if (tomar(p, "while")) {
        no = novo(p, NO_WHILE);
        exigir(p, "(", no);
        filho(p, no, expressao(p, 1));
        exigir(p, ")", no);
        filho(p, no, comando(p));
    } else if (tomar(p, "do")) {
        no = novo(p, NO_WHILE);
        filho(p, no, comando(p));
        exigir(p, "while", no);
        exigir(p, "(", no);
        filho(p, no, expressao(p, 1));
        exigir(p, ")", no);
        exigir(p, ";", no);
    } else if (aceita(p, "switch") && switch_como_comando(p)) {
        consumir(p);
        no = novo(p, NO_SWITCH);
        int padrao_visto = 0;
        exigir(p, "(", no);
        filho(p, no, expressao(p, 1));
        exigir(p, ")", no);
        exigir(p, "{", no);
        while (!fim(p) && !aceita(p, "}")) {
            size_t antes = p->posicao;
            NoSintatico *item = novo(p, NO_CASE);
            while (nome(p) && proximo(p, ":")) {
                filho(p, item, folha(p, NO_NOME));
                consumir(p);
            }
            if (tomar(p, "case")) {
                if (padrao_visto) {
                    erro(p, "fim do switch", "Case depois de default");
                    item->recuperado = 1;
                }
                ler_padrao_com_guarda(p, item, 0);
            } else if (aceita(p, "default")) {
                if (padrao_visto) {
                    erro(p, "fim do switch", "Default repetido");
                    item->recuperado = 1;
                }
                consumir(p);
                padrao_visto = 1;
            } else exigir(p, "case ou default", item);
            exigir(p, ":", item);
            comandos_ate_fecho(p, item, 1);
            encerrar(p, item);
            filho(p, no, item);
            if (p->posicao == antes) consumir(p);
        }
        exigir(p, "}", no);
    } else if (tomar(p, "try")) {
        no = novo(p, NO_TRY);
        bloco_de_excecao(p, no);
        if (!aceita(p, "on") && !aceita(p, "catch") && !aceita(p, "finally"))
            exigir(p, "on, catch ou finally", no);
        while (aceita(p, "on") || aceita(p, "catch")) {
            NoSintatico *clausula = novo(p, NO_CASE);
            if (tomar(p, "on")) {
                if (aceita(p, "void") && !proximo(p, "Function")) {
                    erro(p, "tipo diferente de void", "Tipo invalido em on");
                    clausula->recuperado = 1;
                }
                filho(p, clausula, tipo(p));
            }
            if (tomar(p, "catch")) {
                exigir(p, "(", clausula);
                if (nome(p)) filho(p, clausula, folha(p, NO_NOME));
                else exigir(p, "nome", clausula);
                if (tomar(p, ",")) {
                    if (nome(p)) filho(p, clausula, folha(p, NO_NOME));
                    else exigir(p, "nome", clausula);
                }
                exigir(p, ")", clausula);
            }
            bloco_de_excecao(p, clausula);
            encerrar(p, clausula);
            filho(p, no, clausula);
        }
        if (tomar(p, "finally")) bloco_de_excecao(p, no);
    } else if (tomar(p, "return")) {
        no = novo(p, NO_RETORNO);
        if (!aceita(p, ";")) filho(p, no, expressao(p, 1));
        exigir(p, ";", no);
    } else if (aceita(p, "break") || aceita(p, "continue") ||
               aceita(p, "rethrow")) {
        no = novo(p, NO_COMANDO);
        if (!tomar(p, "rethrow")) {
            consumir(p);
            if (nome(p)) filho(p, no, folha(p, NO_NOME));
        }
        exigir(p, ";", no);
    } else if (tomar(p, "assert")) {
        NoSintatico *args = novo(p, NO_PARAMETRO);
        no = novo(p, NO_COMANDO);
        argumentos_de_assert(p, args);
        encerrar(p, args);
        filho(p, no, args);
        exigir(p, ";", no);
    } else if (inicia_variavel_local(p)) {
        no = variavel(p, 0, 1);
    } else if (aceita(p, ";")) {
        no = novo(p, NO_COMANDO);
        consumir(p);
    } else if (parece_funcao_local(p)) {
        no = funcao_ou_membro(p, 0);
    } else if (yield_como_comando(p)) {
        no = novo(p, NO_COMANDO);
        marcar_operador(p, no);
        consumir(p);
        if (tomar(p, "*")) no->operador_fim = pos_fim(p);
        filho(p, no, expressao(p, 1));
        exigir(p, ";", no);
    } else if (aceita(p, "@") || possivel_tipo(p) || parece_tipo_registro(p)) {
        no = variavel(p, 1, 1);
    } else {
        no = novo(p, NO_COMANDO);
        filho(p, no, expressao(p, 1));
        exigir(p, ";", no);
    }
    if (no && no->inicio > inicio->inicio) {
        no->inicio = inicio->inicio;
        no->linha = inicio->linha;
    }
    encerrar(p, no);
    --p->profundidade;
    return no;
}

static int adaptar_numeros_invalidos(const ResultadoLexico *lexico,
                                   ResultadoLexico *adaptado) {
    size_t i, j = 0, quantidade = 0, fim_anterior = 0;
    *adaptado = *lexico;
    for (i = 0; i < lexico->quantidade_erros; ++i)
        if (strcmp(lexico->erros[i].codigo, "NUMERO_INVALIDO") == 0) ++quantidade;
    if (!quantidade) return 1;
    if (quantidade > (size_t)-1 / sizeof(Token) - lexico->quantidade_tokens)
        return 0;
    adaptado->tokens = malloc((lexico->quantidade_tokens + quantidade) * sizeof(Token));
    if (!adaptado->tokens) return 0;
    adaptado->quantidade_tokens = 0;
    for (i = 0; i < lexico->quantidade_tokens; ++i) {
        const Token *token = &lexico->tokens[i];
        while (j < lexico->quantidade_erros) {
            const ErroLexico *e = &lexico->erros[j];
            /* Erros numericos seguem a ordem da varredura. Outros diagnosticos
               podem apontar para a abertura de uma string ja lida. */
            if (strcmp(e->codigo, "NUMERO_INVALIDO") != 0) {
                ++j;
                continue;
            }
            if (e->inicio >= token->inicio) break;
            ++j;
            /* Uma STRING_INCOMPLETA pode ja cobrir a interpolacao descartada. */
            if (e->inicio >= fim_anterior && e->tamanho <= token->inicio - e->inicio)
                adaptado->tokens[adaptado->quantidade_tokens++] =
                    (Token){"NUMERO_INVALIDO", e->inicio, e->tamanho, e->linha};
        }
        adaptado->tokens[adaptado->quantidade_tokens++] = *token;
        fim_anterior = token->inicio + token->tamanho;
    }
    return 1;
}

int analisar_sintatico(const unsigned char *entrada, size_t tamanho,
                      const ResultadoLexico *lexico, ResultadoSintatico *resultado) {
    Parser *p;
    ResultadoLexico adaptado;
    size_t i;
    ItemUnidade fase = UNIDADE_BIBLIOTECA;
    int cabecalho_visto = 0;
    const Token *script = NULL;
    if (!resultado || !lexico || !lexico->quantidade_tokens ||
        (!entrada && tamanho)) return 0;
    memset(resultado, 0, sizeof(*resultado));
    p = calloc(1, sizeof(*p));
    if (!p) return 0;
    if (!adaptar_numeros_invalidos(lexico, &adaptado)) {
        free(p);
        return 0;
    }
    p->entrada = entrada;
    p->tamanho = tamanho;
    p->lexico = &adaptado;
    p->resultado = resultado;
    p->cache_guardas_compartilhado = &p->cache_guardas;
    p->cache_condicionais_compartilhado = &p->cache_condicionais;
    if (setjmp(p->falha_alocacao)) {
        for (i = 0; i < p->quantidade_alocados; ++i) {
            if (p->alocados[i]) {
                free(p->alocados[i]->filhos);
                free(p->alocados[i]);
            }
        }
        free(p->alocados);
        free(p->cache_guardas);
        free(p->cache_condicionais);
        free(resultado->erros);
        if (adaptado.tokens != lexico->tokens) free(adaptado.tokens);
        memset(resultado, 0, sizeof(*resultado));
        free(p);
        return 0;
    }
    for (i = adaptado.quantidade_tokens; i > 0; --i) {
        if (igual_token(p, &adaptado.tokens[i - 1], ":")) {
            p->ultimo_dois_pontos = i - 1;
            break;
        }
    }
    resultado->valido = lexico->quantidade_erros == 0;
    if (strcmp(atual(p)->tipo, "BOM") == 0) consumir(p);
    if (strcmp(atual(p)->tipo, "SCRIPT_TAG") == 0) {
        script = atual(p);
        consumir(p);
    }
    resultado->raiz = novo(p, NO_UNIDADE);
    resultado->raiz->inicio = 0;
    resultado->raiz->fim = tamanho;
    resultado->raiz->linha = 1;
    if (lexico->quantidade_erros) resultado->raiz->recuperado = 1;
    while (!fim(p)) {
        size_t antes = p->posicao;
        const Token *inicio = atual(p);
        ItemUnidade item = UNIDADE_DECLARACAO;
        NoSintatico *no = declaracao(p, NULL, &item);
        if (item != UNIDADE_DECLARACAO) {
            int cabecalho = item == UNIDADE_BIBLIOTECA || item == UNIDADE_PARTE;
            if (item < fase || (cabecalho && cabecalho_visto)) {
                erro_em(p, inicio, "ordem de diretivas",
                        "Diretiva fora de ordem");
                no->recuperado = 1;
            }
            if (item == UNIDADE_PARTE && script && fase == UNIDADE_BIBLIOTECA &&
                !cabecalho_visto) {
                erro_em(p, script, "unidade de biblioteca",
                        "Tag de script em unidade part of");
                no->recuperado = 1;
            }
            if (cabecalho) cabecalho_visto = 1;
        }
        if (item > fase) fase = item;
        filho(p, resultado->raiz, no);
        if (p->posicao == antes && !fim(p)) consumir(p);
    }
    free(p->alocados);
    free(p->cache_guardas);
    free(p->cache_condicionais);
    if (adaptado.tokens != lexico->tokens) free(adaptado.tokens);
    free(p);
    return 1;
}

void liberar_resultado_sintatico(ResultadoSintatico *resultado) {
    if (!resultado) return;
    liberar_no(resultado->raiz);
    free(resultado->erros);
    memset(resultado, 0, sizeof(*resultado));
}

static void imprimir_numero(size_t numero) {
    char digitos[3 * sizeof(size_t) + 1];
    size_t n = 0;
    do { digitos[n++] = (char)('0' + numero % 10); numero /= 10; } while (numero);
    while (n) putchar(digitos[--n]);
}

static void imprimir_no_sintatico(const NoSintatico *no, size_t nivel) {
    static const char *const nomes[] = {
        [NO_UNIDADE] = "NO_UNIDADE",
        [NO_FUNCAO] = "NO_FUNCAO",
        [NO_TIPO] = "NO_TIPO",
        [NO_NOME] = "NO_NOME",
        [NO_BLOCO] = "NO_BLOCO",
        [NO_RETORNO] = "NO_RETORNO",
        [NO_RECUPERADO] = "NO_RECUPERADO",
        [NO_DIRETIVA] = "NO_DIRETIVA",
        [NO_ANOTACAO] = "NO_ANOTACAO",
        [NO_VARIAVEL] = "NO_VARIAVEL",
        [NO_PARAMETRO] = "NO_PARAMETRO",
        [NO_CLASSE] = "NO_CLASSE",
        [NO_MIXIN] = "NO_MIXIN",
        [NO_ENUM] = "NO_ENUM",
        [NO_EXTENSAO] = "NO_EXTENSAO",
        [NO_TYPEDEF] = "NO_TYPEDEF",
        [NO_MEMBRO] = "NO_MEMBRO",
        [NO_COMANDO] = "NO_COMANDO",
        [NO_IF] = "NO_IF",
        [NO_FOR] = "NO_FOR",
        [NO_WHILE] = "NO_WHILE",
        [NO_SWITCH] = "NO_SWITCH",
        [NO_CASE] = "NO_CASE",
        [NO_TRY] = "NO_TRY",
        [NO_EXPRESSAO] = "NO_EXPRESSAO",
        [NO_LITERAL] = "NO_LITERAL",
        [NO_CHAMADA] = "NO_CHAMADA",
        [NO_ACESSO] = "NO_ACESSO",
        [NO_OPERACAO] = "NO_OPERACAO",
        [NO_ATRIBUICAO] = "NO_ATRIBUICAO",
        [NO_CONDICIONAL] = "NO_CONDICIONAL",
        [NO_CASCATA] = "NO_CASCATA",
        [NO_COLECAO] = "NO_COLECAO",
        [NO_REGISTRO] = "NO_REGISTRO",
        [NO_STRING] = "NO_STRING",
        [NO_INTERPOLACAO] = "NO_INTERPOLACAO",
        [NO_PADRAO] = "NO_PADRAO",
        [NO_EXTENSAO_TIPO] = "NO_EXTENSAO_TIPO",
        [NO_APLICACAO_MIXIN] = "NO_APLICACAO_MIXIN",
        [NO_ENTRADA_ENUM] = "NO_ENTRADA_ENUM",
        [NO_REPRESENTACAO] = "NO_REPRESENTACAO",
        [NO_CONSTRUTOR] = "NO_CONSTRUTOR",
        [NO_FACTORY] = "NO_FACTORY",
        [NO_OPERADOR] = "NO_OPERADOR",
        [NO_INICIALIZADOR] = "NO_INICIALIZADOR",
        [NO_REDIRECIONAMENTO] = "NO_REDIRECIONAMENTO",
        [NO_GUARDA] = "NO_GUARDA",
        [NO_MODIFICADOR_FUNCAO] = "NO_MODIFICADOR_FUNCAO",
    };
    size_t i;
    for (i = 0; i < nivel; ++i) fputs("  ", stdout);
    printf("%s [", nomes[no->tipo]);
    imprimir_numero(no->inicio);
    putchar(',');
    imprimir_numero(no->fim);
    putchar(')');
    if (no->operador_fim > no->operador_inicio) {
        fputs(" operador=[", stdout);
        imprimir_numero(no->operador_inicio);
        putchar(',');
        imprimir_numero(no->operador_fim);
        putchar(')');
    }
    if (no->recuperado) fputs(" recuperado", stdout);
    putchar('\n');
    for (i = 0; i < no->quantidade_filhos; ++i)
        imprimir_no_sintatico(no->filhos[i], nivel + 1);
}

void imprimir_ast_sintatica(const ResultadoSintatico *resultado) {
    puts("\nAST");
    if (resultado->raiz) imprimir_no_sintatico(resultado->raiz, 0);
}

void imprimir_resultado_sintatico(const unsigned char *entrada,
                                 const ResultadoSintatico *resultado) {
    size_t i;
    puts("\nLinha | Encontrado | Esperado | Mensagem");
    if (!resultado->quantidade_erros) puts("Nenhum erro sintatico");
    for (i = 0; i < resultado->quantidade_erros; ++i) {
        const ErroSintatico *e = &resultado->erros[i];
        imprimir_numero(e->linha);
        fputs(" | ", stdout);
        if (e->tamanho) imprimir_lexema(entrada + e->inicio, e->tamanho);
        else fputs("EOF", stdout);
        printf(" | %s | %s\n", e->esperado, e->mensagem);
    }
    printf("Resultado: %s\n", resultado->valido ? "sintaxe valida" : "sintaxe invalida");
}
