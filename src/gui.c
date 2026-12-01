/* gui.c - interface gráfica do Card Markets (janela, usando a raylib)
 *
 * Esta é uma segunda interface para o mesmo jogo: as regras continuam todas
 * no TAD Partida, exatamente como na versão de terminal (main.c). Este
 * arquivo só desenha a tela e transforma cliques em chamadas da Partida.
 *
 * Organização:
 *   - tudo é desenhado numa "tela virtual" de 1280x720 e depois ampliado
 *     para o tamanho da janela, então o layout não quebra se a janela mudar;
 *   - o jogo tem 4 telas (início, troca de jogador, jogo e fim) e uma janela
 *     de regras que pode abrir por cima de qualquer uma.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "raylib.h"
#include "partida.h"
#include "historico.h"
#include "bot.h"
#include "salvamento.h"
#include "estatisticas.h"
#include "gui_fontes.h"

/* ====================================================================== */
/* Constantes de layout e cores                                            */
/* ====================================================================== */

#define LARGURA 1280
#define ALTURA   720

#define LINHAS_HISTORICO 7   /* jogadas mostradas no painel */
#define VISAO_TOTAL    100    /* replay: todas as cartas à mostra */
#define TAM_LINHA      128
#define MAX_OFERTAS_TELA 40
#define PRECO_PADRAO    44

/* Paleta (tema escuro, mesa de feltro) */
#define COR_FUNDO      (Color){ 12,  20,  18, 255}
#define COR_PAINEL     (Color){ 22,  33,  30, 255}
#define COR_PAINEL_2   (Color){ 29,  43,  39, 255}
#define COR_BORDA      (Color){ 44,  62,  56, 255}
#define COR_FELTRO     (Color){ 17,  77,  58, 255}
#define COR_FELTRO_2   (Color){ 13,  60,  45, 255}
#define COR_TEXTO      (Color){236, 243, 239, 255}
#define COR_TEXTO_2    (Color){150, 172, 163, 255}
#define COR_TEXTO_3    (Color){ 98, 120, 111, 255}
#define COR_OURO       (Color){242, 193,  78, 255}
#define COR_COMPRA     (Color){ 52, 211, 133, 255}
#define COR_VENDA      (Color){255, 107, 107, 255}
#define COR_NEUTRO     (Color){ 74,  92,  86, 255}
#define COR_CARTA      (Color){250, 247, 238, 255}
#define COR_TINTA      (Color){ 26,  36,  52, 255}
#define COR_VERSO      (Color){ 30,  58,  96, 255}
#define COR_VERSO_2    (Color){ 46,  86, 138, 255}

static const Color COR_JOGADOR[MAX_JOGADORES] = {
    { 77, 171, 247, 255},   /* Jogador 1: azul */
    {247, 131, 172, 255},   /* Jogador 2: rosa */
    {255, 212,  59, 255},   /* Jogador 3: amarelo */
    {177, 151, 252, 255},   /* Jogador 4: lilás */
};

/* ====================================================================== */
/* Fontes                                                                  */
/* ====================================================================== */

typedef enum { F_TITULO, F_FORTE, F_TEXTO, NUM_FAMILIAS } Familia;

#define NUM_TAMANHOS 12
static const int TAMANHOS[NUM_TAMANHOS] = {13, 14, 15, 16, 18, 20, 22, 26, 32, 40, 56, 88};
static Font fontes[NUM_FAMILIAS][NUM_TAMANHOS];

/* Carrega cada família em vários tamanhos, para o texto ficar nítido. */
static void carrega_fontes(void) {
    const unsigned char *dados[NUM_FAMILIAS] = {
        fonte_outfit_bold, fonte_outfit_semibold, fonte_inter_medium
    };
    const int tam_dados[NUM_FAMILIAS] = {
        fonte_outfit_bold_tam, fonte_outfit_semibold_tam, fonte_inter_medium_tam
    };
    int codigos[256];
    int n = 0, c, f, t;

    /* Latim-1 (letras com acento) + alguns símbolos usados na tela */
    for (c = 32; c < 256; c++) {
        if (c < 127 || c > 160) codigos[n++] = c;
    }
    codigos[n++] = 0x2212;   /* − sinal de menos */
    codigos[n++] = 0x2013;   /* – travessão curto */
    codigos[n++] = 0x2022;   /* • */
    codigos[n++] = 0x2192;   /* → */

    for (f = 0; f < NUM_FAMILIAS; f++) {
        for (t = 0; t < NUM_TAMANHOS; t++) {
            fontes[f][t] = LoadFontFromMemory(".ttf", dados[f], tam_dados[f],
                                              TAMANHOS[t], codigos, n);
            SetTextureFilter(fontes[f][t].texture, TEXTURE_FILTER_BILINEAR);
            /* o espaço da Outfit é estreito: alarga um pouco para separar as palavras */
            if (f != F_TEXTO && fontes[f][t].glyphCount > 0 && fontes[f][t].glyphs[0].value == ' ') {
                fontes[f][t].glyphs[0].advanceX += (int) (TAMANHOS[t] * 0.12f + 0.5f);
            }
        }
    }
}

static void libera_fontes(void) {
    int f, t;
    for (f = 0; f < NUM_FAMILIAS; f++) {
        for (t = 0; t < NUM_TAMANHOS; t++) {
            UnloadFont(fontes[f][t]);
        }
    }
}

/* Escolhe o tamanho carregado mais próximo (sem passar do pedido). */
static Font fonte(Familia f, int tam) {
    int t, melhor = 0;
    for (t = 0; t < NUM_TAMANHOS; t++) {
        if (TAMANHOS[t] <= tam) melhor = t;
    }
    return fontes[f][melhor];
}

static Vector2 medir(const char *s, Familia f, int tam) {
    return MeasureTextEx(fonte(f, tam), s, (float) tam, 0);
}

static void texto(const char *s, float x, float y, Familia f, int tam, Color cor) {
    DrawTextEx(fonte(f, tam), s, (Vector2){ roundf(x), roundf(y) }, (float) tam, 0, cor);
}

static void texto_centro(const char *s, Rectangle r, Familia f, int tam, Color cor) {
    Vector2 m = medir(s, f, tam);
    texto(s, r.x + (r.width - m.x) / 2, r.y + (r.height - m.y) / 2, f, tam, cor);
}

static void texto_direita(const char *s, float xd, float y, Familia f, int tam, Color cor) {
    texto(s, xd - medir(s, f, tam).x, y, f, tam, cor);
}

/* ====================================================================== */
/* Entrada (mouse na tela virtual) e componentes básicos                   */
/* ====================================================================== */

static Vector2 mouse;       /* posição do mouse na tela virtual 1280x720 */
static bool clicou;         /* botão esquerdo foi pressionado neste quadro */
static bool mao;            /* algum elemento clicável está sob o mouse */

/* teclado bloqueado enquanto uma janela (regras, tutorial) está aberta */
static bool entrada_bloqueada = false;

/* tutorial: -1 = fechado; 0 em diante = passo atual */
static int tutorial_passo = -1;
static bool tutorial_visto = false;
#define ARQUIVO_CONFIG "cardmarkets_config.txt"

/* Atalho de teclado da tela de trás: ignorado com regras ou tutorial abertos. */
static bool tecla(int k) {
    return !entrada_bloqueada && IsKeyPressed(k);
}

static bool sobre(Rectangle r) {
    return CheckCollisionPointRec(mouse, r);
}

/* Suaviza uma animação: começa rápido e desacelera no fim (0 -> 1). */
static float suaviza(float t) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

static Color clareia(Color c, float k) {
    c.r = (unsigned char) (c.r + (255 - c.r) * k);
    c.g = (unsigned char) (c.g + (255 - c.g) * k);
    c.b = (unsigned char) (c.b + (255 - c.b) * k);
    return c;
}

static Color com_alfa(Color c, float a) {
    c.a = (unsigned char) (255 * a);
    return c;
}

/* Retângulo arredondado com raio em pixels. */
static void caixa(Rectangle r, float raio, Color cor) {
    float menor = r.width < r.height ? r.width : r.height;
    DrawRectangleRounded(r, menor > 0 ? (2 * raio) / menor : 0, 12, cor);
}

static void contorno(Rectangle r, float raio, float esp, Color cor) {
    float menor = r.width < r.height ? r.width : r.height;
    DrawRectangleRoundedLinesEx(r, menor > 0 ? (2 * raio) / menor : 0, 12, esp, cor);
}

/* Botão com cor de fundo. Saída: true se foi clicado (e está ativo). */
static bool botao(Rectangle r, const char *rotulo, Color cor, bool ativo, int tam) {
    bool em_cima = ativo && sobre(r);
    Color fundo = ativo ? (em_cima ? clareia(cor, 0.15f) : cor) : COR_PAINEL_2;
    Color letra = ativo ? COR_FUNDO : COR_TEXTO_3;

    if (em_cima) mao = true;
    if (ativo) caixa((Rectangle){r.x, r.y + 3, r.width, r.height}, 10, com_alfa(BLACK, 0.25f));
    caixa(r, 10, fundo);
    if (!ativo) contorno(r, 10, 1, COR_BORDA);
    texto_centro(rotulo, r, F_FORTE, tam, letra);
    return em_cima && clicou;
}

/* Botão discreto (só contorno). */
static bool botao_leve(Rectangle r, const char *rotulo, bool ativo, int tam) {
    bool em_cima = ativo && sobre(r);
    if (em_cima) mao = true;
    caixa(r, 10, em_cima ? COR_PAINEL_2 : COR_PAINEL);
    contorno(r, 10, 1.5f, em_cima ? COR_TEXTO_2 : COR_BORDA);
    texto_centro(rotulo, r, F_FORTE, tam, ativo ? COR_TEXTO : COR_TEXTO_3);
    return em_cima && clicou;
}

static void painel(Rectangle r, const char *titulo, const char *subtitulo) {
    caixa(r, 14, COR_PAINEL);
    contorno(r, 14, 1, COR_BORDA);
    if (titulo != NULL) {
        texto(titulo, r.x + 18, r.y + 14, F_FORTE, 18, COR_TEXTO);
        if (subtitulo != NULL) {
            texto(subtitulo, r.x + 20 + medir(titulo, F_FORTE, 18).x, r.y + 17,
                  F_TEXTO, 14, COR_TEXTO_2);
        }
    }
}

/* Pequena etiqueta arredondada com texto. */
static float etiqueta(const char *s, float x, float y, Color fundo, Color letra) {
    Vector2 m = medir(s, F_FORTE, 13);
    Rectangle r = {x, y, m.x + 14, 20};
    caixa(r, 10, fundo);
    texto_centro(s, r, F_FORTE, 13, letra);
    return r.width;
}

static void estrela(Vector2 c, float raio, Color cor) {
    Vector2 p[11];
    int i;
    p[0] = c;
    for (i = 0; i < 10; i++) {
        float ang = -PI / 2 + i * PI / 5;
        float rr = (i % 2 == 0) ? raio : raio * 0.45f;
        p[i + 1] = (Vector2){c.x + cosf(ang) * rr, c.y + sinf(ang) * rr};
    }
    for (i = 1; i <= 10; i++) {
        Vector2 b = p[i == 10 ? 1 : i + 1];
        DrawTriangle(c, b, p[i], cor);
    }
}

/* ====================================================================== */
/* Cartas                                                                  */
/* ====================================================================== */

typedef enum { CARTA_ESCONDIDA, CARTA_MINHA, CARTA_REVELADA } EstadoCarta;

static void verso(Rectangle r) {
    int i, j;
    caixa(r, 10, COR_VERSO);
    contorno((Rectangle){r.x + 6, r.y + 6, r.width - 12, r.height - 12}, 6, 1.5f,
             com_alfa(COR_VERSO_2, 0.9f));
    /* padrão de losangos */
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            float cx = r.x + 16 + i * (r.width - 32) / 3.0f;
            float cy = r.y + 18 + j * (r.height - 36) / 5.0f;
            DrawPoly((Vector2){cx, cy}, 4, 4, 0, COR_VERSO_2);
        }
    }
    DrawPoly((Vector2){r.x + r.width / 2, r.y + r.height / 2}, 4, r.width * 0.2f, 0,
             com_alfa(COR_OURO, 0.85f));
    DrawPoly((Vector2){r.x + r.width / 2, r.y + r.height / 2}, 4, r.width * 0.12f, 0, COR_VERSO);
}

