#include "semantico.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const AMBIENTE_EMBUTIDO[] = {
    "void", "dynamic", "Object", "Null", "bool", "int", "double", "num",
    "String", "List", "Map", "Set", "Record", "print"
};

typedef struct {
    size_t *indices;
    size_t quantidade;
    size_t capacidade;
} Escopo;

typedef struct {
    size_t indice_simbolo;
    char **tipos;
    size_t quantidade;
    size_t capacidade;
} AssinaturaParams;

typedef struct {
    const unsigned char *entrada;
    size_t tamanho;
    ResultadoSemantico *resultado;
    Escopo *pilha;
    size_t profundidade;
    size_t capacidade_pilha;
    int falhou_memoria;
    const char *tipo_retorno_atual;
    const char *dono_tipo_atual;
    const char *dono_funcao_atual;
    AssinaturaParams *assinaturas;
    size_t quantidade_assinaturas;
    size_t capacidade_assinaturas;
    size_t assinatura_atual;
} Analise;

static void zerar(ResultadoSemantico *resultado) {
    resultado->simbolos = NULL;
    resultado->quantidade_simbolos = 0;
    resultado->erros = NULL;
    resultado->quantidade_erros = 0;
    resultado->valido = 0;
}

static int acrescentar_simbolo(ResultadoSemantico *resultado, const char *nome,
                               const char *categoria, const char *tipo,
                               const char *dono, size_t linha, size_t inicio,
                               size_t tamanho) {
    EntradaSimbolo *novo;
    EntradaSimbolo *lista = realloc(resultado->simbolos,
        (resultado->quantidade_simbolos + 1) * sizeof *lista);
    if (!lista) return 0;
    resultado->simbolos = lista;
    novo = &lista[resultado->quantidade_simbolos];
    novo->nome = nome ? malloc(strlen(nome) + 1) : NULL;
    if (nome && !novo->nome) return 0;
    if (novo->nome) memcpy(novo->nome, nome, strlen(nome) + 1);
    novo->categoria = categoria;
    novo->tipo = NULL;
    novo->dono = NULL;
    if (tipo) {
        novo->tipo = malloc(strlen(tipo) + 1);
        if (!novo->tipo) {
            free(novo->nome);
            novo->nome = NULL;
            return 0;
        }
        memcpy(novo->tipo, tipo, strlen(tipo) + 1);
    }
    if (dono) {
        novo->dono = malloc(strlen(dono) + 1);
        if (!novo->dono) {
            free(novo->nome);
            free(novo->tipo);
            novo->nome = NULL;
            novo->tipo = NULL;
            return 0;
        }
        memcpy(novo->dono, dono, strlen(dono) + 1);
    }
    novo->linha = linha;
    novo->inicio = inicio;
    novo->tamanho = tamanho;
    ++resultado->quantidade_simbolos;
    return 1;
}

static int semear_ambiente_embutido(ResultadoSemantico *resultado) {
    size_t i;
    for (i = 0; i < sizeof AMBIENTE_EMBUTIDO / sizeof AMBIENTE_EMBUTIDO[0]; ++i) {
        if (!acrescentar_simbolo(resultado, AMBIENTE_EMBUTIDO[i], "embutido",
                                 NULL, NULL, 0, 0, 0))
            return 0;
    }
    return 1;
}

static void imprimir_numero(size_t numero) {
    printf("%zu", numero);
}

static int acrescentar_erro(Analise *a, size_t linha, size_t inicio, size_t tamanho,
                            const char *codigo, const char *mensagem) {
    ErroSemantico *lista;
    ErroSemantico *novo;
    if (a->falhou_memoria) return 0;
    lista = realloc(a->resultado->erros,
                    (a->resultado->quantidade_erros + 1) * sizeof *lista);
    if (!lista) {
        a->falhou_memoria = 1;
        return 0;
    }
    a->resultado->erros = lista;
    novo = &lista[a->resultado->quantidade_erros++];
    novo->linha = linha;
    novo->inicio = inicio;
    novo->tamanho = tamanho;
    novo->codigo = codigo;
    novo->mensagem = mensagem;
    a->resultado->valido = 0;
    return 1;
}

static int empilhar(Analise *a) {
    Escopo *novo;
    if (a->falhou_memoria) return 0;
    if (a->profundidade == a->capacidade_pilha) {
        size_t nova = a->capacidade_pilha ? a->capacidade_pilha * 2 : 8;
        novo = realloc(a->pilha, nova * sizeof *novo);
        if (!novo) {
            a->falhou_memoria = 1;
            return 0;
        }
        a->pilha = novo;
        a->capacidade_pilha = nova;
    }
    a->pilha[a->profundidade].indices = NULL;
    a->pilha[a->profundidade].quantidade = 0;
    a->pilha[a->profundidade].capacidade = 0;
    ++a->profundidade;
    return 1;
}

static void desempilhar(Analise *a) {
    Escopo *escopo;
    if (!a->profundidade) return;
    --a->profundidade;
    escopo = &a->pilha[a->profundidade];
    free(escopo->indices);
    escopo->indices = NULL;
    escopo->quantidade = 0;
    escopo->capacidade = 0;
}

static void liberar_pilha(Analise *a) {
    while (a->profundidade) desempilhar(a);
    free(a->pilha);
    a->pilha = NULL;
    a->capacidade_pilha = 0;
}

static void liberar_assinaturas(Analise *a) {
    size_t i, j;
    for (i = 0; i < a->quantidade_assinaturas; ++i) {
        AssinaturaParams *sig = &a->assinaturas[i];
        for (j = 0; j < sig->quantidade; ++j) free(sig->tipos[j]);
        free(sig->tipos);
    }
    free(a->assinaturas);
    a->assinaturas = NULL;
    a->quantidade_assinaturas = 0;
    a->capacidade_assinaturas = 0;
    a->assinatura_atual = (size_t)-1;
}

