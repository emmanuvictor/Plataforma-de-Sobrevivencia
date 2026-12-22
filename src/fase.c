#include "fase.h"
#include "game_state.h"
#include "init.h"
#include <string.h>

// ============================================================
// Estado das Fases
// ============================================================
static char caminho_atual[256] = FASE_INICIAL;
static char caminho_proxima[256] = "";
static char nome_fase[128] = "";

// Fundo carregado pela fase (reaproveitado se a proxima usar o mesmo)
static char caminho_fundo[256] = "";
static ALLEGRO_BITMAP *fundo_carregado = NULL;

// ============================================================
// Funcoes Auxiliares
// ============================================================
// Converte 'altura a partir da base da tela' para coordenada Y
static float y_da_altura (float altura) {
    return SCREEN_H - altura;
}

// Remove espacos e quebra de linha do inicio e do fim
static void aparar (char *texto) {
    char *inicio = texto;
    while (*inicio == ' ' || *inicio == '\t') {
        inicio++;
    }
    memmove (texto, inicio, strlen (inicio) + 1);

    int n = strlen (texto);
    while (n > 0 && (texto[n - 1] == '\n' || texto[n - 1] == '\r' ||
                     texto[n - 1] == ' ' || texto[n - 1] == '\t')) {
        texto[--n] = '\0';
    }
}

static void carregar_fundo (const char *caminho) {
    if (fundo_carregado && strcmp (caminho, caminho_fundo) == 0) {
        fundo_atual = fundo_carregado;
        return;
    }

    if (fundo_carregado) {
        al_destroy_bitmap (fundo_carregado);
        fundo_carregado = NULL;
    }

    fundo_carregado = al_load_bitmap (caminho);
    if (fundo_carregado) {
        snprintf (caminho_fundo, sizeof (caminho_fundo), "%s", caminho);
        fundo_atual = fundo_carregado;
    } else {
        fprintf (stderr, "Aviso: falha ao carregar o fundo '%s', usando o padrao.\n", caminho);
        caminho_fundo[0] = '\0';
        fundo_atual = fundo_imagem;
    }
}

// Apaga tudo da fase anterior e aplica os valores padrao
static void limpar_fase() {
    for (int i = 0; i < MAX_INIMIGOS; i++) {
        lista_inimigos[i].ativo = false;
    }
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        lista_plataformas[i].ativa = false;
        lista_plataformas[i].quebravel = false;
    }
    for (int i = 0; i < MAX_ESPINHOS; i++) {
        lista_espinhos[i].ativa = false;
    }
    total_checkpoints = 0;
    checkpoint_atual = -1;

    tamanho_nivel = 4000;
    fundo_atual = fundo_imagem;
    tem_npc = false;
    tem_porta = false;
    pocao_ativa = false;
    caminho_proxima[0] = '\0';
    nome_fase[0] = '\0';
}

