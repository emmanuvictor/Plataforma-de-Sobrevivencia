#include "game_state.h"

// --- Estados de Jogo ---
int estado_do_jogo = STATE_MENU;
int estado_antes_opcoes = STATE_MENU;
int nivel_atual = 1;

// ============================================================
// Inicializacao ponteiros ALLEGRO
// ============================================================
ALLEGRO_DISPLAY *janela = NULL;
ALLEGRO_EVENT_QUEUE *fila_eventos = NULL;
ALLEGRO_TIMER *timer = NULL;
ALLEGRO_FONT *font = NULL;
ALLEGRO_FONT *font_dialogo = NULL;
ALLEGRO_FONT *font_debug = NULL;

// ============================================================
// Inicializacao Bitmaps
// ============================================================

// --- 1. Personagem Principal ---
ALLEGRO_BITMAP *player_image = NULL;
ALLEGRO_BITMAP *player_crouch_image = NULL;

// --- 2. NPC ---
ALLEGRO_BITMAP *npc_image = NULL;
ALLEGRO_BITMAP *npc_dormindo_image = NULL;

// --- 3. Inimigos ---
ALLEGRO_BITMAP *fantasma_image = NULL;
ALLEGRO_BITMAP *corvo_image = NULL;

// --- 4. Planos de Fundo ---
ALLEGRO_BITMAP *fundo_imagem = NULL;
ALLEGRO_BITMAP *fundo_atual = NULL;
ALLEGRO_BITMAP *menu_fundo_imagem = NULL;
ALLEGRO_BITMAP *game_over_imagem = NULL;

// --- 5. Objetos do Mapa ---
ALLEGRO_BITMAP *porta_imagem = NULL;
ALLEGRO_BITMAP *plataforma_imagem = NULL;
ALLEGRO_BITMAP *plataforma_madeira_imagem = NULL;
ALLEGRO_BITMAP *plataforma_rocha_imagem = NULL;
ALLEGRO_BITMAP *chao_imagem = NULL; 
ALLEGRO_BITMAP *escada_imagem = NULL;
ALLEGRO_BITMAP *pocao_imagem = NULL;
ALLEGRO_BITMAP *espinho_imagem = NULL;

// --- 6. Sprites Geral ---
ALLEGRO_BITMAP *player_running_frames[RUN_FRAMES];
ALLEGRO_BITMAP *player_jumping_frames[JUMP_FRAMES];
ALLEGRO_BITMAP *fantasma_frames[FANTASMA_FRAMES];
ALLEGRO_BITMAP *corvo_frames[CORVO_FRAMES];

// ============================================================
// Inicializacao de Variaveis do Jogo
// ============================================================
// --- 1. Dialogo ---
const char *dialogo_atual =  "";        

// --- 2. Mouse ---
int mouse_x = 0;
int mouse_y = 0;
int botao_selecionado = 0;

// --- 3. Tam Nv ---
int tamanho_nivel = 0;

// --- 4. Inicializacao ---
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

// --- 5. Vetores ---
Inimigo lista_inimigos[MAX_INIMIGOS];
Plataforma lista_plataformas[MAX_PLATAFORMAS];
Espinho lista_espinhos[MAX_ESPINHOS];
Checkpoint lista_checkpoints[MAX_CHECKPOINTS];
int total_checkpoints = 0;
int checkpoint_atual = -1;

// --- 5.1 Mensagem do HUD ---
const char *mensagem_hud = "";
int mensagem_timer = 0;

// --- 6. Vida ---
int player_hp = PLAYER_MAX_HP;
int invicibility_timer = 0;

// --- 6.1 Efeitos Visuais ---
int dano_flash_timer = 0;
int shake_timer = 0;
float fade_alpha = 0;

// --- 7. Inicializacao de Movimento ---
bool face_direita = true;
bool is_on_ground = false;
bool is_crouching = false;
bool is_running = false;
bool is_climbing = false;
bool pulo_segurado = false;     // Tecla de pulo estava apertada no quadro anterior
bool pulo_cortavel = false;     // Pulo atual pode ser encurtado ao soltar a tecla
bool tem_pocao = false;
bool pocao_ativa = true;
bool companheiro_entregue = false;
bool tem_npc = false;
bool tem_porta = false;


// --- 8. Sprites ---
int current_run_frame = 0;
int current_jump_frame = 0;
int frame_delay_counter = 0;

// --- 9. Controle do Pulo ---
int coyote_timer = 0;
int buffer_pulo_timer = 0;