static int iniciar_assinatura(Analise *a, size_t indice_simbolo) {
    AssinaturaParams *novo;
    if (a->falhou_memoria) return 0;
    if (a->quantidade_assinaturas == a->capacidade_assinaturas) {
        size_t nova = a->capacidade_assinaturas ? a->capacidade_assinaturas * 2 : 4;
        AssinaturaParams *lista =
            realloc(a->assinaturas, nova * sizeof *lista);
        if (!lista) {
            a->falhou_memoria = 1;
            return 0;
        }
        a->assinaturas = lista;
        a->capacidade_assinaturas = nova;
    }
    novo = &a->assinaturas[a->quantidade_assinaturas];
    novo->indice_simbolo = indice_simbolo;
    novo->tipos = NULL;
    novo->quantidade = 0;
    novo->capacidade = 0;
    a->assinatura_atual = a->quantidade_assinaturas++;
    return 1;
}

static int acrescentar_tipo_parametro(Analise *a, const char *tipo) {
    AssinaturaParams *sig;
    char *copia;
    char **lista;
    if (a->falhou_memoria || a->assinatura_atual == (size_t)-1) return 0;
    sig = &a->assinaturas[a->assinatura_atual];
    copia = malloc(strlen(tipo ? tipo : "dynamic") + 1);
    if (!copia) {
        a->falhou_memoria = 1;
        return 0;
    }
    memcpy(copia, tipo ? tipo : "dynamic", strlen(tipo ? tipo : "dynamic") + 1);
    if (sig->quantidade == sig->capacidade) {
        size_t nova = sig->capacidade ? sig->capacidade * 2 : 4;
        lista = realloc(sig->tipos, nova * sizeof *lista);
        if (!lista) {
            free(copia);
            a->falhou_memoria = 1;
            return 0;
        }
        sig->tipos = lista;
        sig->capacidade = nova;
    }
    sig->tipos[sig->quantidade++] = copia;
    return 1;
}

static const EntradaSimbolo *buscar_nome(const Analise *a, size_t inicio,
                                        size_t tamanho);

static int tipos_compativeis(const char *destino, const char *origem) {
    if (!destino || !origem) return 1;
    if (strcmp(destino, "dynamic") == 0 || strcmp(origem, "dynamic") == 0)
        return 1;
    return strcmp(destino, origem) == 0;
}

static void reportar_tipo_incompativel(Analise *a, const NoSintatico *no) {
    size_t tamanho = no->fim > no->inicio ? no->fim - no->inicio : 0;
    acrescentar_erro(a, no->linha, no->inicio, tamanho,
                     "tipo_incompativel", "Tipos incompativeis");
}

static void verificar_compatibilidade(Analise *a, const char *destino,
                                      const char *origem,
                                      const NoSintatico *local) {
    if (!destino || !origem || !local) return;
    if (tipos_compativeis(destino, origem)) return;
    reportar_tipo_incompativel(a, local);
}

static int literal_eh_bool(const Analise *a, const NoSintatico *no) {
    size_t n = no->fim - no->inicio;
    return (n == 4 && memcmp(a->entrada + no->inicio, "true", 4) == 0) ||
           (n == 5 && memcmp(a->entrada + no->inicio, "false", 5) == 0);
}

static int literal_eh_null(const Analise *a, const NoSintatico *no) {
    size_t n = no->fim - no->inicio;
    return n == 4 && memcmp(a->entrada + no->inicio, "null", 4) == 0;
}

static int literal_eh_numero(const Analise *a, const NoSintatico *no) {
    size_t i;
    if (no->fim <= no->inicio) return 0;
    for (i = no->inicio; i < no->fim; ++i) {
        unsigned char c = a->entrada[i];
        if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' ||
            c == 'x' || c == 'X' || c == 'b' || c == 'B' ||
            (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F') ||
            c == '_' || c == '-' || c == '+')
            continue;
        return 0;
    }
    return 1;
}

static int literal_parece_double(const Analise *a, const NoSintatico *no) {
    size_t i;
    for (i = no->inicio; i < no->fim; ++i) {
        unsigned char c = a->entrada[i];
        if (c == '.' || c == 'e' || c == 'E') return 1;
    }
    return 0;
}

/* Devolve tipo resolvido da expressao (heap) ou NULL se desconhecido.
   O chamador deve liberar. */
static char *tipo_de_expressao(Analise *a, const NoSintatico *no) {
    const EntradaSimbolo *simbolo;
    char *tipo;
    if (!no || a->falhou_memoria) return NULL;
    if (no->tipo == NO_NOME) {
        simbolo = buscar_nome(a, no->inicio, no->fim - no->inicio);
        if (!simbolo || !simbolo->tipo) return NULL;
        tipo = malloc(strlen(simbolo->tipo) + 1);
        if (!tipo) {
            a->falhou_memoria = 1;
            return NULL;
        }
        memcpy(tipo, simbolo->tipo, strlen(simbolo->tipo) + 1);
        return tipo;
    }
    if (no->tipo == NO_LITERAL) {
        const char *nome;
        if (literal_eh_bool(a, no)) nome = "bool";
        else if (literal_eh_null(a, no)) nome = "Null";
        else if (literal_eh_numero(a, no))
            nome = literal_parece_double(a, no) ? "double" : "int";
        else return NULL;
        tipo = malloc(strlen(nome) + 1);
        if (!tipo) {
            a->falhou_memoria = 1;
            return NULL;
        }
        memcpy(tipo, nome, strlen(nome) + 1);
        return tipo;
    }
    if (no->tipo == NO_STRING) {
        tipo = malloc(7);
        if (!tipo) {
            a->falhou_memoria = 1;
            return NULL;
        }
        memcpy(tipo, "String", 7);
        return tipo;
    }
    return NULL;
}

static int nomes_iguais(const Analise *a, size_t inicio, size_t tamanho,
                        const char *nome) {
    size_t n;
    if (!nome) return 0;
    n = strlen(nome);
    return n == tamanho &&
           memcmp(a->entrada + inicio, nome, tamanho) == 0;
}

static int escopo_contem(const Analise *a, const Escopo *escopo,
                         size_t inicio, size_t tamanho) {
    size_t i;
    for (i = 0; i < escopo->quantidade; ++i) {
        const EntradaSimbolo *e = &a->resultado->simbolos[escopo->indices[i]];
        if (e->nome && nomes_iguais(a, inicio, tamanho, e->nome))
            return 1;
    }
    return 0;
}

