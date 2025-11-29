#include "game_state.h"

// --- Estados de Jogo ---
int estado_do_jogo = STATE_PLAYING;
int nivel_atual = 1;

// --- Ponteiros Allegro ---
ALLEGRO_DISPLAY *janela = NULL;
ALLEGRO_EVENT_QUEUE *fila_eventos = NULL;
ALLEGRO_TIMER *timer = NULL;
ALLEGRO_FONT *font = NULL;
ALLEGRO_FONT *font_dialogo = NULL;
ALLEGRO_FONT *font_debug = NULL;

// --- Declaração Bitmaps ---
ALLEGRO_BITMAP *player_image = NULL;
ALLEGRO_BITMAP *player_crouch_image = NULL;
ALLEGRO_BITMAP *player_running_frames[RUN_FRAMES];
ALLEGRO_BITMAP *player_jumping_frames[JUMP_FRAMES];
ALLEGRO_BITMAP *npc_image = NULL;
ALLEGRO_BITMAP *npc_dormindo_image = NULL;
ALLEGRO_BITMAP *fantasma_image = NULL;
ALLEGRO_BITMAP *fantasma_frames[FANTASMA_FRAMES];
ALLEGRO_BITMAP *corvo_image = NULL;
ALLEGRO_BITMAP *corvo_frames[CORVO_FRAMES];
ALLEGRO_BITMAP *fundo_imagem = NULL;
ALLEGRO_BITMAP *fundo_atual = NULL;
ALLEGRO_BITMAP *porta_imagem = NULL;
ALLEGRO_BITMAP *menu_fundo_imagem = NULL;
ALLEGRO_BITMAP *game_over_imagem = NULL;
ALLEGRO_BITMAP *plataforma_imagem = NULL;
ALLEGRO_BITMAP *plataforma_madeira_imagem = NULL;
ALLEGRO_BITMAP *plataforma_rocha_imagem = NULL;
ALLEGRO_BITMAP *chao_imagem = NULL; 
ALLEGRO_BITMAP *escada_imagem = NULL;
ALLEGRO_BITMAP *pocao_imagem = NULL;

// --- Variaveis de Jogo ---
const char *dialogo_atual =  "";

int mouse_x = 0;
int mouse_y = 0;
int botao_selecionado = 0;

int tamanho_nivel = 0;

float player_x = SCREEN_W / 2.0;
float player_y = SCREEN_H / 2.0;
float player_vy = 0;
float npc_x = 150.0;
float npc_y = SCREEN_H / 2.0;
float porta_x = 0;
float porta_y = 0;
float camera_x = 0;
float pocao_x = 0;
float pocao_y = 0;

Inimigo lista_inimigos[MAX_INIMIGOS];
Plataforma lista_plataformas[MAX_PLATAFORMAS];

int player_hp = PLAYER_MAX_HP;
int invicibility_timer = 0;

bool face_direita = true;
bool is_on_ground = false;
bool is_crouching = false;
bool is_running = false;
bool is_climbing = false;
bool tem_pocao = false;
bool pocao_ativa = true;

int current_run_frame = 0;
int current_jump_frame = 0;
int frame_delay_counter = 0;