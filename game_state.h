#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdio.h>
#include <math.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

// --- Constantes Globais ---
#define FPS 30.0
#define INTERACT_RANG 100.0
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
#define MAX_PLATAFORMAS 20
#define MAX_ESCADAS 10

// --- Constantes Menu ---
#define BOTAO_JOGAR_Y1 100
#define BOTAO_SAIR_Y1 160
#define BOTAO_LARGURA 200
#define BOTAO_ALTURA 50

// --- Constante Pausa ---
#define PAUSE_BOTAO_Y1 100
#define PAUSE_BOTAO_Y2 150
#define PAUSE_BOTAO_Y3 200
#define PAUSE_BOTAO_ALTURA 40

#define BOTAO_X1 ((SCREEN_W / 2) - (BOTAO_LARGURA / 2))
#define BOTAO_X2 ((SCREEN_W / 2) + (BOTAO_LARGURA / 2))
#define BOTAO_JOGAR_Y2 (BOTAO_JOGAR_Y1 + BOTAO_ALTURA)
#define BOTAO_SAIR_Y2 (BOTAO_SAIR_Y1 + BOTAO_ALTURA)

// --- Estados de Jogo ---
enum GAME_STATE {
    STATE_TALKING,
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_GAME_OVER,
    STATE_VICTORY
};

// Estrutura definição inimigos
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

// Estrutura definicao plataformas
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

extern int estado_do_jogo;
extern int nivel_atual;
extern int tamanho_nivel;       // Largura total do mundo

// --- Ponteiro Globais Allegro ---
extern ALLEGRO_DISPLAY *janela;
extern ALLEGRO_EVENT_QUEUE *fila_eventos;
extern ALLEGRO_TIMER *timer;
extern ALLEGRO_FONT *font;
extern ALLEGRO_FONT *font_dialogo;
extern ALLEGRO_FONT *font_debug;

// --- Declaração Global dos Bitmap ---
extern ALLEGRO_BITMAP *player_image;
extern ALLEGRO_BITMAP *player_crouch_image;
extern ALLEGRO_BITMAP *player_running_frames[RUN_FRAMES];
extern ALLEGRO_BITMAP *player_jumping_frames[JUMP_FRAMES];
extern ALLEGRO_BITMAP *npc_image;
extern ALLEGRO_BITMAP *npc_dormindo_image;
extern ALLEGRO_BITMAP *fantasma_image;
extern ALLEGRO_BITMAP *fantasma_frames[FANTASMA_FRAMES];
extern ALLEGRO_BITMAP *corvo_image;
extern ALLEGRO_BITMAP *corvo_frames[CORVO_FRAMES];
extern ALLEGRO_BITMAP *fundo_imagem;
extern ALLEGRO_BITMAP *fundo_atual;
extern ALLEGRO_BITMAP *porta_imagem;
extern ALLEGRO_BITMAP *menu_fundo_imagem;
extern ALLEGRO_BITMAP *game_over_imagem;
extern ALLEGRO_BITMAP *plataforma_imagem;
extern ALLEGRO_BITMAP *plataforma_madeira_imagem;
extern ALLEGRO_BITMAP *plataforma_rocha_imagem;
extern ALLEGRO_BITMAP *chao_imagem;
extern ALLEGRO_BITMAP *escada_imagem;
extern ALLEGRO_BITMAP *pocao_imagem;

// --- Variaveis Globais do Jogo ---
extern const char *dialogo_atual;

extern int mouse_x, mouse_y, botao_selecionado;
extern int player_hp, invicibility_timer;

extern int current_run_frame;
extern int current_jump_frame;
extern int frame_delay_counter;

extern float player_x, player_y, player_vy;
extern float npc_x, npc_y, fantasma_x, fantasma_y, porta_x, porta_y;
extern float camera_x;
extern float pocao_x, pocao_y;

extern bool face_direita;
extern bool is_on_ground;
extern bool is_crouching;
extern bool is_running;
extern bool is_climbing;
extern bool tem_pocao;
extern bool pocao_ativa;

// --- Variaveis com Vetores ---
extern Inimigo lista_inimigos[MAX_INIMIGOS];
extern Plataforma lista_plataformas[MAX_PLATAFORMAS];

#endif