static const EntradaSimbolo *buscar_nome(const Analise *a, size_t inicio,
                                        size_t tamanho) {
    size_t nivel, i;
    for (nivel = a->profundidade; nivel > 0; --nivel) {
        const Escopo *escopo = &a->pilha[nivel - 1];
        for (i = 0; i < escopo->quantidade; ++i) {
            const EntradaSimbolo *e =
                &a->resultado->simbolos[escopo->indices[i]];
            if (e->nome && nomes_iguais(a, inicio, tamanho, e->nome))
                return e;
        }
    }
    /* Ambiente Embutido: entradas semeadas no inicio da tabela. */
    for (i = 0; i < a->resultado->quantidade_simbolos; ++i) {
        const EntradaSimbolo *e = &a->resultado->simbolos[i];
        if (!e->categoria || strcmp(e->categoria, "embutido") != 0) continue;
        if (e->nome && nomes_iguais(a, inicio, tamanho, e->nome))
            return e;
    }
    return NULL;
}

static int categoria_eh_tipo(const EntradaSimbolo *e) {
    if (!e || !e->categoria) return 0;
    if (strcmp(e->categoria, "embutido") == 0)
        return !e->nome || strcmp(e->nome, "print") != 0;
    return strcmp(e->categoria, "classe") == 0 ||
           strcmp(e->categoria, "mixin") == 0 ||
           strcmp(e->categoria, "enum") == 0 ||
           strcmp(e->categoria, "typedef") == 0 ||
           strcmp(e->categoria, "parametro_tipo") == 0;
}

static int resolver_nome_tipo(const Analise *a, size_t inicio, size_t tamanho) {
    const EntradaSimbolo *e = buscar_nome(a, inicio, tamanho);
    return categoria_eh_tipo(e);
}

static char *duplicar_faixa(const Analise *a, size_t inicio, size_t tamanho) {
    char *nome = malloc(tamanho + 1);
    if (!nome) return NULL;
    memcpy(nome, a->entrada + inicio, tamanho);
    nome[tamanho] = '\0';
    return nome;
}

static int definir_tipo_simbolo(Analise *a, size_t indice, const char *tipo) {
    EntradaSimbolo *e;
    char *copia;
    if (a->falhou_memoria || indice >= a->resultado->quantidade_simbolos)
        return 0;
    if (!tipo) return 1;
    copia = malloc(strlen(tipo) + 1);
    if (!copia) {
        a->falhou_memoria = 1;
        return 0;
    }
    memcpy(copia, tipo, strlen(tipo) + 1);
    e = &a->resultado->simbolos[indice];
    free(e->tipo);
    e->tipo = copia;
    return 1;
}

static int declarar(Analise *a, const NoSintatico *nome, const char *categoria,
                    const char *tipo) {
    Escopo *escopo;
    size_t *indices;
    size_t indice;
    char *texto;
    size_t tamanho;
    if (!nome || a->falhou_memoria || !a->profundidade) return 0;
    tamanho = nome->fim - nome->inicio;
    escopo = &a->pilha[a->profundidade - 1];
    if (escopo_contem(a, escopo, nome->inicio, tamanho)) {
        acrescentar_erro(a, nome->linha, nome->inicio, tamanho,
                         "redeclaracao", "Redeclaracao no mesmo escopo");
        return 1;
    }
    texto = duplicar_faixa(a, nome->inicio, tamanho);
    if (!texto) {
        a->falhou_memoria = 1;
        return 0;
    }
    {
        const char *dono = NULL;
        if (categoria && strcmp(categoria, "membro") == 0)
            dono = a->dono_tipo_atual;
        else if (categoria && strcmp(categoria, "parametro") == 0)
            dono = a->dono_funcao_atual;
        if (!acrescentar_simbolo(a->resultado, texto, categoria, tipo, dono,
                                 nome->linha, nome->inicio, tamanho)) {
            free(texto);
            a->falhou_memoria = 1;
            return 0;
        }
    }
    free(texto);
    indice = a->resultado->quantidade_simbolos - 1;
    if (escopo->quantidade == escopo->capacidade) {
        size_t nova = escopo->capacidade ? escopo->capacidade * 2 : 4;
        indices = realloc(escopo->indices, nova * sizeof *indices);
        if (!indices) {
            a->falhou_memoria = 1;
            return 0;
        }
        escopo->indices = indices;
        escopo->capacidade = nova;
    }
    escopo->indices[escopo->quantidade++] = indice;
    return 1;
}

static void resolver_tipo(Analise *a, const NoSintatico *no);
static int categoria_externa(const EntradaSimbolo *e);
static void reportar_nome_externo(Analise *a, const NoSintatico *nome);

static void reportar_tipo_nao_resolvido(Analise *a, const NoSintatico *nome) {
    size_t tamanho = nome->fim - nome->inicio;
    acrescentar_erro(a, nome->linha, nome->inicio, tamanho,
                     "tipo_nao_resolvido", "Tipo nao resolvido");
}

static int no_lista_args_tipo(const Analise *a, const NoSintatico *no) {
    return no && no->tipo == NO_TIPO && no->fim > no->inicio &&
           a->entrada[no->inicio] == '<';
}

static int no_tipo_registro(const Analise *a, const NoSintatico *no) {
    return no && no->tipo == NO_TIPO && no->fim > no->inicio &&
           a->entrada[no->inicio] == '(';
}

static void resolver_tipo(Analise *a, const NoSintatico *no) {
    size_t i;
    if (!no || a->falhou_memoria) return;
    if (no->tipo == NO_TIPO) {
        if (no_lista_args_tipo(a, no) || no_tipo_registro(a, no)) {
            for (i = 0; i < no->quantidade_filhos; ++i)
                resolver_tipo(a, no->filhos[i]);
            return;
        }
        for (i = 0; i < no->quantidade_filhos; ++i) {
            const NoSintatico *filho = no->filhos[i];
            if (filho->tipo == NO_NOME) {
                size_t tamanho = filho->fim - filho->inicio;
                const EntradaSimbolo *e =
                    buscar_nome(a, filho->inicio, tamanho);
                if (categoria_externa(e))
                    reportar_nome_externo(a, filho);
                else if (!resolver_nome_tipo(a, filho->inicio, tamanho))
                    reportar_tipo_nao_resolvido(a, filho);
            } else {
                resolver_tipo(a, filho);
            }
        }
        return;
    }
    if (no->tipo == NO_PARAMETRO) {
        for (i = 0; i < no->quantidade_filhos; ++i) {
            const NoSintatico *filho = no->filhos[i];
            if (filho->tipo == NO_NOME) continue;
            resolver_tipo(a, filho);
        }
        return;
    }
    if (no->tipo == NO_ANOTACAO) return;
    for (i = 0; i < no->quantidade_filhos; ++i)
        resolver_tipo(a, no->filhos[i]);
}