static void frente(Rectangle r, int valor, bool destaque) {
    char s[4];
    int tam_grande = r.height > 100 ? 56 : 40;
    sprintf(s, "%d", valor);
    caixa(r, 10, COR_CARTA);
    if (destaque) contorno(r, 10, 3, COR_OURO);
    texto(s, r.x + 8, r.y + 5, F_TITULO, 16, COR_TINTA);
    texto_direita(s, r.x + r.width - 8, r.y + r.height - 23, F_TITULO, 16, COR_TINTA);
    texto_centro(s, r, F_TITULO, tam_grande, COR_TINTA);
}

/* Desenha a carta; "giro" de 0 a 1 anima a virada (0 = verso, 1 = frente). */
static void carta(Rectangle r, EstadoCarta estado, int valor, float giro) {
    caixa((Rectangle){r.x + 2, r.y + 5, r.width, r.height}, 10, com_alfa(BLACK, 0.35f));
    if (estado == CARTA_ESCONDIDA) {
        verso(r);
        return;
    }
    if (giro < 1) {
        /* encolhe na horizontal e troca de face no meio: efeito de virar */
        float k = fabsf(cosf(giro * PI));
        Rectangle e = {r.x + r.width * (1 - k) / 2, r.y, r.width * k, r.height};
        if (e.width < 2) return;
        if (giro < 0.5f) verso(e); else caixa(e, 6, COR_CARTA);
        return;
    }
    frente(r, valor, estado == CARTA_MINHA);
}

/* ====================================================================== */
/* Sons (gerados no próprio código: não há arquivos de áudio)              */
/* ====================================================================== */

typedef enum { SOM_OFERTA, SOM_CANCELA, SOM_NEGOCIO, SOM_RODADA, SOM_FIM, SOM_ERRO,
               SOM_CARTA, NUM_SONS } Som;

#define TAXA_AUDIO 44100
static Sound sons[NUM_SONS];
static bool audio_ok = false;
static bool som_ligado = true;

/* Gera uma sequência de notas. forma: 0 = seno (suave), 1 = triângulo
 * (mais brilhante), 2 = ruído (som de carta deslizando). Cada nota começa
 * rápido e vai sumindo (decaimento exponencial). */
static Sound gera_som(const float notas[], int n, float dur_nota, float volume, int forma) {
    int por_nota = (int) (dur_nota * TAXA_AUDIO), total = por_nota * n, i;
    short *amostras = calloc((size_t) total, sizeof(short));
    unsigned int ruido = 12345;
    float filtro = 0;
    Wave w;
    Sound som;

    if (amostras == NULL) return (Sound){0};
    for (i = 0; i < total; i++) {
        int k = i / por_nota;
        float t = (float) (i % por_nota) / TAXA_AUDIO;
        float fase = notas[k] * t;
        float ataque = t < 0.005f ? t / 0.005f : 1.0f;
        float decai = expf(-t * (forma == 2 ? 38.0f : 9.0f));
        float v;
        if (forma == 0) {
            v = sinf(2 * PI * fase);
        } else if (forma == 1) {
            v = 2 * fabsf(2 * (fase - floorf(fase + 0.5f))) - 1;   /* onda triangular */
        } else {
            ruido = ruido * 1103515245u + 12345u;
            filtro += 0.25f * ((float) ((ruido >> 16) & 0x7FFF) / 16384.0f - 1 - filtro);
            v = filtro * 2.5f;
        }
        amostras[i] = (short) (v * ataque * decai * volume * 32767);
    }
    w.frameCount = (unsigned int) total;
    w.sampleRate = TAXA_AUDIO;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = amostras;
    som = LoadSoundFromWave(w);   /* a raylib copia as amostras */
    free(amostras);
    return som;
}

static void carrega_sons(void) {
    static const float oferta[] = {880};
    static const float cancela[] = {660, 440};
    static const float negocio[] = {784, 1046.5f};
    static const float rodada[] = {523.3f, 659.3f, 784};
    static const float fim[] = {523.3f, 659.3f, 784, 1046.5f};
    static const float erro[] = {196, 175};
    static const float carta[] = {1};

    InitAudioDevice();
    audio_ok = IsAudioDeviceReady();   /* sem placa de som, o jogo segue mudo */
    if (!audio_ok) return;
    sons[SOM_OFERTA] = gera_som(oferta, 1, 0.12f, 0.35f, 0);
    sons[SOM_CANCELA] = gera_som(cancela, 2, 0.08f, 0.30f, 0);
    sons[SOM_NEGOCIO] = gera_som(negocio, 2, 0.16f, 0.40f, 1);
    sons[SOM_RODADA] = gera_som(rodada, 3, 0.10f, 0.35f, 1);
    sons[SOM_FIM] = gera_som(fim, 4, 0.16f, 0.40f, 1);
    sons[SOM_ERRO] = gera_som(erro, 2, 0.10f, 0.35f, 1);
    sons[SOM_CARTA] = gera_som(carta, 1, 0.09f, 0.55f, 2);
}

static void libera_sons(void) {
    int i;
    if (!audio_ok) return;
    for (i = 0; i < NUM_SONS; i++) UnloadSound(sons[i]);
    CloseAudioDevice();
}

static void toca(Som som) {
    if (audio_ok && som_ligado) PlaySound(sons[som]);
}

/* ====================================================================== */
/* Configuração guardada em arquivo (por enquanto: se o tutorial já foi visto) */
/* ====================================================================== */

static void le_configuracao(void) {
    FILE *f = fopen(ARQUIVO_CONFIG, "r");
    int v = 0;
    if (f == NULL) return;
    if (fscanf(f, "tutorial %d", &v) == 1) tutorial_visto = (v != 0);
    fclose(f);
}

static void grava_configuracao(void) {
    FILE *f = fopen(ARQUIVO_CONFIG, "w");
    if (f == NULL) return;   /* sem permissão para gravar: só mostra de novo da próxima vez */
    fprintf(f, "tutorial %d\n", tutorial_visto ? 1 : 0);
    fclose(f);
}

/* ====================================================================== */
/* Estado da interface                                                     */
/* ====================================================================== */

typedef enum { TELA_INICIO, TELA_TROCA, TELA_JOGO, TELA_COMPUTADOR, TELA_FIM, TELA_REPLAY } Tela;

static Partida *partida = NULL;
static Tela tela = TELA_INICIO;
static bool mostrando_regras = false;
static Historico historico;                  /* TAD Historico (fila circular) */
static int preco = PRECO_PADRAO;
static bool editando_preco = false;
static char preco_digitado[4] = "";
static int oferta_selecionada = -1;          /* ID da oferta clicada, ou -1 */
static int rolagem[2] = {0, 0};              /* rolagem das colunas do mercado */
static char aviso[TAM_LINHA] = "";           /* mensagem rápida na parte de baixo */
static Color aviso_cor;
static double aviso_ate = 0;
static char noticia_rodada[TAM_LINHA] = "";  /* mostrada na tela de troca */
static double revelou_em[MESA_TAM];          /* hora em que cada carta virou */
static bool sair = false;                    /* botão "Sair do jogo" */

/* jogadores controlados pelo computador */
static int num_escolhido = 3;                /* escolhido na tela inicial */
static bool computador[MAX_JOGADORES] = {false, true, true, true};
static NivelBot nivel[MAX_JOGADORES] = {NIVEL_MEDIO, NIVEL_MEDIO, NIVEL_MEDIO, NIVEL_MEDIO};
static int ultimo_humano = -1;               /* último humano que viu a tela */
static double computador_desde = 0;          /* quando começou a vez do computador */
static bool computador_rapido = false;       /* botão "Acelerar" */
static bool somente_leitura = false;         /* mercado sem cliques (vez do computador) */

/* sessão (placar acumulado), salvamento e replay */
static Sessao sessao;                        /* TAD Sessao: lugares e placar acumulado */
static bool resultado_somado = false;        /* a partida encerrada já entrou na sessão? */
static unsigned int contador_partidas = 0;   /* ajuda a variar a semente */
static int salvo_estado = -1;                /* -1: não verificado; 0: não há; 1: há partida salva */
static char salvo_texto[TAM_LINHA] = "";
static bool salvo_encerrado = false;
static Partida *vista = NULL;                /* replay: a partida recriada até o passo atual */
static int passo = 0;                        /* replay: quantas jogadas já foram aplicadas */
static bool tocando = false;                 /* replay: avançando sozinho */
static double proximo_passo_em = 0;

static void abre_replay(void);   /* definida mais abaixo, na seção do replay */
static void fecha_edicao_nome(void);   /* definida na seção da tela inicial */

/* nomes digitados na tela inicial (vazio = "Jogador N") */
static char nomes_escolhidos[MAX_JOGADORES][SESSAO_TAM_NOME] = {"", "", "", ""};
static int editando_nome = -1;               /* lugar cujo nome está sendo digitado */
static char buffer_nome[SESSAO_TAM_NOME] = "";


/* animações */
static double distribuicao_em = -1;          /* quando as cartas começaram a ser distribuídas */
static int cartas_tocadas = 0;               /* cartas da distribuição que já fizeram som */
#define SLOTS_ANIM 256
static int anim_oferta_id[SLOTS_ANIM];       /* oferta que ocupa cada posição da tabela */
static double anim_oferta_t[SLOTS_ANIM];     /* quando ela apareceu */
static double contrato_visto_em[MAX_CONTRATOS];


static void mostra_aviso(const char *s, Color cor) {
    strncpy(aviso, s, TAM_LINHA - 1);
    aviso[TAM_LINHA - 1] = '\0';
    aviso_cor = cor;
    aviso_ate = GetTime() + 3.0;
    if (cor.r == COR_VENDA.r && cor.g == COR_VENDA.g) toca(SOM_ERRO);
}

/* Nome do jogador na sessão atual. */
static const char *nome_de(int j) {
    return sessao.nome[j];
}

/* Nome para espaços apertados: inteiro se tiver até 9 letras ("Jogador 3",
 * "Ana Lima"); senão, a primeira palavra com no máximo 8 letras.
 * Conta letras, não bytes, para não cortar acentos (UTF-8) pela metade. */
static void nome_curto(int j, char *saida) {
    const char *n = sessao.nome[j];
    int bytes = 0, letras = 0, total = 0;
    bool inteiro;
    for (bytes = 0; n[bytes] != '\0'; bytes++) {
        if ((n[bytes] & 0xC0) != 0x80) total++;   /* conta só o início de cada letra */
    }
    inteiro = total <= 9;
    bytes = 0;
    while (n[bytes] != '\0' && (inteiro || (n[bytes] != ' ' && letras < 8))) {
        bytes++;
        while ((n[bytes] & 0xC0) == 0x80) bytes++;   /* resto de uma letra acentuada */
        letras++;
    }
    memcpy(saida, n, (size_t) bytes);
    saida[bytes] = '\0';
}

static const char *mensagem_erro(ResultadoAcao r) {
    switch (r) {
        case ACAO_OK:                 return "Feito.";
        case ERRO_JOGO_ENCERRADO:     return "O jogo já acabou.";
        case ERRO_SEM_ACOES:          return "Você já fez 5 ações nesta rodada.";
        case ERRO_PRECO_INVALIDO:     return "Preço inválido: use um valor de 8 a 80.";
        case ERRO_LIMITE_CONTRATOS:   return "Limite atingido: no máximo 5 entre contratos e ofertas abertas.";
        case ERRO_OFERTA_INEXISTENTE: return "Essa oferta não existe mais.";
        case ERRO_PROPRIA_OFERTA:     return "Você não pode aceitar a sua própria oferta.";
        case ERRO_OFERTA_DE_OUTRO:    return "Só é possível cancelar ofertas suas.";
        case ERRO_MEMORIA:            return "Erro: memória insuficiente.";
        case ERRO_JOGADA_INVALIDA:    return "Jogada inválida para este ponto da partida.";
    }
    return "Erro desconhecido.";
}

static int conta_humanos(void) {
    int j, n = 0;
    for (j = 0; j < partida_num_jogadores(partida); j++) {
        if (!computador[j]) n++;
    }
    return n;
}

