#ifndef GAME_STATE_H
#define GAME_STATE_H

// ============================================================
// Declaração de Bibliotecas
// ============================================================
#include <stdio.h>
#include <math.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

// ============================================================
// Constantes Globais
// ============================================================
#define FPS 30.0
#define INTERACT_RANG 120.0
#define SCREEN_W 810
#define SCREEN_H 300
#define GRAVIDADE 1.0
#define JUMP -15.0
#define WALK_SPEED 4.0
#define SPRINT_SPEED 7.0
#define RUN_FRAMES 12
#define ANIMATION_SPEED 5
#define JUMP_FRAMES 3
#define PLAYER_MAX_HP 10
#define INVINCIBILITY_DURATION 30
#define MAX_INIMIGOS 50
#define FANTASMA_FRAMES 6
#define CORVO_FRAMES 2
#define MAX_PLATAFORMAS 50
#define MAX_ESPINHOS 50

// Constantes Menu e Pause
#define BOTAO_JOGAR_Y1 100
#define BOTAO_SAIR_Y1 160
#define BOTAO_LARGURA 200
#define BOTAO_ALTURA 50
#define PAUSE_BOTAO_Y1 100
#define PAUSE_BOTAO_Y2 150
#define PAUSE_BOTAO_Y3 200
#define PAUSE_BOTAO_ALTURA 40

#define BOTAO_X1 ((SCREEN_W / 2) - (BOTAO_LARGURA / 2))
#define BOTAO_X2 ((SCREEN_W / 2) + (BOTAO_LARGURA / 2))
#define BOTAO_JOGAR_Y2 (BOTAO_JOGAR_Y1 + BOTAO_ALTURA)
#define BOTAO_SAIR_Y2 (BOTAO_SAIR_Y1 + BOTAO_ALTURA)

#define DANO_INIMIGO 2
#define DANO_ESPINHO 5

// ============================================================
// Estados de Jogo
// ============================================================
enum GAME_STATE {
    STATE_TALKING,
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_GAME_OVER,
    STATE_VICTORY
};

// ============================================================
// Estruturas
// ============================================================
// --- 1. Inimigos ---
typedef struct {
    float x, y;
    float vel_x;
    int tipo;
    int direcao;
    bool ativo;
    ALLEGRO_BITMAP *imagem;
    
    // --- PATRRLHA INIMIGOS ---
    float min_x;
    float max_x;

    // --- ANIMACAO INIMIGO ---
    int anim_frame;
    int anim_timer;
} Inimigo;

// --- 2. Plataformas ---
typedef struct {
    float x, y;
    int w, h;
    bool ativa;
    ALLEGRO_BITMAP *imagem;

    bool quebravel;
    bool caindo;
    int timer_queda;
    float vel_y;

    float y_original;
    int timer_respawn;
} Plataforma;

// --- 3. Armadilhas ---
typedef struct {
    float x, y;
    int w, h;
    bool ativa;
    ALLEGRO_BITMAP *imagem; 
} Espinho;


// ============================================================
// DECLARAÇÕES EXTERN
// ============================================================

// Variáveis de Estado
extern int estado_do_jogo;
extern int nivel_atual;
extern int tamanho_nivel;

// Ponteiros Allegro
extern ALLEGRO_DISPLAY *janela;
extern ALLEGRO_EVENT_QUEUE *fila_eventos;
extern ALLEGRO_TIMER *timer;
extern ALLEGRO_FONT *font;
extern ALLEGRO_FONT *font_dialogo;
extern ALLEGRO_FONT *font_debug;

// Bitmaps (Imagens)
extern ALLEGRO_BITMAP *player_image;
extern ALLEGRO_BITMAP *player_crouch_image;
extern ALLEGRO_BITMAP *npc_image;
extern ALLEGRO_BITMAP *npc_dormindo_image;
extern ALLEGRO_BITMAP *fantasma_image;
extern ALLEGRO_BITMAP *corvo_image;
extern ALLEGRO_BITMAP *fundo_imagem;
extern ALLEGRO_BITMAP *fundo_atual;
extern ALLEGRO_BITMAP *menu_fundo_imagem;
extern ALLEGRO_BITMAP *game_over_imagem;
extern ALLEGRO_BITMAP *porta_imagem;
extern ALLEGRO_BITMAP *plataforma_imagem;
extern ALLEGRO_BITMAP *plataforma_madeira_imagem;
extern ALLEGRO_BITMAP *plataforma_rocha_imagem;
extern ALLEGRO_BITMAP *chao_imagem; 
extern ALLEGRO_BITMAP *escada_imagem;
extern ALLEGRO_BITMAP *pocao_imagem;
extern ALLEGRO_BITMAP *espinho_imagem;

// Sprites Arrays
extern ALLEGRO_BITMAP *player_running_frames[RUN_FRAMES];
extern ALLEGRO_BITMAP *player_jumping_frames[JUMP_FRAMES];
extern ALLEGRO_BITMAP *fantasma_frames[FANTASMA_FRAMES];
extern ALLEGRO_BITMAP *corvo_frames[CORVO_FRAMES];

// Variáveis de Lógica
extern const char *dialogo_atual;
extern int mouse_x, mouse_y, botao_selecionado;
extern int player_hp, invicibility_timer;
extern int current_run_frame, current_jump_frame, frame_delay_counter;

// Posição e Física
extern float player_x, player_y, player_vy;
extern float npc_x, npc_y, porta_x, porta_y;
extern float camera_x;
extern float pocao_x, pocao_y;

// Booleans
extern bool face_direita;
extern bool is_on_ground;
extern bool is_crouching;
extern bool is_running;
extern bool is_climbing;
extern bool tem_pocao;
extern bool pocao_ativa;

// Vetores de Entidades
extern Inimigo lista_inimigos[MAX_INIMIGOS];
extern Plataforma lista_plataformas[MAX_PLATAFORMAS];
extern Espinho lista_espinhos[MAX_ESPINHOS];

#endif