static int eh_espaco(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static char *texto_tipo_anotado(Analise *a, const NoSintatico *tipo) {
    size_t i, j, n;
    char *texto;
    if (!tipo || tipo->fim <= tipo->inicio) return NULL;
    n = tipo->fim - tipo->inicio;
    texto = malloc(n + 1);
    if (!texto) {
        a->falhou_memoria = 1;
        return NULL;
    }
    for (i = 0, j = 0; i < n; ++i) {
        unsigned char c = a->entrada[tipo->inicio + i];
        if (eh_espaco(c)) continue;
        texto[j++] = (char)c;
    }
    texto[j] = '\0';
    return texto;
}

static char *resolver_e_texto_tipo(Analise *a, const NoSintatico *tipo) {
    char *texto;
    if (!tipo) return NULL;
    resolver_tipo(a, tipo);
    if (a->falhou_memoria) return NULL;
    texto = texto_tipo_anotado(a, tipo);
    if (!texto) a->falhou_memoria = 1;
    return texto;
}

static int faixa_tem_palavra(const Analise *a, size_t inicio, size_t fim,
                             const char *palavra) {
    size_t n = strlen(palavra);
    size_t i;
    if (fim < inicio || fim - inicio < n) return 0;
    for (i = inicio; i + n <= fim; ++i) {
        if (memcmp(a->entrada + i, palavra, n) != 0) continue;
        if (i > inicio) {
            unsigned char antes = a->entrada[i - 1];
            if ((antes >= 'a' && antes <= 'z') ||
                (antes >= 'A' && antes <= 'Z') ||
                (antes >= '0' && antes <= '9') || antes == '_')
                continue;
        }
        if (i + n < fim) {
            unsigned char depois = a->entrada[i + n];
            if ((depois >= 'a' && depois <= 'z') ||
                (depois >= 'A' && depois <= 'Z') ||
                (depois >= '0' && depois <= '9') || depois == '_')
                continue;
        }
        return 1;
    }
    return 0;
}

static const NoSintatico *nome_declarado(const NoSintatico *no) {
    size_t i;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho->tipo == NO_NOME) return filho;
    }
    return NULL;
}

static const char *categoria_rotulo_funcao(const Analise *a,
                                          const NoSintatico *no,
                                          const NoSintatico *nome) {
    size_t inicio = no->inicio;
    size_t i;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho == nome) break;
        if (filho->tipo == NO_TIPO || filho->tipo == NO_ANOTACAO)
            inicio = filho->fim;
    }
    while (inicio < nome->inicio && eh_espaco(a->entrada[inicio])) ++inicio;
    if (faixa_tem_palavra(a, inicio, nome->inicio, "get")) return "getter";
    if (faixa_tem_palavra(a, inicio, nome->inicio, "set")) return "setter";
    return no->tipo == NO_MEMBRO ? "membro" : "funcao";
}

static void percorrer(Analise *a, const NoSintatico *no);
static void percorrer_filhos(Analise *a, const NoSintatico *no);
static void percorrer_uso(Analise *a, const NoSintatico *no);

static int categoria_externa(const EntradaSimbolo *e) {
    if (!e || !e->categoria) return 0;
    return strcmp(e->categoria, "prefixo_import") == 0 ||
           strcmp(e->categoria, "nome_importado") == 0;
}

static void reportar_nome_externo(Analise *a, const NoSintatico *nome) {
    size_t tamanho = nome->fim - nome->inicio;
    acrescentar_erro(a, nome->linha, nome->inicio, tamanho,
                     "nome_externo", "Nome externo a unidade");
}

static void reportar_nao_declarado(Analise *a, const NoSintatico *nome) {
    size_t tamanho = nome->fim - nome->inicio;
    const EntradaSimbolo *e = buscar_nome(a, nome->inicio, tamanho);
    if (!e) {
        acrescentar_erro(a, nome->linha, nome->inicio, tamanho,
                         "nao_declarado", "Nome nao declarado");
        return;
    }
    if (categoria_externa(e)) reportar_nome_externo(a, nome);
}

static int diretiva_eh_import(const Analise *a, const NoSintatico *no) {
    size_t i;
    size_t fim = no->fim;
    /* Pula anotacoes: o URI (NO_STRING) marca o fim do cabecalho da diretiva. */
    for (i = 0; i < no->quantidade_filhos; ++i) {
        if (no->filhos[i]->tipo == NO_STRING) {
            fim = no->filhos[i]->inicio;
            break;
        }
    }
    return faixa_tem_palavra(a, no->inicio, fim, "import");
}

typedef enum {
    COMBINADOR_NENHUM,
    COMBINADOR_AS,
    COMBINADOR_SHOW,
    COMBINADOR_HIDE,
    COMBINADOR_IF
} CombinadorImport;

static int palavra_em(const Analise *a, size_t pos, size_t fim, const char *p,
                      size_t n) {
    unsigned char antes, depois;
    if (pos + n > fim) return 0;
    if (memcmp(a->entrada + pos, p, n) != 0) return 0;
    antes = pos > 0 ? a->entrada[pos - 1] : ' ';
    depois = pos + n < fim ? a->entrada[pos + n] : ' ';
    if ((antes >= 'a' && antes <= 'z') || (antes >= 'A' && antes <= 'Z') ||
        (antes >= '0' && antes <= '9') || antes == '_')
        return 0;
    if ((depois >= 'a' && depois <= 'z') || (depois >= 'A' && depois <= 'Z') ||
        (depois >= '0' && depois <= '9') || depois == '_')
        return 0;
    return 1;
}