/* Decide a próxima tela depois de cada jogada:
 *   - partida acabou           -> placar final
 *   - vez de um computador     -> tela do computador (só informação pública)
 *   - vez de outro humano      -> tela de troca, para esconder as cartas
 *   - o mesmo humano de antes  -> direto para o jogo (não há de quem esconder) */
static void segue_para_proxima_vez(void) {
    int vez;
    if (partida_encerrada(partida)) {
        if (!resultado_somado) {
            sessao_registra(&sessao, partida);   /* soma ao placar acumulado (uma vez só) */
            resultado_somado = true;
        }
        salvamento_grava(ARQUIVO_SALVO, &sessao, partida);
        tela = TELA_FIM;
        return;
    }
    vez = partida_vez(partida);
    if (computador[vez]) {
        tela = TELA_COMPUTADOR;
        computador_desde = GetTime();
        return;
    }
    if (ultimo_humano == -1 || (vez != ultimo_humano && conta_humanos() > 1)) {
        tela = TELA_TROCA;
        return;
    }
    ultimo_humano = vez;
    tela = TELA_JOGO;
    if (noticia_rodada[0] != '\0') {
        mostra_aviso(noticia_rodada, COR_OURO);
        noticia_rodada[0] = '\0';
    }
}

/* Prepara a interface para a partida atual (nova ou carregada). */
static void prepara_interface(void) {
    int i;
    for (i = 0; i < MESA_TAM; i++) revelou_em[i] = -10;
    preco = PRECO_PADRAO;
    oferta_selecionada = -1;
    editando_preco = false;
    noticia_rodada[0] = '\0';
    aviso[0] = '\0';
    ultimo_humano = -1;
    rolagem[0] = rolagem[1] = 0;
    distribuicao_em = -1;          /* cartas serão distribuídas ao abrir a mesa */
    cartas_tocadas = 0;
    for (i = 0; i < SLOTS_ANIM; i++) anim_oferta_id[i] = -1;   /* IDs recomeçam a cada partida */
    for (i = 0; i < MAX_CONTRATOS; i++) contrato_visto_em[i] = -1;
}

/* Começa uma partida com os lugares da sessão. A semente muda a cada
 * partida (hora atual + contador), para o baralho não se repetir. */
static void comeca_partida(void) {
    unsigned int semente = (unsigned int) time(NULL) * 2654435761u + contador_partidas++;
    if (partida != NULL) partida_libera(partida);
    partida = partida_cria(sessao.num_jogadores, semente);
    historico_inicia(&historico);
    resultado_somado = false;
    prepara_interface();
    salvamento_grava(ARQUIVO_SALVO, &sessao, partida);
    segue_para_proxima_vez();
}

/* Sessão nova (placar zerado) com os lugares escolhidos na tela inicial. */
static void nova_partida(int num_jogadores) {
    int lugar[MAX_JOGADORES], j;
    for (j = 0; j < MAX_JOGADORES; j++) {
        lugar[j] = computador[j] ? (int) nivel[j] : LUGAR_HUMANO;
    }
    sessao_inicia(&sessao, num_jogadores, lugar);
    fecha_edicao_nome();
    for (j = 0; j < num_jogadores; j++) {
        sessao_define_nome(&sessao, j, nomes_escolhidos[j]);
    }
    comeca_partida();
}

/* Carrega a partida salva e continua de onde parou. */
static void continua_partida_salva(void) {
    Sessao lida;
    Partida *p = salvamento_carrega(ARQUIVO_SALVO, &lida);
    int j;
    if (p == NULL) {
        salvo_estado = 0;
        mostra_aviso("Não foi possível carregar a partida salva.", COR_VENDA);
        return;
    }
    if (partida != NULL) partida_libera(partida);
    partida = p;
    sessao = lida;
    num_escolhido = sessao.num_jogadores;
    for (j = 0; j < MAX_JOGADORES; j++) {
        computador[j] = sessao.lugar[j] != LUGAR_HUMANO;
        if (computador[j]) nivel[j] = (NivelBot) sessao.lugar[j];
        if (j < sessao.num_jogadores) strcpy(nomes_escolhidos[j], sessao.nome[j]);
    }
    salvamento_refaz_historico(partida, &sessao, &historico);
    resultado_somado = partida_encerrada(partida);   /* já está somado no arquivo */
    prepara_interface();
    segue_para_proxima_vez();
}

/* Depois de qualquer ação válida: registra no histórico (a partir da
 * última jogada do replay), detecta fim de rodada, salva e passa a vez. */
static void depois_da_acao(int reveladas_antes) {
    const Mesa *m = partida_mesa(partida);
    const Replay *r = partida_replay(partida);
    int agora = mesa_num_reveladas(m);
    char s[TAM_LINHA];
    Jogada ultima;

    if (replay_jogada(r, replay_total(r) - 1, &ultima)) {
        sessao_descreve(&sessao, &ultima, s, sizeof(s));
        historico_adiciona(&historico, s);
        if (ultima.tipo == JOGADA_OFERTA) toca(SOM_OFERTA);
        else if (ultima.tipo == JOGADA_ACEITE) toca(SOM_NEGOCIO);
        else if (ultima.tipo == JOGADA_CANCELA) toca(SOM_CANCELA);
    }
    if (agora > reveladas_antes) {
        salvamento_texto_fim_rodada(partida, agora, s, sizeof(s));
        historico_adiciona(&historico, s);
        sprintf(noticia_rodada, "Rodada %d encerrada • carta revelada: %d", agora,
                m->pos[agora - 1].valor);
        revelou_em[agora - 1] = GetTime();
        toca(partida_encerrada(partida) ? SOM_FIM : SOM_RODADA);
    }
    oferta_selecionada = -1;
    editando_preco = false;
    preco = PRECO_PADRAO;   /* o próximo jogador não vê o preço que este digitou */
    rolagem[0] = rolagem[1] = 0;
    if (!partida_encerrada(partida)) {
        salvamento_grava(ARQUIVO_SALVO, &sessao, partida);   /* salva a cada jogada */
    }
    segue_para_proxima_vez();
}

/* ====================================================================== */
/* Tela: início                                                            */
/* ====================================================================== */

/* Digitação do nome na tela inicial (aceita letras com acento). */
static void fecha_edicao_nome(void) {
    if (editando_nome < 0) return;
    strcpy(nomes_escolhidos[editando_nome], buffer_nome);
    editando_nome = -1;
}

static void atualiza_nome_digitado(void) {
    int c;
    if (editando_nome < 0) return;
    while ((c = GetCharPressed()) != 0) {
        int bytes;
        const char *utf8 = CodepointToUTF8(c, &bytes);
        size_t n = strlen(buffer_nome);
        if (c >= 32 && n + (size_t) bytes < SESSAO_TAM_NOME - 1) {
            memcpy(buffer_nome + n, utf8, (size_t) bytes);
            buffer_nome[n + (size_t) bytes] = '\0';
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        size_t n = strlen(buffer_nome);
        while (n > 0 && (buffer_nome[n - 1] & 0xC0) == 0x80) n--;   /* volta a letra inteira */
        if (n > 0) n--;
        buffer_nome[n] = '\0';
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_TAB)) {
        fecha_edicao_nome();
    }
}

static void tela_inicio(void) {
    double t = GetTime();
    int i;
    const int valores[5] = {7, 3, 10, 5, 8};
    Rectangle b3 = {LARGURA / 2 - 130, 414, 120, 44};
    Rectangle b4 = {LARGURA / 2 + 10, 414, 120, 44};
    Rectangle bc = {LARGURA / 2 - 270, 598, 260, 52};
    Rectangle br = {LARGURA / 2 + 10, 598, 260, 52};
    Rectangle bs = {LARGURA / 2 - 360, 598, 300, 52};   /* com partida salva: 3 botões */
    Rectangle bn = {LARGURA / 2 - 48, 598, 220, 52};
    Rectangle bj = {LARGURA / 2 + 184, 598, 176, 52};
    bool digitando = editando_nome >= 0;
    const float larg_lugar = 210, espaco = 12;
    float x0 = (LARGURA - (num_escolhido * larg_lugar + (num_escolhido - 1) * espaco)) / 2;
    char s[64];

    DrawCircleGradient(LARGURA / 2, 230, 520, com_alfa(COR_FELTRO, 0.55f), com_alfa(COR_FUNDO, 0));

    for (i = 0; i < 5; i++) {
        float x = LARGURA / 2 - 2.5f * 96 + i * 96 + 8;
        float y = 54 + sinf((float) t * 1.6f + i * 0.9f) * 8;
        Rectangle r = {x, y, 80, 112};
        carta(r, (i % 2 == 0) ? CARTA_REVELADA : CARTA_ESCONDIDA, valores[i], 1);
    }

    texto_centro("CARD MARKETS", (Rectangle){0, 196, LARGURA, 90}, F_TITULO, 88, COR_TEXTO);
    texto_centro("Negocie contratos que valem a soma de 8 cartas escondidas.",
                 (Rectangle){0, 284, LARGURA, 30}, F_TEXTO, 20, COR_TEXTO_2);
    texto_centro("Compre se acha que a soma vai passar do preço. Venda se acha que vai ficar abaixo.",
                 (Rectangle){0, 314, LARGURA, 30}, F_TEXTO, 16, COR_TEXTO_3);

    /* quantidade de jogadores */
    texto_centro("Quantos jogadores?", (Rectangle){0, 378, LARGURA, 30}, F_FORTE, 18, COR_TEXTO_2);
    if (num_escolhido == 3) botao(b3, "3", COR_OURO, true, 22);
    else if (botao_leve(b3, "3", true, 22)) num_escolhido = 3;
    if (num_escolhido == 4) botao(b4, "4", COR_OURO, true, 22);
    else if (botao_leve(b4, "4", true, 22)) num_escolhido = 4;
    if (!digitando && tecla(KEY_THREE)) num_escolhido = 3;
    if (!digitando && tecla(KEY_FOUR)) num_escolhido = 4;

    /* quem joga em cada lugar: nome (clique para digitar) e humano/computador */
    texto_centro("Clique no nome para mudar e no tipo para trocar: humano, fácil, médio, difícil.",
                 (Rectangle){0, 466, LARGURA, 22}, F_FORTE, 15, COR_TEXTO_2);
    atualiza_nome_digitado();
    for (i = 0; i < num_escolhido; i++) {
        Rectangle r = {x0 + i * (larg_lugar + espaco), 494, larg_lugar, 86};
        Rectangle rn = {r.x + 36, r.y + 8, r.width - 46, 32};    /* nome */
        Rectangle rt = {r.x + 36, r.y + 46, r.width - 46, 30};   /* tipo */
        bool sobre_nome = sobre(rn), sobre_tipo = sobre(rt);

        if (sobre_nome || sobre_tipo) mao = true;
        if (clicou && sobre_nome) {
            fecha_edicao_nome();
            editando_nome = i;
            strcpy(buffer_nome, nomes_escolhidos[i]);
        } else if (clicou && sobre_tipo) {
            fecha_edicao_nome();
            /* humano -> fácil -> médio -> difícil -> humano */
            if (!computador[i]) {
                computador[i] = true;
                nivel[i] = NIVEL_FACIL;
            } else if (nivel[i] < NIVEL_DIFICIL) {
                nivel[i] = (NivelBot) (nivel[i] + 1);
            } else {
                computador[i] = false;
            }
        }

        caixa(r, 12, COR_PAINEL);
        contorno(r, 12, 2, computador[i] ? COR_BORDA : COR_JOGADOR[i]);
        DrawCircle((int) r.x + 20, (int) (r.y + 24), 8, COR_JOGADOR[i]);

        /* nome */
        caixa(rn, 8, editando_nome == i ? COR_FUNDO : (sobre_nome ? COR_PAINEL_2 : COR_PAINEL));
        if (editando_nome == i) contorno(rn, 8, 1.5f, COR_OURO);
        if (editando_nome == i) {
            sprintf(s, "%s%s", buffer_nome, ((int) (GetTime() * 2)) % 2 ? "|" : "");
            texto(s, rn.x + 8, rn.y + 6, F_FORTE, 17, COR_OURO);
        } else if (nomes_escolhidos[i][0] != '\0') {
            texto(nomes_escolhidos[i], rn.x + 8, rn.y + 6, F_FORTE, 17, COR_TEXTO);
        } else {
            sprintf(s, "Jogador %d", i + 1);
            texto(s, rn.x + 8, rn.y + 6, F_FORTE, 17, COR_TEXTO);
        }

        /* tipo */
        caixa(rt, 8, sobre_tipo ? COR_PAINEL_2 : COR_PAINEL);
        contorno(rt, 8, 1, COR_BORDA);
        if (computador[i]) sprintf(s, "Computador · %s", bot_nome_nivel(nivel[i]));
        else strcpy(s, "Humano");
        texto(s, rt.x + 8, rt.y + 6, F_TEXTO, 15, computador[i] ? COR_TEXTO_2 : COR_JOGADOR[i]);
    }
    if (clicou && digitando && editando_nome >= 0) {
        /* clique fora dos campos de nome encerra a digitação */
        int k;
        bool dentro = false;
        for (k = 0; k < num_escolhido; k++) {
            Rectangle rn = {x0 + k * (larg_lugar + espaco) + 36, 502, larg_lugar - 46, 32};
            if (sobre(rn)) dentro = true;
        }
        if (!dentro) fecha_edicao_nome();
    }
    digitando = editando_nome >= 0;

    /* existe partida salva? (verifica uma vez ao abrir a tela) */
    if (salvo_estado == -1) {
        Sessao lida;
        Partida *p = salvamento_carrega(ARQUIVO_SALVO, &lida);
        salvo_estado = (p != NULL);
        if (p != NULL) {
            salvo_encerrado = partida_encerrada(p);
            if (salvo_encerrado) {
                sprintf(salvo_texto, "%d jogadores • %d partida(s) na sessão", lida.num_jogadores,
                        lida.partidas);
            } else {
                sprintf(salvo_texto, "%d jogadores • rodada %d de %d", lida.num_jogadores,
                        partida_rodada(p), MESA_TAM);
            }
            partida_libera(p);
        }
    }

    if (salvo_estado == 1) {
        if (botao(bs, salvo_encerrado ? "Continuar sessão salva" : "Continuar partida salva",
                  COR_OURO, true, 19) || (!digitando && tecla(KEY_ENTER))) {
            continua_partida_salva();
            return;
        }
        texto_centro(salvo_texto, (Rectangle){bs.x, bs.y + bs.height + 6, bs.width, 18},
                     F_TEXTO, 13, COR_TEXTO_3);
        if (botao_leve(bn, "Nova partida", true, 18)) nova_partida(num_escolhido);
        if (botao_leve(bj, "Como jogar", true, 18)) mostrando_regras = true;
    } else {
        if (botao(bc, "Começar partida", COR_OURO, true, 20) || (!digitando && tecla(KEY_ENTER))) {
            nova_partida(num_escolhido);
        }
        if (botao_leve(br, "Como jogar", true, 18)) mostrando_regras = true;
    }

    texto_centro("Humanos se revezam no mesmo computador • Projeto de Estruturas de Dados – UFSCar",
                 (Rectangle){0, 684, LARGURA, 24}, F_TEXTO, 14, COR_TEXTO_3);
}