// ============================================================
// Funcao Carrega uma Fase do Arquivo
// ============================================================
static bool carregar_fase (const char *caminho) {
    FILE *f = fopen (caminho, "r");
    if (!f) {
        fprintf (stderr, "Erro: nao foi possivel abrir a fase '%s'\n", caminho);
        return false;
    }

    limpar_fase();

    char linha[512];
    int num_linha = 0;

    while (fgets (linha, sizeof (linha), f)) {
        num_linha++;

        // Ignora comentarios e linhas vazias
        char *comentario = strchr (linha, '#');
        if (comentario) {
            *comentario = '\0';
        }

        char tipo[32];
        int lidos = 0;
        if (sscanf (linha, "%31s%n", tipo, &lidos) != 1) {
            continue;
        }
        char *resto = linha + lidos;

        float a, b, c, d, e;
        char texto[256];
        int qtd = sscanf (resto, "%f %f %f %f %f", &a, &b, &c, &d, &e);
        int precisa = 0; // Quantos numeros o tipo exige

        // --- 1. Configuracao da fase ---
        if (strcmp (tipo, "nome") == 0) {
            snprintf (nome_fase, sizeof (nome_fase), "%s", resto);
            aparar (nome_fase);
        }
        else if (strcmp (tipo, "fundo") == 0) {
            if (sscanf (resto, "%255s", texto) == 1) carregar_fundo (texto);
        }
        else if (strcmp (tipo, "proxima") == 0) {
            if (sscanf (resto, "%255s", texto) == 1) {
                snprintf (caminho_proxima, sizeof (caminho_proxima), "%s", texto);
            }
        }
        else if (strcmp (tipo, "tamanho") == 0) {
            precisa = 1;
            if (qtd >= 1) tamanho_nivel = (int)a;
        }

        // --- 2. Personagens e objetos ---
        else if (strcmp (tipo, "jogador") == 0) {
            precisa = 1;
            if (qtd >= 1) player_x = a;
        }
        else if (strcmp (tipo, "npc") == 0) {
            precisa = 1;
            if (qtd >= 1) {
                npc_x = a;
                npc_y = SCREEN_H - al_get_bitmap_height (npc_dormindo_image) + 40;
                tem_npc = true;
            }
        }
        else if (strcmp (tipo, "porta") == 0) {
            precisa = 2;
            if (qtd >= 2) {
                porta_x = a;
                porta_y = y_da_altura (b) - al_get_bitmap_height (porta_imagem) * ESCALA_PORTA;
                tem_porta = true;
            }
        }
        else if (strcmp (tipo, "ursinho") == 0) {
            precisa = 2;
            if (qtd >= 2) {
                pocao_x = a;
                pocao_y = y_da_altura (b);
                pocao_ativa = true;
            }
        }

        // --- 3. Inimigos ---
        else if (strcmp (tipo, "fantasma") == 0) {
            precisa = 5;
            if (qtd >= 5) criar_inimigo (a, y_da_altura (b), c, d, e, 0, fantasma_frames[0]);
        }
        else if (strcmp (tipo, "corvo") == 0) {
            precisa = 5;
            if (qtd >= 5) criar_inimigo (a, y_da_altura (b), c, d, e, 1, corvo_frames[0]);
        }

        // --- 4. Plataformas e armadilhas ---
        else if (strcmp (tipo, "plataforma") == 0) {
            precisa = 2;
            if (qtd >= 2) criar_plataforma (a, y_da_altura (b), plataforma_imagem);
        }
        else if (strcmp (tipo, "rocha") == 0) {
            precisa = 2;
            if (qtd >= 2) criar_plataforma (a, y_da_altura (b), plataforma_rocha_imagem);
        }
        else if (strcmp (tipo, "quebravel") == 0) {
            precisa = 2;
            if (qtd >= 2) criar_plataforma_quebravel (a, y_da_altura (b), plataforma_imagem);
        }
        else if (strcmp (tipo, "rocha_quebravel") == 0) {
            precisa = 2;
            if (qtd >= 2) criar_plataforma_quebravel (a, y_da_altura (b), plataforma_rocha_imagem);
        }
        else if (strcmp (tipo, "espinho") == 0) {
            precisa = 2;
            if (qtd >= 2) criar_espinho (a, y_da_altura (b));
        }
        else if (strcmp (tipo, "checkpoint") == 0) {
            precisa = 1;
            if (qtd >= 1) criar_checkpoint (a);
        }
        else {
            fprintf (stderr, "Aviso: %s linha %d: tipo desconhecido '%s'\n", caminho, num_linha, tipo);
            continue;
        }

        if (qtd < precisa) {
            fprintf (stderr, "Aviso: %s linha %d: '%s' precisa de %d valor(es), encontrou %d\n",
                     caminho, num_linha, tipo, precisa, qtd < 0 ? 0 : qtd);
        }
    }
    fclose (f);

    if (!tem_porta) {
        fprintf (stderr, "Aviso: %s nao tem 'porta': a fase nao pode ser concluida.\n", caminho);
    }

    if (caminho != caminho_atual) {
        snprintf (caminho_atual, sizeof (caminho_atual), "%s", caminho);
    }
    return true;
}

// ============================================================
// Funcoes Publicas
// ============================================================
bool carregar_fase_atual() {
    return carregar_fase (caminho_atual);
}

// Mostra o nome da fase por alguns segundos ao entrar nela
static void anunciar_fase() {
    if (nome_fase[0]) {
        mensagem_hud = nome_fase;
        mensagem_timer = FRAMES (MENSAGEM_FRAMES * 2);
    }
}

bool iniciar_novo_jogo() {
    snprintf (caminho_atual, sizeof (caminho_atual), "%s", FASE_INICIAL);
    nivel_atual = 1;
    if (!init_game_positions()) {
        return false;
    }
    anunciar_fase();
    return true;
}

bool iniciar_fase (const char *caminho) {
    snprintf (caminho_atual, sizeof (caminho_atual), "%s", caminho);
    nivel_atual = 1;
    return init_game_positions();
}

bool tem_proxima_fase() {
    return caminho_proxima[0] != '\0';
}

bool avancar_fase() {
    if (!tem_proxima_fase()) {
        return false;
    }
    char proxima[256];
    snprintf (proxima, sizeof (proxima), "%s", caminho_proxima);
    snprintf (caminho_atual, sizeof (caminho_atual), "%s", proxima);
    nivel_atual++;

    if (!init_game_positions()) {
        return false;
    }
    anunciar_fase();
    return true;
}

void liberar_fase() {
    if (fundo_carregado) {
        al_destroy_bitmap (fundo_carregado);
        fundo_carregado = NULL;
    }
    caminho_fundo[0] = '\0';
}