/* Ultimo combinador as/show/hide/if na faixa (entre filhos da diretiva). */
static CombinadorImport combinador_na_faixa(const Analise *a, size_t inicio,
                                            size_t fim) {
    size_t i;
    CombinadorImport visto = COMBINADOR_NENHUM;
    for (i = inicio; i < fim; ++i) {
        if (palavra_em(a, i, fim, "as", 2)) visto = COMBINADOR_AS;
        else if (palavra_em(a, i, fim, "show", 4)) visto = COMBINADOR_SHOW;
        else if (palavra_em(a, i, fim, "hide", 4)) visto = COMBINADOR_HIDE;
        else if (palavra_em(a, i, fim, "if", 2)) visto = COMBINADOR_IF;
    }
    return visto;
}

static void percorrer_diretiva_import(Analise *a, const NoSintatico *no) {
    size_t i;
    size_t cursor = no->inicio;
    CombinadorImport modo = COMBINADOR_NENHUM;
    if (!diretiva_eh_import(a, no)) return;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        CombinadorImport novo = combinador_na_faixa(a, cursor, filho->inicio);
        if (novo != COMBINADOR_NENHUM) modo = novo;
        if (filho->tipo == NO_NOME) {
            if (modo == COMBINADOR_AS) {
                declarar(a, filho, "prefixo_import", NULL);
                modo = COMBINADOR_NENHUM;
            } else if (modo == COMBINADOR_SHOW) {
                declarar(a, filho, "nome_importado", NULL);
            }
            /* hide / if: nao cria binding local usavel */
        }
        cursor = filho->fim;
    }
}

static void checar_atribuicao(Analise *a, const NoSintatico *no) {
    char *tipo_esq;
    char *tipo_dir;
    if (!no || no->quantidade_filhos < 2) return;
    /* Membro/acesso: A2 nao checa seletor; so resolve usos. */
    if (no->filhos[0]->tipo != NO_NOME) {
        percorrer_uso(a, no->filhos[0]);
        percorrer_uso(a, no->filhos[1]);
        return;
    }
    percorrer_uso(a, no->filhos[0]);
    percorrer_uso(a, no->filhos[1]);
    tipo_esq = tipo_de_expressao(a, no->filhos[0]);
    tipo_dir = tipo_de_expressao(a, no->filhos[1]);
    verificar_compatibilidade(a, tipo_esq, tipo_dir, no);
    free(tipo_esq);
    free(tipo_dir);
}

static void checar_retorno(Analise *a, const NoSintatico *no) {
    char *tipo_expr;
    size_t i;
    const NoSintatico *expr = NULL;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        if (no->filhos[i]->tipo != NO_ANOTACAO) {
            expr = no->filhos[i];
            break;
        }
    }
    if (!expr) return;
    percorrer_uso(a, expr);
    if (!a->tipo_retorno_atual) return;
    tipo_expr = tipo_de_expressao(a, expr);
    verificar_compatibilidade(a, a->tipo_retorno_atual, tipo_expr, no);
    free(tipo_expr);
}

static size_t indice_simbolo_de_nome(const Analise *a, size_t inicio,
                                    size_t tamanho) {
    const EntradaSimbolo *e = buscar_nome(a, inicio, tamanho);
    if (!e) return (size_t)-1;
    return (size_t)(e - a->resultado->simbolos);
}

static size_t indice_assinatura_de_simbolo(const Analise *a, size_t indice) {
    size_t i;
    if (indice == (size_t)-1) return (size_t)-1;
    for (i = 0; i < a->quantidade_assinaturas; ++i) {
        if (a->assinaturas[i].indice_simbolo == indice) return i;
    }
    return (size_t)-1;
}

static void checar_chamada(Analise *a, const NoSintatico *no) {
    size_t i;
    size_t indice_sig;
    const NoSintatico *callee = NULL;
    const NoSintatico *args = NULL;
    const AssinaturaParams *sig;
    size_t pos = 0;
    if (!no || !no->quantidade_filhos) return;
    callee = no->filhos[0];
    if (no->quantidade_filhos > 1 && no->filhos[1]->tipo == NO_PARAMETRO)
        args = no->filhos[1];
    /* Chamada de membro/seletor: A2 nao checa arity/tipos de membro. */
    if (!callee || callee->tipo != NO_NOME) {
        for (i = 0; i < no->quantidade_filhos; ++i) {
            if (i == 0 && callee && callee->tipo == NO_ACESSO) {
                percorrer_uso(a, callee);
                continue;
            }
            percorrer_uso(a, no->filhos[i]);
        }
        return;
    }
    percorrer_uso(a, callee);
    indice_sig = indice_assinatura_de_simbolo(
        a, indice_simbolo_de_nome(a, callee->inicio,
                                 callee->fim - callee->inicio));
    if (!args) return;
    if (indice_sig == (size_t)-1) {
        percorrer_uso(a, args);
        return;
    }
    sig = &a->assinaturas[indice_sig];
    for (i = 0; i < args->quantidade_filhos; ++i) {
        const NoSintatico *arg = args->filhos[i];
        const NoSintatico *valor = arg;
        char *tipo_arg;
        int nomeado = 0;
        if (arg->tipo == NO_PARAMETRO) {
            /* Argumento nomeado: resolve usos, mas nao casa tipo por posicao. */
            nomeado = 1;
            if (arg->quantidade_filhos >= 2) valor = arg->filhos[1];
            else if (arg->quantidade_filhos == 1) valor = arg->filhos[0];
        }
        percorrer_uso(a, valor);
        if (!nomeado && pos < sig->quantidade) {
            tipo_arg = tipo_de_expressao(a, valor);
            verificar_compatibilidade(a, sig->tipos[pos], tipo_arg, valor);
            free(tipo_arg);
            ++pos;
        }
    }
}

static void percorrer_uso(Analise *a, const NoSintatico *no) {
    size_t i;
    if (!no || a->falhou_memoria) return;
    if (no->tipo == NO_NOME) {
        reportar_nao_declarado(a, no);
        return;
    }
    if (no->tipo == NO_ATRIBUICAO) {
        checar_atribuicao(a, no);
        return;
    }
    if (no->tipo == NO_RETORNO) {
        checar_retorno(a, no);
        return;
    }
    if (no->tipo == NO_CHAMADA) {
        checar_chamada(a, no);
        return;
    }
    if (no->tipo == NO_ACESSO) {
        /* Em A2 resolve-se so o receptor; o seletor nao e checado. */
        if (no->quantidade_filhos)
            percorrer_uso(a, no->filhos[0]);
        for (i = 2; i < no->quantidade_filhos; ++i)
            percorrer_uso(a, no->filhos[i]);
        return;
    }
    if (no->tipo == NO_TIPO) {
        resolver_tipo(a, no);
        return;
    }
    if (no->tipo == NO_ANOTACAO || no->tipo == NO_DIRETIVA) {
        /* Diretivas sao registradas em percorrer; usos nao as reprocessam. */
        return;
    }
    for (i = 0; i < no->quantidade_filhos; ++i)
        percorrer_uso(a, no->filhos[i]);
}