/* ====================================================================== */
/* Tela: troca de jogador (esconde as cartas de quem jogou antes)          */
/* ====================================================================== */

static void tela_troca(void) {
    int vez = partida_vez(partida);
    Color cor = COR_JOGADOR[vez];
    char s[TAM_LINHA];
    Rectangle b = {LARGURA / 2 - 160, 430, 320, 60};

    DrawCircleGradient(LARGURA / 2, 300, 460, com_alfa(cor, 0.18f), com_alfa(COR_FUNDO, 0));

    if (noticia_rodada[0] != '\0') {
        Vector2 m = medir(noticia_rodada, F_FORTE, 18);
        Rectangle r = {(LARGURA - m.x) / 2 - 22, 120, m.x + 44, 44};
        caixa(r, 22, com_alfa(COR_OURO, 0.15f));
        contorno(r, 22, 1.5f, COR_OURO);
        texto_centro(noticia_rodada, r, F_FORTE, 18, COR_OURO);
    }

    sprintf(s, "Rodada %d de %d", partida_rodada(partida), MESA_TAM);
    texto_centro(s, (Rectangle){0, 200, LARGURA, 30}, F_FORTE, 20, COR_TEXTO_2);
    sprintf(s, "Vez de %s", nome_de(vez));
    texto_centro(s, (Rectangle){0, 236, LARGURA, 90}, F_TITULO, 88, cor);
    texto_centro("Passe o computador. Os outros jogadores não devem olhar a tela.",
                 (Rectangle){0, 340, LARGURA, 30}, F_TEXTO, 20, COR_TEXTO_2);

    if (botao(b, "Mostrar minhas cartas", cor, true, 22) ||
        tecla(KEY_ENTER) || tecla(KEY_SPACE)) {
        tela = TELA_JOGO;
        ultimo_humano = vez;
        noticia_rodada[0] = '\0';
    }
    texto_centro("ou pressione Enter", (Rectangle){0, 500, LARGURA, 24}, F_TEXTO, 14, COR_TEXTO_3);
}

/* ====================================================================== */
/* Tela: jogo                                                              */
/* ====================================================================== */

static void barra_superior(int vez) {
    char s[64];
    int i, rodada = partida_rodada(partida);
    Rectangle som = {LARGURA - 24 - 96, 14, 96, 36};
    Rectangle regras = {som.x - 10 - 96, 14, 96, 36};
    float x;

    texto("CARD MARKETS", 24, 20, F_TITULO, 26, COR_TEXTO);
    if (botao_leve(som, som_ligado ? "Som: sim" : "Som: não", audio_ok, 15) || tecla(KEY_M)) {
        som_ligado = !som_ligado;
    }

    /* progresso das rodadas */
    sprintf(s, "Rodada %d de %d", rodada, MESA_TAM);
    texto_centro(s, (Rectangle){0, 12, LARGURA, 24}, F_FORTE, 18, COR_TEXTO);
    x = LARGURA / 2 - (MESA_TAM * 18) / 2.0f + 5;
    for (i = 0; i < MESA_TAM; i++) {
        Color c = (i < rodada - 1) ? COR_OURO : (i == rodada - 1 ? COR_TEXTO : COR_BORDA);
        DrawCircle((int) (x + i * 18), 46, i == rodada - 1 ? 5 : 4, c);
    }

    /* jogador da vez */
    if (computador[vez]) sprintf(s, "%s · computador %s", nome_de(vez), bot_nome_nivel(nivel[vez]));
    else sprintf(s, "%s", nome_de(vez));
    {
        Vector2 m = medir(s, F_FORTE, 20);
        Rectangle r = {regras.x - 20 - m.x - 44, 14, m.x + 44, 36};
        caixa(r, 18, com_alfa(COR_JOGADOR[vez], 0.18f));
        contorno(r, 18, 1.5f, COR_JOGADOR[vez]);
        DrawCircle((int) r.x + 18, (int) (r.y + 18), 6, COR_JOGADOR[vez]);
        texto(s, r.x + 32, r.y + 7, F_FORTE, 20, COR_TEXTO);
    }
    if (botao_leve(regras, "Regras", true, 16)) mostrando_regras = true;
}

static void painel_mesa(int vez, Estimativa e) {
    const Mesa *m = partida_mesa(partida);
    Rectangle p = {24, 72, 780, 268};
    char s[TAM_LINHA];
    int i;
    double t = GetTime();

    caixa(p, 16, COR_FELTRO_2);
    caixa((Rectangle){p.x + 4, p.y + 4, p.width - 8, p.height - 8}, 14, COR_FELTRO);
    contorno(p, 16, 1.5f, com_alfa(COR_OURO, 0.35f));
    texto("Mesa", p.x + 20, p.y + 14, F_FORTE, 18, COR_TEXTO);
    texto("a soma das 8 cartas é o valor final de cada contrato", p.x + 72, p.y + 17,
          F_TEXTO, 14, com_alfa(COR_TEXTO, 0.65f));

    /* distribuição: na primeira vez que a mesa aparece, as cartas descem do
     * alto, uma de cada vez (não acontece no replay) */
    if (distribuicao_em < 0 && vez != VISAO_TOTAL) {
        distribuicao_em = t;
    }
    for (i = 0; i < MESA_TAM; i++) {
        Rectangle r = {p.x + 28 + i * 92, p.y + 64, 80, 112};
        const PosicaoMesa *pos = &m->pos[i];
        if (vez != VISAO_TOTAL) {
            float k = (float) ((t - distribuicao_em - i * 0.09) / 0.45);
            if (k <= 0) continue;                       /* ainda não chegou */
            if (i >= cartas_tocadas) {
                toca(SOM_CARTA);
                cartas_tocadas = i + 1;
            }
            r.x += (p.x + p.width / 2 - 40 - r.x) * (1 - suaviza(k));
            r.y += (-180) * (1 - suaviza(k));
        }
        EstadoCarta est = pos->revelada ? CARTA_REVELADA
                        : (pos->visto_por == vez || vez == VISAO_TOTAL ? CARTA_MINHA : CARTA_ESCONDIDA);
        float giro = 1;

        if (pos->revelada && t - revelou_em[i] < 0.6) giro = (float) ((t - revelou_em[i]) / 0.6);
        carta(r, est, pos->valor, giro);

        if (est == CARTA_MINHA && vez != VISAO_TOTAL && t - distribuicao_em > 1.2) {
            etiqueta("SÓ VOCÊ", r.x + 9, r.y - 26, COR_OURO, COR_FUNDO);
        } else if (vez == VISAO_TOTAL && !pos->revelada) {
            /* replay: mostra quem tinha visto cada carta ainda escondida */
            if (pos->visto_por >= 0) {
                char curto[SESSAO_TAM_NOME];
                nome_curto(pos->visto_por, curto);
                sprintf(s, "%s viu", curto);
                etiqueta(s, r.x + 12, r.y - 26, com_alfa(COR_JOGADOR[pos->visto_por], 0.3f),
                         COR_JOGADOR[pos->visto_por]);
            } else {
                etiqueta("ninguém viu", r.x + 1, r.y - 26, COR_PAINEL_2, COR_TEXTO_2);
            }
        }
        if (i == mesa_num_reveladas(m)) {
            texto_centro("próxima", (Rectangle){r.x, r.y + r.height + 6, r.width, 18},
                         F_TEXTO, 13, com_alfa(COR_TEXTO, 0.6f));
        }
    }

    /* resumo do que o jogador sabe */
    if (vez == VISAO_TOTAL) {
        sprintf(s, "Replay: todas as cartas à mostra. Reveladas até aqui: %d.",
                mesa_num_reveladas(m));
        texto(s, p.x + 30, p.y + 214, F_TEXTO, 16, COR_TEXTO);
        sprintf(s, "Soma final: %d", mesa_soma(m));
        texto(s, p.x + 30, p.y + 236, F_FORTE, 16, COR_OURO);
        return;
    }
    if (vez == VISAO_PUBLICA) {
        sprintf(s, "Cartas reveladas: %d, que somam %d. As cartas dos jogadores ficam escondidas.",
                e.conhecidas, e.soma_conhecida);
    } else {
        sprintf(s, "Você conhece %d cartas, que somam %d.", e.conhecidas, e.soma_conhecida);
    }
    texto(s, p.x + 30, p.y + 214, F_TEXTO, 16, COR_TEXTO);
    sprintf(s, "Soma esperada: %.1f", e.media);
    texto(s, p.x + 30, p.y + 236, F_FORTE, 16, COR_OURO);
    sprintf(s, "possível: de %d a %d", e.minimo, e.maximo);
    texto(s, p.x + 30 + medir("Soma esperada: 00.0", F_FORTE, 16).x + 14, p.y + 237,
          F_TEXTO, 15, com_alfa(COR_TEXTO, 0.7f));
}

/* Lê dígitos digitados no campo de preço. */
static void atualiza_preco_digitado(void) {
    int c;
    if (!editando_preco) return;
    while ((c = GetCharPressed()) != 0) {
        size_t n = strlen(preco_digitado);
        if (c >= '0' && c <= '9' && n < 2) {
            preco_digitado[n] = (char) c;
            preco_digitado[n + 1] = '\0';
        }
    }
    if (tecla(KEY_BACKSPACE) && preco_digitado[0] != '\0') {
        preco_digitado[strlen(preco_digitado) - 1] = '\0';
    }
    if (tecla(KEY_ENTER) || tecla(KEY_KP_ENTER)) {
        editando_preco = false;
    }
    if (preco_digitado[0] != '\0') preco = atoi(preco_digitado);
}

static void fecha_edicao_preco(void) {
    if (!editando_preco) return;
    editando_preco = false;
    if (preco < PRECO_MIN) preco = PRECO_MIN;
    if (preco > PRECO_MAX) preco = PRECO_MAX;
}

static void tenta_ofertar(TipoOferta tipo) {
    int antes = mesa_num_reveladas(partida_mesa(partida));
    ResultadoAcao r;

    fecha_edicao_preco();
    r = partida_ofertar(partida, tipo, preco);
    if (r == ACAO_OK) {
        depois_da_acao(antes);
    } else {
        mostra_aviso(mensagem_erro(r), COR_VENDA);
    }
}

static void tenta_passar(void) {
    int antes = mesa_num_reveladas(partida_mesa(partida));
    fecha_edicao_preco();
    partida_passar(partida);
    depois_da_acao(antes);
}

static void painel_acoes(int vez) {
    const Jogador *j = partida_jogador(partida, vez);
    Rectangle p = {24, 352, 780, 168};
    Rectangle menos5 = {p.x + 20, p.y + 62, 44, 52};
    Rectangle menos = {p.x + 70, p.y + 62, 44, 52};
    Rectangle campo = {p.x + 120, p.y + 56, 104, 64};
    Rectangle mais = {p.x + 230, p.y + 62, 44, 52};
    Rectangle mais5 = {p.x + 280, p.y + 62, 44, 52};
    Rectangle bc = {p.x + 348, p.y + 54, 200, 66};
    Rectangle bv = {p.x + 560, p.y + 54, 200, 66};
    Rectangle bp = {p.x + 20, p.y + 126, 304, 30};
    char s[3][64];
    float x;
    int i;
    bool pode = jogador_pode_agir(j);

    painel(p, "Sua jogada", NULL);

    /* indicadores, alinhados à direita na linha do título */
    sprintf(s[0], "Ações: %d de %d", MAX_ACOES - j->acoes, MAX_ACOES);
    sprintf(s[1], "Contratos + ofertas: %d de %d", j->num_contratos + j->ofertas_abertas,
            MAX_CONTRATOS_JOGADOR);
    sprintf(s[2], "Passes seguidos: %d de %d", partida_passes_seguidos(partida),
            partida_num_jogadores(partida));
    x = p.x + p.width - 18;
    for (i = 2; i >= 0; i--) {
        x -= medir(s[i], F_FORTE, 13).x + 14;
        etiqueta(s[i], x, p.y + 14,
                 (i == 1 && !jogador_tem_espaco(j)) ? com_alfa(COR_VENDA, 0.3f) : COR_PAINEL_2,
                 COR_TEXTO_2);
        x -= 8;
    }

    /* preço */
    if (botao_leve(menos5, "−5", true, 18)) { fecha_edicao_preco(); preco -= 5; }
    if (botao_leve(menos, "−", true, 24)) { fecha_edicao_preco(); preco -= 1; }
    if (botao_leve(mais, "+", true, 24)) { fecha_edicao_preco(); preco += 1; }
    if (botao_leve(mais5, "+5", true, 18)) { fecha_edicao_preco(); preco += 5; }
    if (sobre(campo)) {
        float roda = GetMouseWheelMove();
        mao = true;
        if (roda != 0) { fecha_edicao_preco(); preco += (roda > 0) ? 1 : -1; }
        if (clicou) { editando_preco = true; preco_digitado[0] = '\0'; }
    } else if (clicou && editando_preco) {
        fecha_edicao_preco();
    }
    if (!editando_preco) {
        if (preco < PRECO_MIN) preco = PRECO_MIN;
        if (preco > PRECO_MAX) preco = PRECO_MAX;
    }
    caixa(campo, 12, COR_FUNDO);
    contorno(campo, 12, 2, editando_preco ? COR_OURO : COR_BORDA);
    if (editando_preco) {
        sprintf(s[0], "%s%s", preco_digitado, ((int) (GetTime() * 2)) % 2 ? "|" : " ");
        texto_centro(s[0], campo, F_TITULO, 40, COR_OURO);
    } else {
        sprintf(s[0], "%d", preco);
        texto_centro(s[0], campo, F_TITULO, 40, COR_TEXTO);
    }
    texto("preço", p.x + 20, p.y + 40, F_TEXTO, 13, COR_TEXTO_3);
    texto_direita(editando_preco ? "digite e tecle Enter" : "clique para digitar",
                  mais5.x + mais5.width, p.y + 40, F_TEXTO, 13, COR_TEXTO_3);

    /* ofertar */
    sprintf(s[0], "Ofertar COMPRA a %d", preco);
    if (botao(bc, s[0], COR_COMPRA, pode, 18) || (pode && !editando_preco && tecla(KEY_C))) {
        tenta_ofertar(OFERTA_COMPRA);
        return;
    }
    texto_centro("aposto que a soma passa do preço", (Rectangle){bc.x, bc.y + bc.height + 8, bc.width, 16},
                 F_TEXTO, 13, COR_TEXTO_3);
    sprintf(s[0], "Ofertar VENDA a %d", preco);
    if (botao(bv, s[0], COR_VENDA, pode, 18) || (pode && !editando_preco && tecla(KEY_V))) {
        tenta_ofertar(OFERTA_VENDA);
        return;
    }
    texto_centro("aposto que a soma fica abaixo", (Rectangle){bv.x, bv.y + bv.height + 8, bv.width, 16},
                 F_TEXTO, 13, COR_TEXTO_3);

    if (botao_leve(bp, "Passar a vez", true, 16) || (!editando_preco && tecla(KEY_P))) {
        tenta_passar();
        return;
    }
}

static void painel_historico(void) {
    Rectangle p = {24, 532, 780, 172};
    int i;
    painel(p, "Últimos acontecimentos", NULL);
    texto_direita("atalhos: C compra • V venda • P passar", p.x + p.width - 18, p.y + 17,
                  F_TEXTO, 13, COR_TEXTO_3);
    if (historico_total(&historico) == 0) {
        texto("A partida acabou de começar.", p.x + 20, p.y + 50, F_TEXTO, 15, COR_TEXTO_3);
    }
    for (i = 0; i < historico_total(&historico) && i < LINHAS_HISTORICO; i++) {
        const char *s = historico_recente(&historico, i);   /* mais nova em cima */
        Color c = (strncmp(s, "Fim da rodada", 13) == 0) ? COR_OURO
                : (i == 0 ? COR_TEXTO : COR_TEXTO_2);
        texto(s, p.x + 20, p.y + 46 + i * 17.5f, F_TEXTO, 15, c);
    }
}

/* Uma coluna do mercado (vendas ou compras). */
static void coluna_mercado(Rectangle area, TipoOferta tipo, int vez, int coluna) {
    Oferta v[MAX_OFERTAS_TELA];
    int n = mercado_lista(partida_mercado(partida), tipo, v, MAX_OFERTAS_TELA);
    const float alt = 40;
    int cabem = (int) ((area.height - 54) / alt);
    int i, max_rol;
    Color cor = (tipo == OFERTA_VENDA) ? COR_VENDA : COR_COMPRA;
    char s[64];

    texto(tipo == OFERTA_VENDA ? "Querem VENDER" : "Querem COMPRAR", area.x, area.y,
          F_FORTE, 17, cor);
    texto(tipo == OFERTA_VENDA ? "aceitar = você compra" : "aceitar = você vende",
          area.x, area.y + 22, F_TEXTO, 13, COR_TEXTO_3);

    max_rol = n - cabem > 0 ? n - cabem : 0;
    if (sobre(area)) {
        float roda = GetMouseWheelMove();
        if (roda < 0) rolagem[coluna]++;
        if (roda > 0) rolagem[coluna]--;
    }
    if (rolagem[coluna] > max_rol) rolagem[coluna] = max_rol;
    if (rolagem[coluna] < 0) rolagem[coluna] = 0;

    if (n == 0) {
        texto("nenhuma oferta", area.x, area.y + 56, F_TEXTO, 15, COR_TEXTO_3);
    }
    for (i = 0; i < cabem && i + rolagem[coluna] < n; i++) {
        Oferta *o = &v[i + rolagem[coluna]];
        Rectangle r = {area.x, area.y + 48 + i * alt, area.width, alt - 6};
        bool sel = (o->id == oferta_selecionada);
        bool em_cima = !somente_leitura && sobre(r);
        float novo = 0;   /* 1 = acabou de aparecer; 0 = já está há um tempo */

        /* oferta nova entra deslizando da direita e brilha (fora do replay) */
        if (tela != TELA_REPLAY) {
            int slot = o->id % SLOTS_ANIM;
            float k;
            if (anim_oferta_id[slot] != o->id) {
                anim_oferta_id[slot] = o->id;
                anim_oferta_t[slot] = GetTime();
            }
            k = (float) ((GetTime() - anim_oferta_t[slot]) / 0.35);
            r.x += 60 * (1 - suaviza(k));
            novo = k < 1 ? 1 - k : 0;
            if (GetTime() - anim_oferta_t[slot] < 1.2) novo = fmaxf(novo, (float) (1.2 - (GetTime() - anim_oferta_t[slot])) / 1.2f * 0.7f);
        }

        if (em_cima) mao = true;
        if (em_cima && clicou) oferta_selecionada = sel ? -1 : o->id;
        caixa(r, 8, sel ? com_alfa(COR_OURO, 0.16f) : (em_cima ? COR_PAINEL_2 : COR_FUNDO));
        if (sel) contorno(r, 8, 2, COR_OURO);
        else if (novo > 0) contorno(r, 8, 2, com_alfa(COR_JOGADOR[o->jogador], novo));
        DrawRectangleRec((Rectangle){r.x, r.y + 6, 4, r.height - 12}, COR_JOGADOR[o->jogador]);

        sprintf(s, "%d", o->preco);
        texto(s, r.x + 14, r.y + 4, F_TITULO, 26, COR_TEXTO);
        nome_curto(o->jogador, s);
        {
            float lc = etiqueta(s, r.x + 64, r.y + 7, com_alfa(COR_JOGADOR[o->jogador], 0.25f),
                                COR_JOGADOR[o->jogador]);
            if (o->jogador == vez) {
                etiqueta("sua", r.x + 64 + lc + 6, r.y + 7, COR_PAINEL_2, COR_TEXTO_2);
            }
        }
        sprintf(s, "#%d", o->id);
        texto_direita(s, r.x + r.width - 10, r.y + 9, F_TEXTO, 13, COR_TEXTO_3);
    }
    if (n > cabem) {
        sprintf(s, "%d–%d de %d (role a lista)", rolagem[coluna] + 1,
                rolagem[coluna] + cabem, n);
        texto(s, area.x, area.y + area.height - 14, F_TEXTO, 13, COR_TEXTO_3);
    }
}

static void painel_mercado(int vez) {
    Rectangle p = {820, 72, 436, 448};
    Rectangle ba = {p.x + 18, p.y + p.height - 62, p.width - 36, 46};
    Oferta o;
    bool existe;
    char s[TAM_LINHA];

    painel(p, "Mercado", "melhores ofertas no topo");
    coluna_mercado((Rectangle){p.x + 18, p.y + 50, 192, p.height - 122}, OFERTA_VENDA, vez, 0);
    coluna_mercado((Rectangle){p.x + 226, p.y + 50, 192, p.height - 122}, OFERTA_COMPRA, vez, 1);
    DrawLine((int) p.x + 218, (int) p.y + 54, (int) p.x + 218, (int) (p.y + p.height - 76), COR_BORDA);

    if (somente_leitura) {
        botao(ba, tela == TELA_REPLAY ? "Mercado neste ponto da partida" : "Vez do computador",
              COR_NEUTRO, false, 16);
        return;
    }
    existe = oferta_selecionada >= 0 &&
             mercado_busca(partida_mercado(partida), oferta_selecionada, &o);
    if (!existe) {
        oferta_selecionada = -1;
        botao(ba, "Clique numa oferta para aceitar", COR_NEUTRO, false, 16);
        return;
    }

    if (o.jogador == vez) {
        sprintf(s, "Cancelar minha oferta #%d", o.id);
        if (botao(ba, s, COR_TEXTO_2, true, 17)) {
            int antes = mesa_num_reveladas(partida_mesa(partida));
            ResultadoAcao r = partida_cancelar(partida, o.id);
            if (r == ACAO_OK) {
                depois_da_acao(antes);
            } else {
                mostra_aviso(mensagem_erro(r), COR_VENDA);
            }
        }
    } else {
        sprintf(s, "Aceitar: %s por %d", o.tipo == OFERTA_VENDA ? "COMPRAR" : "VENDER", o.preco);
        if (botao(ba, s, o.tipo == OFERTA_VENDA ? COR_COMPRA : COR_VENDA, true, 17)) {
            int antes = mesa_num_reveladas(partida_mesa(partida));
            ResultadoAcao r = partida_aceitar(partida, o.id);
            if (r == ACAO_OK) {
                depois_da_acao(antes);
            } else {
                mostra_aviso(mensagem_erro(r), COR_VENDA);
            }
        }
    }
}