static void declarar_parametros_tipo(Analise *a, const NoSintatico *lista) {
    size_t i;
    const NoSintatico *anterior = NULL;
    if (!lista || lista->tipo != NO_TIPO) return;
    for (i = 0; i < lista->quantidade_filhos; ++i) {
        const NoSintatico *item = lista->filhos[i];
        const NoSintatico *nome = NULL;
        if (item->tipo == NO_ANOTACAO) continue;
        if (anterior && item->tipo == NO_TIPO &&
            faixa_tem_palavra(a, anterior->fim, item->inicio, "extends")) {
            resolver_tipo(a, item);
            anterior = item;
            continue;
        }
        if (item->tipo == NO_TIPO) {
            nome = nome_declarado(item);
            if (!nome && item->quantidade_filhos &&
                item->filhos[0]->tipo == NO_TIPO)
                nome = nome_declarado(item->filhos[0]);
            if (!nome) nome = nome_declarado(item);
        } else if (item->tipo == NO_NOME) {
            nome = item;
        }
        if (nome) declarar(a, nome, "parametro_tipo", NULL);
        if (item->tipo == NO_TIPO || item->tipo == NO_NOME) anterior = item;
    }
}

static const NoSintatico *tipo_anotacao_em(const NoSintatico *no) {
    size_t i;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        if (no->filhos[i]->tipo == NO_TIPO) return no->filhos[i];
    }
    return NULL;
}

static void declarar_parametro(Analise *a, const NoSintatico *param) {
    size_t i;
    const NoSintatico *tipo = NULL;
    char *texto_tipo = NULL;
    if (!param) return;
    if (param->quantidade_filhos && param->filhos[0]->tipo == NO_PARAMETRO &&
        param->inicio < param->filhos[0]->inicio) {
        /* Grupo [ ] ou { }: filhos sao parametros. */
        for (i = 0; i < param->quantidade_filhos; ++i)
            declarar_parametro(a, param->filhos[i]);
        return;
    }
    tipo = tipo_anotacao_em(param);
    if (tipo) {
        texto_tipo = resolver_e_texto_tipo(a, tipo);
        if (a->falhou_memoria) {
            free(texto_tipo);
            return;
        }
    }
    for (i = 0; i < param->quantidade_filhos; ++i) {
        const NoSintatico *filho = param->filhos[i];
        if (filho->tipo == NO_NOME) {
            const char *tipo_bind = texto_tipo ? texto_tipo : "dynamic";
            declarar(a, filho, "parametro", tipo_bind);
            acrescentar_tipo_parametro(a, tipo_bind);
            free(texto_tipo);
            return;
        }
        if (filho->tipo == NO_PARAMETRO)
            declarar_parametro(a, filho);
    }
    free(texto_tipo);
}

static void declarar_lista_parametros(Analise *a, const NoSintatico *lista) {
    size_t i;
    if (!lista || lista->tipo != NO_PARAMETRO) return;
    for (i = 0; i < lista->quantidade_filhos; ++i)
        declarar_parametro(a, lista->filhos[i]);
}

static void percorrer_corpo_apos_assinatura(Analise *a, const NoSintatico *no,
                                            const NoSintatico *nome,
                                            const NoSintatico *tipo_params,
                                            const NoSintatico *params) {
    size_t i;
    int passou_nome = 0;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho == nome) {
            passou_nome = 1;
            continue;
        }
        if (filho == tipo_params || filho == params) continue;
        if (!passou_nome && (filho->tipo == NO_TIPO ||
                             filho->tipo == NO_ANOTACAO))
            continue;
        if (filho->tipo == NO_BLOCO) percorrer(a, filho);
        else percorrer_uso(a, filho);
    }
}

static void percorrer_funcao_ou_membro(Analise *a, const NoSintatico *no) {
    const NoSintatico *nome = nome_declarado(no);
    const NoSintatico *tipo_retorno = NULL;
    const NoSintatico *tipo_params = NULL;
    const NoSintatico *params = NULL;
    const char *categoria;
    const char *retorno_anterior = a->tipo_retorno_atual;
    const char *dono_funcao_anterior = a->dono_funcao_atual;
    size_t assinatura_anterior = a->assinatura_atual;
    char *texto_retorno = NULL;
    size_t i;
    size_t indice_funcao = (size_t)-1;
    int apos_nome = 0;

    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho == nome) break;
        if (filho->tipo == NO_TIPO) tipo_retorno = filho;
    }

    if (nome) {
        size_t antes = a->resultado->quantidade_simbolos;
        categoria = categoria_rotulo_funcao(a, no, nome);
        declarar(a, nome, categoria, NULL);
        if (a->resultado->quantidade_simbolos > antes) {
            indice_funcao = a->resultado->quantidade_simbolos - 1;
            a->dono_funcao_atual =
                a->resultado->simbolos[indice_funcao].nome;
        }
    }

    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho == nome) {
            apos_nome = 1;
            continue;
        }
        if (!apos_nome) continue;
        if (!tipo_params && filho->tipo == NO_TIPO) {
            tipo_params = filho;
            continue;
        }
        if (!params && filho->tipo == NO_PARAMETRO) {
            params = filho;
            continue;
        }
    }

    if (indice_funcao != (size_t)-1) {
        if (!iniciar_assinatura(a, indice_funcao)) return;
    }

    if (!empilhar(a)) return;
    if (tipo_params) declarar_parametros_tipo(a, tipo_params);
    if (tipo_retorno && indice_funcao != (size_t)-1) {
        texto_retorno = resolver_e_texto_tipo(a, tipo_retorno);
        if (texto_retorno) {
            definir_tipo_simbolo(a, indice_funcao, texto_retorno);
            a->tipo_retorno_atual = texto_retorno;
        }
    } else if (!tipo_retorno && indice_funcao != (size_t)-1) {
        definir_tipo_simbolo(a, indice_funcao, "dynamic");
        a->tipo_retorno_atual = "dynamic";
    }
    if (params) {
        if (!empilhar(a)) {
            desempilhar(a);
            a->tipo_retorno_atual = retorno_anterior;
            a->dono_funcao_atual = dono_funcao_anterior;
            a->assinatura_atual = assinatura_anterior;
            free(texto_retorno);
            return;
        }
        declarar_lista_parametros(a, params);
        /* Inicializadores de parametros. */
        for (i = 0; i < params->quantidade_filhos; ++i) {
            const NoSintatico *p = params->filhos[i];
            size_t j;
            for (j = 0; j < p->quantidade_filhos; ++j) {
                if (p->filhos[j]->tipo != NO_TIPO &&
                    p->filhos[j]->tipo != NO_NOME &&
                    p->filhos[j]->tipo != NO_ANOTACAO &&
                    p->filhos[j]->tipo != NO_PARAMETRO)
                    percorrer_uso(a, p->filhos[j]);
            }
        }
        percorrer_corpo_apos_assinatura(a, no, nome, tipo_params, params);
        desempilhar(a);
    } else {
        percorrer_corpo_apos_assinatura(a, no, nome, tipo_params, params);
    }
    desempilhar(a);
    a->tipo_retorno_atual = retorno_anterior;
    a->dono_funcao_atual = dono_funcao_anterior;
    a->assinatura_atual = assinatura_anterior;
    free(texto_retorno);
}