/* Contrato recém-fechado brilha por 1,5 segundo (0 = sem brilho). */
static float brilho_contrato(int id) {
    if (tela == TELA_REPLAY || id < 0 || id >= MAX_CONTRATOS) return 0;
    if (contrato_visto_em[id] < 0) contrato_visto_em[id] = GetTime();
    return fmaxf(0, 1 - (float) (GetTime() - contrato_visto_em[id]) / 1.5f);
}

static void painel_contratos(int vez, Estimativa e) {
    const Jogador *j = partida_jogador(partida, vez);
    const ListaContratos *lc = partida_contratos(partida);
    Rectangle p = {820, 532, 436, 172};
    int i, total = 0;
    char s[TAM_LINHA];

    painel(p, "Seus contratos", NULL);
    if (j->num_contratos == 0) {
        texto("Nenhum ainda. Oferte ou aceite uma oferta.", p.x + 18, p.y + 50, F_TEXTO, 15, COR_TEXTO_3);
        return;
    }
    for (i = 0; i < j->num_contratos; i++) {
        const Contrato *c = contratos_get(lc, j->contratos[i]);
        bool comprei = (c->comprador == vez);
        float res = comprei ? e.media - c->preco : c->preco - e.media;
        float y = p.y + 46 + i * 22;
        float b = brilho_contrato(j->contratos[i]);
        total += (int) roundf(res);
        if (b > 0) caixa((Rectangle){p.x + 10, y - 2, p.width - 20, 22}, 6, com_alfa(COR_OURO, 0.25f * b));

        etiqueta(comprei ? "COMPRA" : "VENDA", p.x + 18, y, com_alfa(comprei ? COR_COMPRA : COR_VENDA, 0.2f),
                 comprei ? COR_COMPRA : COR_VENDA);
        sprintf(s, "%s %s por %d", comprei ? "de" : "para", nome_de(comprei ? c->vendedor : c->comprador),
                c->preco);
        texto(s, p.x + 90, y + 1, F_TEXTO, 15, COR_TEXTO);
        if (roundf(res) < 0) sprintf(s, "−%.0f", -res); else sprintf(s, "+%.0f", fabsf(res));
        texto_direita(s, p.x + p.width - 18, y + 1, F_FORTE, 15, res >= 0 ? COR_COMPRA : COR_VENDA);
    }
    (void) total;
    texto_direita("resultado se a soma for a esperada", p.x + p.width - 18, p.y + 17, F_TEXTO, 13, COR_TEXTO_3);
}

static void tela_jogo(void) {
    int vez = partida_vez(partida);

    if (!tutorial_visto && tutorial_passo < 0 && !mostrando_regras) {
        tutorial_passo = 0;   /* primeira partida: tour pela tela */
    }
    Estimativa e = mesa_estimativa(partida_mesa(partida), vez);

    atualiza_preco_digitado();
    barra_superior(vez);
    painel_mesa(vez, e);
    painel_mercado(vez);
    if (tela != TELA_JOGO) return;          /* a ação passou a vez */
    painel_acoes(vez);
    if (tela != TELA_JOGO) return;
    painel_historico();
    painel_contratos(vez, e);
}

/* ====================================================================== */
/* Tela: vez do computador (só informação pública)                         */
/* ====================================================================== */

#define ATRASO_NORMAL  0.9   /* segundos que o computador "pensa" */
#define ATRASO_RAPIDO  0.12

static void painel_computador(int vez) {
    Rectangle p = {24, 352, 780, 168};
    Rectangle bv = {p.x + p.width - 20 - 220, p.y + 112, 220, 40};
    char s[TAM_LINHA];
    int pontos = ((int) (GetTime() * 3)) % 4, i;

    painel(p, "Vez do computador", NULL);
    DrawCircle((int) p.x + 46, (int) p.y + 82, 14, COR_JOGADOR[vez]);
    sprintf(s, "%s está decidindo", nome_de(vez));
    texto(s, p.x + 72, p.y + 66, F_TITULO, 26, COR_TEXTO);
    for (i = 0; i < 3; i++) {
        DrawCircle((int) (p.x + 80 + medir(s, F_TITULO, 26).x + i * 14), (int) p.y + 86, 4,
                   i < pontos ? COR_JOGADOR[vez] : COR_BORDA);
    }
    {
        static const char *descricao[NUM_NIVEIS] = {
            "Nível fácil: estima a soma com erros e às vezes se distrai.",
            "Nível médio: decide pelas cartas que ele mesmo pode ver.",
            "Nível difícil: também tira pistas das ofertas dos outros jogadores.",
        };
        texto(descricao[nivel[vez]], p.x + 72, p.y + 100, F_TEXTO, 14, COR_TEXTO_2);
    }
    texto("Enter ou espaço: jogada imediata", p.x + 72, p.y + 124, F_TEXTO, 13, COR_TEXTO_3);
    if (botao_leve(bv, computador_rapido ? "Velocidade: rápida" : "Velocidade: normal", true, 15)) {
        computador_rapido = !computador_rapido;
    }
}

/* Todos os contratos da partida (são informação pública). */
static void painel_todos_contratos(void) {
    const ListaContratos *lc = partida_contratos(partida);
    Rectangle p = {820, 532, 436, 172};
    int i, n = contratos_total(lc), cabem = 6, inicio = n > cabem ? n - cabem : 0;
    char s[TAM_LINHA];

    painel(p, "Contratos da partida", NULL);
    if (n == 0) {
        texto("Nenhum negócio fechado ainda.", p.x + 18, p.y + 50, F_TEXTO, 15, COR_TEXTO_3);
    }
    for (i = inicio; i < n; i++) {
        const Contrato *c = contratos_get(lc, i);
        float y = p.y + 46 + (i - inicio) * 20;
        float b = brilho_contrato(i);
        if (b > 0) caixa((Rectangle){p.x + 10, y - 1, p.width - 20, 20}, 6, com_alfa(COR_OURO, 0.25f * b));
        DrawCircle((int) p.x + 24, (int) y + 9, 5, COR_JOGADOR[c->comprador]);
        sprintf(s, "%s comprou de %s por %d", nome_de(c->comprador), nome_de(c->vendedor), c->preco);
        texto(s, p.x + 36, y, F_TEXTO, 15, COR_TEXTO);
    }
}

static void tela_computador(void) {
    int vez = partida_vez(partida);
    double atraso = computador_rapido ? ATRASO_RAPIDO : ATRASO_NORMAL;

    somente_leitura = true;
    barra_superior(vez);
    painel_mesa(VISAO_PUBLICA, mesa_estimativa(partida_mesa(partida), VISAO_PUBLICA));
    painel_mercado(vez);
    painel_computador(vez);
    painel_historico();
    painel_todos_contratos();
    somente_leitura = false;

    /* com as regras abertas, o computador espera */
    if (mostrando_regras) {
        computador_desde = GetTime();
        return;
    }
    if (GetTime() - computador_desde >= atraso ||
        tecla(KEY_ENTER) || tecla(KEY_SPACE)) {
        char desc[TAM_LINHA];
        int antes = mesa_num_reveladas(partida_mesa(partida));
        bot_joga(partida, nivel[vez], desc, TAM_LINHA);
        depois_da_acao(antes);
    }
}

/* ====================================================================== */
/* Tela: fim de jogo                                                       */
/* ====================================================================== */