static int faixa_contem_igual(const Analise *a, size_t inicio, size_t fim) {
    size_t i;
    for (i = inicio; i < fim; ++i) {
        if (a->entrada[i] == '=') return 1;
    }
    return 0;
}

static void checar_inicializador(Analise *a, const char *tipo_destino,
                                 const NoSintatico *expr) {
    char *tipo_orig;
    percorrer_uso(a, expr);
    tipo_orig = tipo_de_expressao(a, expr);
    verificar_compatibilidade(a, tipo_destino, tipo_orig, expr);
    free(tipo_orig);
}

static void percorrer_variavel(Analise *a, const NoSintatico *no,
                               const char *categoria) {
    size_t i;
    const NoSintatico *tipo = NULL;
    const NoSintatico *ultimo_nome = NULL;
    char *texto_tipo = NULL;
    const char *tipo_destino = NULL;
    int viu_tipo = 0;
    /* apos_declarador: o proximo filho pode ser inicializador desse nome. */
    int apos_declarador = 0;
    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho->tipo == NO_ANOTACAO) continue;
        if (!viu_tipo && filho->tipo == NO_TIPO) {
            tipo = filho;
            viu_tipo = 1;
            texto_tipo = resolver_e_texto_tipo(a, tipo);
            if (a->falhou_memoria) {
                free(texto_tipo);
                return;
            }
            tipo_destino = texto_tipo;
            continue;
        }
        if (filho->tipo == NO_PADRAO) continue;
        if (filho->tipo == NO_NOME) {
            int eh_declarador = 1;
            if (apos_declarador && ultimo_nome &&
                faixa_contem_igual(a, ultimo_nome->fim, filho->inicio))
                eh_declarador = 0;
            if (eh_declarador) {
                tipo_destino = texto_tipo ? texto_tipo : "dynamic";
                declarar(a, filho, categoria, tipo_destino);
                ultimo_nome = filho;
                apos_declarador = 1;
            } else {
                checar_inicializador(a, tipo_destino, filho);
                apos_declarador = 0;
                ultimo_nome = filho;
            }
            continue;
        }
        checar_inicializador(a, tipo_destino, filho);
        apos_declarador = 0;
        ultimo_nome = filho;
    }
    free(texto_tipo);
}

static const char *categoria_tipo(TipoNoSintatico tipo) {
    switch (tipo) {
        case NO_CLASSE: return "classe";
        case NO_MIXIN: return "mixin";
        case NO_ENUM: return "enum";
        case NO_EXTENSAO:
        case NO_EXTENSAO_TIPO: return "extensao";
        case NO_TYPEDEF: return "typedef";
        case NO_APLICACAO_MIXIN: return "classe";
        default: return NULL;
    }
}

static void percorrer_declaracao_tipo(Analise *a, const NoSintatico *no) {
    const NoSintatico *nome = nome_declarado(no);
    const char *categoria = categoria_tipo(no->tipo);
    const char *dono_anterior = a->dono_tipo_atual;
    char *texto_dono = NULL;
    size_t i;
    int apos_nome = 0;

    if (nome && categoria) declarar(a, nome, categoria, NULL);
    if (nome) {
        size_t tamanho = nome->fim - nome->inicio;
        texto_dono = duplicar_faixa(a, nome->inicio, tamanho);
        if (!texto_dono) {
            a->falhou_memoria = 1;
            return;
        }
        a->dono_tipo_atual = texto_dono;
    }
    if (!empilhar(a)) {
        a->dono_tipo_atual = dono_anterior;
        free(texto_dono);
        return;
    }

    for (i = 0; i < no->quantidade_filhos; ++i) {
        const NoSintatico *filho = no->filhos[i];
        if (filho == nome) {
            apos_nome = 1;
            continue;
        }
        if (!apos_nome && filho->tipo == NO_ANOTACAO) continue;
        if (filho->tipo == NO_TIPO) {
            /* Parametros de tipo da classe ou tipos de heranca/on. */
            if (!apos_nome) continue;
            if (filho->quantidade_filhos &&
                filho->filhos[0]->tipo == NO_TIPO &&
                filho->inicio + 1 == filho->filhos[0]->inicio) {
                declarar_parametros_tipo(a, filho);
            } else {
                resolver_tipo(a, filho);
            }
            continue;
        }
        if (filho->tipo == NO_ENTRADA_ENUM) {
            const NoSintatico *entrada = nome_declarado(filho);
            if (entrada) declarar(a, entrada, "membro", NULL);
            continue;
        }
        if (filho->tipo == NO_FUNCAO || filho->tipo == NO_MEMBRO ||
            filho->tipo == NO_CONSTRUTOR || filho->tipo == NO_FACTORY ||
            filho->tipo == NO_OPERADOR)
            percorrer(a, filho);
        else if (filho->tipo == NO_VARIAVEL)
            percorrer_variavel(a, filho, "membro");
    }
    desempilhar(a);
    a->dono_tipo_atual = dono_anterior;
    free(texto_dono);
}