static void tela_fim(void) {
    const Mesa *m = partida_mesa(partida);
    const ListaContratos *lc = partida_contratos(partida);
    int soma = mesa_soma(m);
    int num = partida_num_jogadores(partida);
    int venc[MAX_JOGADORES], nv = partida_vencedores(partida, venc);
    int i, pos, maior = 1, ordem[MAX_JOGADORES];
    char s[TAM_LINHA];
    Rectangle pc = {24, 236, 600, 404};
    Rectangle pp = {644, 236, 612, 404};

    DrawCircleGradient(LARGURA / 2, 120, 520, com_alfa(COR_OURO, 0.10f), com_alfa(COR_FUNDO, 0));
    texto_centro("FIM DE JOGO", (Rectangle){0, 16, LARGURA, 50}, F_TITULO, 40, COR_TEXTO);

    /* cartas */
    for (i = 0; i < MESA_TAM; i++) {
        Rectangle r = {LARGURA / 2 - 4 * 76 - 60 + i * 76, 82, 64, 90};
        carta(r, CARTA_REVELADA, m->pos[i].valor, 1);
    }
    sprintf(s, "= %d", soma);
    texto(s, LARGURA / 2 + 4 * 76 - 44, 100, F_TITULO, 56, COR_OURO);
    texto_centro("valor final de cada contrato", (Rectangle){0, 182, LARGURA, 20}, F_TEXTO, 15, COR_TEXTO_2);

    /* vencedor */
    if (nv == 1) {
        sprintf(s, "Vencedor: %s", nome_de(venc[0]));
    } else {
        strcpy(s, "Empate:");
        for (i = 0; i < nv; i++) {
            char t[SESSAO_TAM_NOME + 4];
            snprintf(t, sizeof(t), "%s%s", i > 0 ? ", " : " ", nome_de(venc[i]));
            strcat(s, t);
        }
    }
    texto_centro(s, (Rectangle){0, 200, LARGURA, 36}, F_TITULO, 26, nv == 1 ? COR_JOGADOR[venc[0]] : COR_OURO);

    /* contratos */
    painel(pc, "Contratos", NULL);
    if (contratos_total(lc) == 0) {
        texto("Nenhum negócio foi fechado.", pc.x + 18, pc.y + 50, F_TEXTO, 16, COR_TEXTO_3);
    }
    for (i = 0; i < contratos_total(lc); i++) {
        const Contrato *c = contratos_get(lc, i);
        int rc = contrato_resultado(c, c->comprador, soma);
        float y = pc.y + 46 + i * 22;
        char curto[SESSAO_TAM_NOME];
        sprintf(s, "%s comprou de %s por %d", nome_de(c->comprador), nome_de(c->vendedor), c->preco);
        texto(s, pc.x + 18, y, F_TEXTO, 15, COR_TEXTO);
        nome_curto(c->comprador, curto);
        if (rc < 0) sprintf(s, "%s −%d", curto, -rc); else sprintf(s, "%s +%d", curto, rc);
        texto_direita(s, pc.x + 470, y, F_FORTE, 15, rc >= 0 ? COR_COMPRA : COR_VENDA);
        nome_curto(c->vendedor, curto);
        if (rc > 0) sprintf(s, "%s −%d", curto, rc); else sprintf(s, "%s +%d", curto, -rc);
        texto_direita(s, pc.x + pc.width - 18, y, F_FORTE, 15, -rc >= 0 ? COR_COMPRA : COR_VENDA);
    }

    /* destaques da partida (TAD Estatisticas) */
    {
        Estatisticas est = estatisticas_calcula(partida);
        float y = pc.y + 284;
        DrawLine((int) pc.x + 18, (int) y - 10, (int) (pc.x + pc.width - 18), (int) y - 10, COR_BORDA);
        texto("Destaques", pc.x + 18, y, F_FORTE, 17, COR_OURO);
        y += 26;
        if (est.melhor_jogador == SEM_DESTAQUE) {
            texto("Ninguém ganhou nem perdeu pontos nesta partida.", pc.x + 18, y, F_TEXTO, 15, COR_TEXTO_2);
        } else {
            const Contrato *cm = contratos_get(lc, est.melhor_contrato);
            sprintf(s, "Melhor negócio: %s ganhou +%d (contrato a %d)", nome_de(est.melhor_jogador),
                    est.melhor_resultado, cm->preco);
            texto(s, pc.x + 18, y, F_TEXTO, 15, COR_TEXTO);
            y += 21;
            cm = contratos_get(lc, est.pior_contrato);
            sprintf(s, "Pior negócio: %s perdeu −%d (contrato a %d)", nome_de(est.pior_jogador),
                    -est.pior_resultado, cm->preco);
            texto(s, pc.x + 18, y, F_TEXTO, 15, COR_TEXTO);
        }
        y += 21;
        if (est.mais_negociou != SEM_DESTAQUE) {
            sprintf(s, "Quem mais negociou: %s (%d contrato%s)", nome_de(est.mais_negociou),
                    est.contratos_de[est.mais_negociou], est.contratos_de[est.mais_negociou] == 1 ? "" : "s");
        } else {
            strcpy(s, est.contratos == 0 ? "Quem mais negociou: ninguém" : "Quem mais negociou: empate");
        }
        texto(s, pc.x + 18, y, F_TEXTO, 15, COR_TEXTO_2);
        y += 21;
        if (est.mais_ofertou != SEM_DESTAQUE) {
            sprintf(s, "Quem mais ofertou: %s (%d ofertas) • %d jogadas no total", nome_de(est.mais_ofertou),
                    est.ofertas_de[est.mais_ofertou], est.jogadas);
        } else {
            sprintf(s, "Quem mais ofertou: empate • %d jogadas no total", est.jogadas);
        }
        texto(s, pc.x + 18, y, F_TEXTO, 15, COR_TEXTO_2);
    }

    /* placar com barras (e, a partir da 2ª partida, o placar acumulado da sessão) */
    painel(pp, "Placar", "a soma dos pontos é sempre zero");
    if (sessao.partidas >= 2) {
        sprintf(s, "Sessão: %d partidas", sessao.partidas);
        texto_direita(s, pp.x + pp.width - 18, pp.y + 17, F_FORTE, 14, COR_OURO);
    }
    for (i = 0; i < num; i++) {
        int pts = partida_jogador(partida, i)->pontos;
        if (abs(pts) > maior) maior = abs(pts);
    }
    partida_classificacao(partida, ordem);          /* Insertion Sort no TAD Partida */
    for (pos = 0; pos < num; pos++) {
        int jog = ordem[pos];
        int pts = partida_jogador(partida, jog)->pontos;
        int lugar = partida_posicao(partida, jog);
        float y = pp.y + 70 + pos * 74;
        float meio = pp.x + 330, larg = 100.0f * abs(pts) / maior;

        sprintf(s, "%dº", lugar);
        texto(s, pp.x + 22, y + 3, F_TITULO, 26, lugar == 1 ? COR_OURO : COR_TEXTO_2);
        DrawCircle((int) pp.x + 76, (int) y + 18, 10, COR_JOGADOR[jog]);
        sprintf(s, "%s", nome_de(jog));
        texto(s, pp.x + 96, y + 6, F_FORTE, 20, COR_TEXTO);
        if (lugar == 1) estrela((Vector2){pp.x + 96 + medir(s, F_FORTE, 20).x + 18, y + 18}, 10, COR_OURO);
        if (computador[jog]) sprintf(s, "computador %s", bot_nome_nivel(nivel[jog]));
        else strcpy(s, "humano");
        texto(s, pp.x + 96, y + 30, F_TEXTO, 13, COR_TEXTO_3);
        DrawLine((int) meio, (int) y - 4, (int) meio, (int) y + 40, COR_BORDA);
        if (pts >= 0) {
            caixa((Rectangle){meio, y + 6, larg, 24}, 6, COR_COMPRA);
        } else {
            caixa((Rectangle){meio - larg, y + 6, larg, 24}, 6, COR_VENDA);
        }
        if (pts < 0) sprintf(s, "−%d", -pts); else sprintf(s, "+%d", pts);
        if (pts >= 0) texto(s, meio + larg + 10, y + 5, F_TITULO, 22, COR_TEXTO);
        else texto_direita(s, meio - larg - 10, y + 5, F_TITULO, 22, COR_TEXTO);

        if (sessao.partidas >= 2) {
            int acc = sessao.pontos[jog];
            if (acc < 0) sprintf(s, "−%d", -acc); else sprintf(s, "+%d", acc);
            texto_direita(s, pp.x + pp.width - 18, y + 4, F_TITULO, 20,
                          acc >= 0 ? COR_COMPRA : COR_VENDA);
            sprintf(s, "%d vitória%s", sessao.vitorias[jog], sessao.vitorias[jog] == 1 ? "" : "s");
            texto_direita(s, pp.x + pp.width - 18, y + 30, F_TEXTO, 13, COR_TEXTO_3);
        }
    }
    if (sessao.partidas >= 2) {
        DrawLine((int) pp.x + 496, (int) pp.y + 60, (int) pp.x + 496, (int) (pp.y + pp.height - 20), COR_BORDA);
    }

    if (botao((Rectangle){LARGURA / 2 - 350, 656, 240, 48}, "Próxima partida", COR_OURO, true, 19)) {
        comeca_partida();   /* mesma mesa: o placar da sessão continua somando */
        return;
    }
    if (botao_leve((Rectangle){LARGURA / 2 - 98, 656, 196, 48}, "Ver replay", true, 18)) {
        abre_replay();
        return;
    }
    if (botao_leve((Rectangle){LARGURA / 2 + 110, 656, 240, 48}, "Menu inicial", true, 18)) {
        salvo_estado = -1;   /* a tela inicial verifica de novo a partida salva */
        tela = TELA_INICIO;
    }
}

/* ====================================================================== */
/* Tela: replay (rever a partida jogada por jogada)                        */
/* ====================================================================== */

#define TEMPO_POR_JOGADA 0.6   /* segundos entre jogadas no modo "Reproduzir" */

static Jogada *jogadas_replay = NULL;   /* cópia das jogadas, para a linha do tempo */
static int total_replay = 0;

/* Recria a partida até a jogada k (0 = início). */
static void replay_vai_para(int k) {
    if (k < 0) k = 0;
    if (k > total_replay) k = total_replay;
    passo = k;
    if (vista != NULL) partida_libera(vista);
    vista = partida_reconstroi(partida_num_jogadores(partida), partida_semente(partida),
                               partida_replay(partida), passo);
}

static void fecha_replay(void) {
    if (vista != NULL) partida_libera(vista);
    vista = NULL;
    free(jogadas_replay);
    jogadas_replay = NULL;
    total_replay = 0;
    tocando = false;
}

static void abre_replay(void) {
    const Replay *r = partida_replay(partida);
    fecha_replay();
    total_replay = replay_total(r);
    jogadas_replay = malloc((total_replay > 0 ? total_replay : 1) * sizeof(Jogada));
    if (jogadas_replay == NULL) {
        mostra_aviso("Erro: memória insuficiente para o replay.", COR_VENDA);
        return;
    }
    replay_copia(r, jogadas_replay, total_replay);
    replay_vai_para(0);
    tela = TELA_REPLAY;
}

static void barra_replay(void) {
    char s[TAM_LINHA];
    Rectangle voltar = {LARGURA - 24 - 190, 14, 190, 36};
    int rodada = vista != NULL ? partida_rodada(vista) : 1;

    texto("CARD MARKETS", 24, 20, F_TITULO, 26, COR_TEXTO);
    texto_centro("Replay da partida", (Rectangle){0, 10, LARGURA, 24}, F_FORTE, 18, COR_OURO);
    sprintf(s, "jogada %d de %d • rodada %d", passo, total_replay, rodada);
    texto_centro(s, (Rectangle){0, 36, LARGURA, 20}, F_TEXTO, 14, COR_TEXTO_2);
    if (botao_leve(voltar, "Voltar ao placar", true, 16) || tecla(KEY_ESCAPE)) {
        fecha_replay();
        tela = TELA_FIM;
    }
}

static void painel_controles_replay(void) {
    Rectangle p = {24, 352, 780, 168};
    Rectangle barra = {p.x + 20, p.y + 62, p.width - 40, 12};
    Rectangle b1 = {p.x + 20, p.y + 100, 120, 44};
    Rectangle b2 = {p.x + 150, p.y + 100, 120, 44};
    Rectangle b3 = {p.x + 280, p.y + 100, 220, 44};
    Rectangle b4 = {p.x + 510, p.y + 100, 120, 44};
    Rectangle b5 = {p.x + 640, p.y + 100, 120, 44};
    float frac = total_replay > 0 ? (float) passo / total_replay : 0;
    int i;

    painel(p, "Controles", "setas: jogada a jogada • espaço: reproduzir");

    /* barra de progresso, com marcas onde cada rodada começa; clique para pular */
    caixa(barra, 6, COR_FUNDO);
    caixa((Rectangle){barra.x, barra.y, barra.width * frac, barra.height}, 6, COR_OURO);
    for (i = 1; i < total_replay; i++) {
        if (jogadas_replay[i].rodada != jogadas_replay[i - 1].rodada) {
            float x = barra.x + barra.width * i / total_replay;
            DrawLine((int) x, (int) barra.y - 4, (int) x, (int) (barra.y + barra.height + 4), COR_TEXTO_2);
        }
    }
    {
        Rectangle area = {barra.x, barra.y - 8, barra.width, barra.height + 16};
        if (sobre(area)) {
            mao = true;
            if (clicou) {
                tocando = false;
                replay_vai_para((int) ((mouse.x - barra.x) / barra.width * total_replay + 0.5f));
            }
        }
    }

    if (botao_leve(b1, "« Início", true, 16) || tecla(KEY_HOME)) {
        tocando = false;
        replay_vai_para(0);
    }
    if (botao_leve(b2, "Voltar", passo > 0, 16) || tecla(KEY_LEFT)) {
        tocando = false;
        replay_vai_para(passo - 1);
    }
    if (botao(b3, tocando ? "Pausar" : "Reproduzir", COR_OURO, true, 18) || tecla(KEY_SPACE)) {
        if (!tocando && passo >= total_replay) replay_vai_para(0);   /* no fim: recomeça */
        tocando = !tocando;
        proximo_passo_em = GetTime() + TEMPO_POR_JOGADA;
    }
    if (botao_leve(b4, "Avançar", passo < total_replay, 16) || tecla(KEY_RIGHT)) {
        tocando = false;
        replay_vai_para(passo + 1);
    }
    if (botao_leve(b5, "Fim »", true, 16) || tecla(KEY_END)) {
        tocando = false;
        replay_vai_para(total_replay);
    }
}

static void painel_linha_do_tempo(void) {
    Rectangle p = {24, 532, 780, 172};
    int primeira = passo - 4, i, k;
    char s[TAM_LINHA], linha[TAM_LINHA + 16];

    painel(p, "Linha do tempo", "clique numa jogada para ir até ela");
    if (primeira > total_replay - 7) primeira = total_replay - 7;
    if (primeira < 0) primeira = 0;
    if (total_replay == 0) {
        texto("Nenhuma jogada nesta partida.", p.x + 20, p.y + 50, F_TEXTO, 15, COR_TEXTO_3);
    }
    for (k = 0; k < 7 && primeira + k < total_replay; k++) {
        const Jogada *j;
        Rectangle r = {p.x + 14, p.y + 42 + k * 18.0f, p.width - 28, 18};
        bool feita, atual;
        i = primeira + k;
        j = &jogadas_replay[i];
        feita = i < passo;
        atual = i == passo - 1;
        if (sobre(r)) {
            mao = true;
            if (clicou) {
                tocando = false;
                replay_vai_para(i + 1);
            }
        }
        if (atual) caixa(r, 6, com_alfa(COR_OURO, 0.16f));
        sessao_descreve(&sessao, j, s, sizeof(s));
        sprintf(linha, "R%d   %s", j->rodada, s);
        texto(linha, r.x + 8, r.y + 1, F_TEXTO, 15,
              atual ? COR_OURO : (feita ? COR_TEXTO : COR_TEXTO_3));
    }
}

static void tela_replay(void) {
    Partida *real = partida;

    if (vista == NULL) {   /* não foi possível recriar: volta ao placar */
        fecha_replay();
        tela = TELA_FIM;
        return;
    }
    if (tocando && !mostrando_regras && GetTime() >= proximo_passo_em) {
        if (passo < total_replay) {
            replay_vai_para(passo + 1);
            proximo_passo_em = GetTime() + TEMPO_POR_JOGADA;
        } else {
            tocando = false;
        }
    }

    /* Os painéis desenham a variável global "partida"; durante o replay ela
     * aponta para a partida recriada até o passo atual, só para leitura. */
    partida = vista;
    somente_leitura = true;
    painel_mesa(VISAO_TOTAL, mesa_estimativa(partida_mesa(vista), VISAO_TOTAL));
    painel_mercado(VISAO_TOTAL);
    painel_todos_contratos();
    somente_leitura = false;
    partida = real;

    painel_controles_replay();
    if (tela != TELA_REPLAY) return;
    painel_linha_do_tempo();
    barra_replay();
}

/* ====================================================================== */
/* Janela de regras                                                        */
/* ====================================================================== */

static void janela_regras(void) {
    static const char *linhas[] = {
        "Há 8 cartas viradas na mesa, com valores de 1 a 10. A soma delas é o valor final",
        "de cada contrato: fica entre 12 e 76, e a média esperada é 44.",
        "",
        "Cada jogador viu 2 dessas cartas em segredo (marcadas com SÓ VOCÊ).",
        "",
        "COMPRAR a um preço = apostar que a soma vai dar MAIS que o preço.",
        "VENDER a um preço = apostar que a soma vai dar MENOS que o preço.",
        "",
        "Na sua vez, faça uma ação: ofertar compra, ofertar venda, aceitar uma oferta",
        "ou cancelar uma oferta sua. Ou passe a vez.",
        "",
        "Limites: 5 ações por rodada e 5 entre contratos e ofertas abertas.",
        "",
        "Quando todos passam em sequência, uma carta é revelada e as ofertas abertas",
        "são canceladas. Contratos fechados continuam valendo.",
        "",
        "Depois da 8ª carta: quem comprou ganha (soma − preço) e quem vendeu ganha",
        "(preço − soma). Vence quem tiver mais pontos.",
    };
    Rectangle p = {LARGURA / 2 - 380, 70, 760, 580};
    Rectangle bf = {p.x + p.width / 2 - 100, p.y + p.height - 66, 200, 46};
    Rectangle bt = {p.x + p.width / 2 + 10, p.y + p.height - 66, 200, 46};
    size_t i;
    if (tela == TELA_JOGO) bf.x = p.x + p.width / 2 - 210;   /* dois botões lado a lado */

    DrawRectangle(0, 0, LARGURA, ALTURA, com_alfa(BLACK, 0.7f));
    caixa(p, 18, COR_PAINEL);
    contorno(p, 18, 1.5f, COR_BORDA);
    texto("Como jogar", p.x + 32, p.y + 26, F_TITULO, 32, COR_TEXTO);
    for (i = 0; i < sizeof(linhas) / sizeof(linhas[0]); i++) {
        texto(linhas[i], p.x + 32, p.y + 82 + i * 23.0f, F_TEXTO, 17, COR_TEXTO_2);
    }
    if (botao(bf, "Entendi", COR_OURO, true, 18) || IsKeyPressed(KEY_ESCAPE)) {
        mostrando_regras = false;
    }
    if (tela == TELA_JOGO && botao_leve(bt, "Tour pela tela", true, 17)) {
        mostrando_regras = false;
        tutorial_passo = 0;
    }
}

/* ====================================================================== */
/* Tutorial: tour pela tela do jogo (aparece na primeira partida)          */
/* ====================================================================== */

typedef struct {
    Rectangle destaque;      /* parte da tela que fica acesa */
    Vector2 caixa;           /* onde fica a caixa de explicação */
    const char *titulo;
    const char *linhas[4];
} PassoTutorial;

static const PassoTutorial TUTORIAL[] = {
    {{24, 72, 780, 268}, {832, 96}, "A mesa",
     {"Estas são as 8 cartas. A soma delas é o valor",
      "final de cada contrato. As cartas douradas, com",
      "SÓ VOCÊ, são as 2 que você viu em segredo.",
      "A cada rodada, uma carta é revelada a todos."}},
    {{36, 272, 560, 60}, {620, 236}, "Soma esperada",
     {"É uma estimativa da soma, feita com as cartas que",
      "você conhece e as que ainda podem aparecer.",
      "Use-a para decidir por quanto comprar ou vender.", NULL}},
    {{24, 352, 780, 168}, {832, 336}, "Sua jogada",
     {"Escolha o preço e clique em COMPRA se acha que a",
      "soma vai passar dele, ou em VENDA se acha que vai",
      "ficar abaixo. Cada oferta usa uma das 5 ações",
      "que você tem por rodada."}},
    {{820, 72, 436, 448}, {372, 140}, "Mercado",
     {"Aqui ficam as ofertas de todos, as melhores no topo.",
      "Clique numa oferta e depois em Aceitar para fechar",
      "o negócio na hora. Ofertas suas podem ser",
      "canceladas do mesmo jeito."}},
    {{820, 532, 436, 172}, {372, 524}, "Seus contratos",
     {"Os negócios que você fechou ficam aqui, com quanto",
      "você ganharia se a soma fosse a esperada.",
      "Cada jogador pode ter no máximo 5 contratos e",
      "ofertas abertas ao mesmo tempo."}},
    {{24, 532, 780, 172}, {832, 470}, "Acontecimentos",
     {"Aqui aparece o que cada um fez. Quando todos",
      "passam a vez seguidos, uma carta é revelada e as",
      "ofertas abertas somem. Depois da 8ª carta, quem",
      "comprou ganha soma − preço; quem vendeu, o contrário."}},
};
#define PASSOS_TUTORIAL ((int) (sizeof(TUTORIAL) / sizeof(TUTORIAL[0])))

static void termina_tutorial(void) {
    tutorial_passo = -1;
    tutorial_visto = true;
    grava_configuracao();   /* não aparece sozinho de novo */
}

static void janela_tutorial(void) {
    const PassoTutorial *t = &TUTORIAL[tutorial_passo];
    Rectangle d = t->destaque;
    Rectangle c = {t->caixa.x, t->caixa.y, 424, 0};
    Rectangle bp, bs;
    Color sombra = com_alfa(BLACK, 0.72f);
    char s[32];
    int i, linhas = 0;
    bool ultimo = tutorial_passo == PASSOS_TUTORIAL - 1;

    /* escurece tudo, menos a parte destacada */
    DrawRectangle(0, 0, LARGURA, (int) d.y, sombra);
    DrawRectangle(0, (int) (d.y + d.height), LARGURA, ALTURA - (int) (d.y + d.height), sombra);
    DrawRectangle(0, (int) d.y, (int) d.x, (int) d.height, sombra);
    DrawRectangle((int) (d.x + d.width), (int) d.y, LARGURA - (int) (d.x + d.width), (int) d.height, sombra);
    contorno((Rectangle){d.x - 4, d.y - 4, d.width + 8, d.height + 8}, 16, 3, COR_OURO);

    /* caixa de explicação */
    for (i = 0; i < 4 && t->linhas[i] != NULL; i++) linhas++;
    c.height = 70 + linhas * 21.0f + 64;
    caixa(c, 14, COR_PAINEL);
    contorno(c, 14, 2, COR_OURO);
    texto(t->titulo, c.x + 20, c.y + 16, F_TITULO, 24, COR_OURO);
    sprintf(s, "%d de %d", tutorial_passo + 1, PASSOS_TUTORIAL);
    texto_direita(s, c.x + c.width - 20, c.y + 22, F_TEXTO, 14, COR_TEXTO_3);
    for (i = 0; i < linhas; i++) {
        texto(t->linhas[i], c.x + 20, c.y + 56 + i * 21.0f, F_TEXTO, 15, COR_TEXTO);
    }
    bs = (Rectangle){c.x + 20, c.y + c.height - 54, 150, 38};
    bp = (Rectangle){c.x + c.width - 20 - 190, c.y + c.height - 54, 190, 38};
    if (botao_leve(bs, "Pular tour", true, 15) || IsKeyPressed(KEY_ESCAPE)) {
        termina_tutorial();
        return;
    }
    if (botao(bp, ultimo ? "Começar a jogar" : "Próximo", COR_OURO, true, 16) ||
        IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_RIGHT)) {
        if (ultimo) termina_tutorial();
        else tutorial_passo++;
    }
}

/* ====================================================================== */
/* Programa principal                                                      */
/* ====================================================================== */

int main(void) {
    RenderTexture2D alvo;

#if defined(PLATFORM_WEB)
    /* no navegador a tela fica sempre em 1280x720; a página ajusta o tamanho */
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
#endif
    InitWindow(LARGURA, ALTURA, "Card Markets");
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);           /* Esc não fecha o jogo (fecha as regras) */
    SetTargetFPS(60);
    carrega_fontes();
    carrega_sons();
    le_configuracao();
    alvo = LoadRenderTexture(LARGURA, ALTURA);
    SetTextureFilter(alvo.texture, TEXTURE_FILTER_BILINEAR);

    while (!WindowShouldClose() && !sair) {
        float escala = fminf((float) GetScreenWidth() / LARGURA, (float) GetScreenHeight() / ALTURA);
        float dx = (GetScreenWidth() - LARGURA * escala) / 2;
        float dy = (GetScreenHeight() - ALTURA * escala) / 2;
        Vector2 m = GetMousePosition();

        mouse = (Vector2){(m.x - dx) / escala, (m.y - dy) / escala};
        clicou = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        mao = false;

        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

        BeginTextureMode(alvo);
        ClearBackground(COR_FUNDO);
        if (mostrando_regras || tutorial_passo >= 0) {
            /* com as regras ou o tutorial abertos, a tela de trás não recebe
             * cliques nem teclas */
            bool c = clicou;
            Vector2 mm = mouse;
            clicou = false;
            mouse = (Vector2){-1000, -1000};
            entrada_bloqueada = true;
            switch (tela) {
                case TELA_INICIO: tela_inicio(); break;
                case TELA_TROCA:  tela_troca();  break;
                case TELA_JOGO:   tela_jogo();   break;
                case TELA_COMPUTADOR: tela_computador(); break;
                case TELA_FIM:    tela_fim();    break;
                case TELA_REPLAY: tela_replay(); break;
            }
            clicou = c;
            mouse = mm;
            mao = false;
            entrada_bloqueada = false;
            if (mostrando_regras) janela_regras();
            else if (tutorial_passo >= 0) janela_tutorial();
        } else {
            switch (tela) {
                case TELA_INICIO: tela_inicio(); break;
                case TELA_TROCA:  tela_troca();  break;
                case TELA_JOGO:   tela_jogo();   break;
                case TELA_COMPUTADOR: tela_computador(); break;
                case TELA_FIM:    tela_fim();    break;
                case TELA_REPLAY: tela_replay(); break;
            }
        }

        /* aviso rápido (erros) */
        if (aviso[0] != '\0' && GetTime() < aviso_ate) {
            float a = fminf(1.0f, (float) (aviso_ate - GetTime()) * 2);
            Vector2 tm = medir(aviso, F_FORTE, 17);
            Rectangle r = {(LARGURA - tm.x) / 2 - 24, ALTURA - 76, tm.x + 48, 44};
            caixa(r, 22, com_alfa(COR_FUNDO, 0.95f * a));
            contorno(r, 22, 2, com_alfa(aviso_cor, a));
            texto_centro(aviso, r, F_FORTE, 17, com_alfa(COR_TEXTO, a));
        }
        EndTextureMode();

        SetMouseCursor(mao ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(alvo.texture, (Rectangle){0, 0, LARGURA, -ALTURA},
                       (Rectangle){dx, dy, LARGURA * escala, ALTURA * escala},
                       (Vector2){0, 0}, 0, WHITE);
        EndDrawing();
    }

    fecha_replay();
    UnloadRenderTexture(alvo);
    libera_fontes();
    libera_sons();
    if (partida != NULL) partida_libera(partida);
    CloseWindow();
    return 0;
}