static void percorrer_bloco(Analise *a, const NoSintatico *no) {
    if (!empilhar(a)) return;
    percorrer_filhos(a, no);
    desempilhar(a);
}

static void percorrer_filhos(Analise *a, const NoSintatico *no) {
    size_t i;
    for (i = 0; i < no->quantidade_filhos; ++i)
        percorrer(a, no->filhos[i]);
}

static void percorrer(Analise *a, const NoSintatico *no) {
    if (!no || a->falhou_memoria) return;
    switch (no->tipo) {
        case NO_UNIDADE:
            percorrer_filhos(a, no);
            break;
        case NO_CLASSE:
        case NO_MIXIN:
        case NO_ENUM:
        case NO_EXTENSAO:
        case NO_EXTENSAO_TIPO:
        case NO_TYPEDEF:
        case NO_APLICACAO_MIXIN:
            percorrer_declaracao_tipo(a, no);
            break;
        case NO_FUNCAO:
        case NO_MEMBRO:
        case NO_CONSTRUTOR:
        case NO_FACTORY:
        case NO_OPERADOR:
            percorrer_funcao_ou_membro(a, no);
            break;
        case NO_VARIAVEL:
            percorrer_variavel(a, no, "variavel");
            break;
        case NO_BLOCO:
            percorrer_bloco(a, no);
            break;
        case NO_IF:
        case NO_FOR:
        case NO_WHILE:
        case NO_SWITCH:
        case NO_TRY:
        case NO_CASE: {
            size_t i;
            for (i = 0; i < no->quantidade_filhos; ++i) {
                const NoSintatico *filho = no->filhos[i];
                if (filho->tipo == NO_BLOCO || filho->tipo == NO_VARIAVEL ||
                    filho->tipo == NO_FUNCAO)
                    percorrer(a, filho);
                else
                    percorrer_uso(a, filho);
            }
            break;
        }
        case NO_COMANDO:
        case NO_RETORNO:
        case NO_EXPRESSAO:
        case NO_ATRIBUICAO:
        case NO_CHAMADA:
        case NO_OPERACAO:
        case NO_CONDICIONAL:
        case NO_CASCATA:
        case NO_COLECAO:
        case NO_REGISTRO:
        case NO_STRING:
        case NO_INTERPOLACAO:
        case NO_ACESSO:
        case NO_NOME:
            percorrer_uso(a, no);
            break;
        case NO_DIRETIVA:
            percorrer_diretiva_import(a, no);
            break;
        case NO_ANOTACAO:
        case NO_TIPO:
        case NO_LITERAL:
        case NO_RECUPERADO:
        case NO_PADRAO:
        case NO_GUARDA:
        case NO_MODIFICADOR_FUNCAO:
        case NO_REPRESENTACAO:
        case NO_INICIALIZADOR:
        case NO_REDIRECIONAMENTO:
        case NO_ENTRADA_ENUM:
        case NO_PARAMETRO:
            break;
        default:
            percorrer_filhos(a, no);
            break;
    }
}

int analisar_semantico(const unsigned char *entrada, size_t tamanho,
                       const ResultadoLexico *lexico,
                       const ResultadoSintatico *sintatico,
                       ResultadoSemantico *resultado) {
    Analise analise;
    if (!resultado) return 0;
    zerar(resultado);
    if (!sintatico || !sintatico->valido ||
        (lexico && lexico->quantidade_erros > 0)) {
        resultado->valido = 0;
        return 1;
    }
    if (!semear_ambiente_embutido(resultado)) {
        liberar_resultado_semantico(resultado);
        return 0;
    }
    resultado->valido = 1;
    if (!sintatico->raiz) return 1;

    analise.entrada = entrada;
    analise.tamanho = tamanho;
    analise.resultado = resultado;
    analise.pilha = NULL;
    analise.profundidade = 0;
    analise.capacidade_pilha = 0;
    analise.falhou_memoria = 0;
    analise.tipo_retorno_atual = NULL;
    analise.dono_tipo_atual = NULL;
    analise.dono_funcao_atual = NULL;
    analise.assinaturas = NULL;
    analise.quantidade_assinaturas = 0;
    analise.capacidade_assinaturas = 0;
    analise.assinatura_atual = (size_t)-1;

    if (!empilhar(&analise)) {
        liberar_assinaturas(&analise);
        liberar_pilha(&analise);
        liberar_resultado_semantico(resultado);
        return 0;
    }
    percorrer(&analise, sintatico->raiz);
    liberar_assinaturas(&analise);
    liberar_pilha(&analise);
    if (analise.falhou_memoria) {
        liberar_resultado_semantico(resultado);
        return 0;
    }
    return 1;
}

void liberar_resultado_semantico(ResultadoSemantico *resultado) {
    size_t i;
    if (!resultado) return;
    for (i = 0; i < resultado->quantidade_simbolos; ++i) {
        free(resultado->simbolos[i].nome);
        free(resultado->simbolos[i].tipo);
        free(resultado->simbolos[i].dono);
    }
    free(resultado->simbolos);
    free(resultado->erros);
    zerar(resultado);
}

void imprimir_resultado_semantico(const unsigned char *entrada,
                                  const ResultadoSemantico *resultado) {
    size_t i;
    puts("\nLinha | Codigo | Encontrado | Mensagem");
    if (!resultado->quantidade_erros) puts("Nenhum erro semantico");
    for (i = 0; i < resultado->quantidade_erros; ++i) {
        const ErroSemantico *e = &resultado->erros[i];
        imprimir_numero(e->linha);
        fputs(" | ", stdout);
        fputs(e->codigo ? e->codigo : "", stdout);
        fputs(" | ", stdout);
        if (e->tamanho) imprimir_lexema(entrada + e->inicio, e->tamanho);
        else fputs("-", stdout);
        printf(" | %s\n", e->mensagem ? e->mensagem : "");
    }
    printf("Resultado: %s\n",
           resultado->valido ? "semantica valida" : "semantica invalida");
}
