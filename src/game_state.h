#ifndef GAME_STATE_H
#define GAME_STATE_H

// ============================================================
// Declaracao de Bibliotecas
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
#define FPS 60.0
#define BASE_FPS 30.0               // Fisica e timers abaixo foram calibrados a 30 FPS
#define DT (BASE_FPS / FPS)         // Fator de escala do movimento por quadro
#define FRAMES(n) ((int)((n) / DT + 0.5)) // Converte quadros a 30 FPS para o FPS atual
#define EFEITO_DANO_FRAMES 8        // Duracao do flash/tremor de dano (quadros a 30 FPS)
#define FADE_FRAMES 8               // Duracao de cada metade do fade (quadros a 30 FPS)
#define INTERACT_RANG 120.0
#define SCREEN_W 810
#define SCREEN_H 300
#define GRAVIDADE 1.0
#define JUMP -15.0
#define CORTE_PULO 0.5              // Soltar o pulo subindo multiplica a velocidade por isto
#define QUEDA_MAXIMA 16.0           // Velocidade maxima de queda
#define COYOTE_FRAMES 4             // Ainda pode pular logo apos sair da borda (quadros a 30 FPS)
#define BUFFER_PULO_FRAMES 4        // Pulo apertado pouco antes de tocar o chao vale (quadros a 30 FPS)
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
#define MAX_CHECKPOINTS 8
#define INVENCIVEL_RESPAWN 45       // Invencibilidade ao renascer no checkpoint (quadros a 30 FPS)
#define MENSAGEM_FRAMES 45          // Duracao das mensagens do HUD (quadros a 30 FPS)
#define FATOR_PARALLAX 0.4          // Fundo anda a 40% da camera (sensacao de profundidade)
#define FATOR_POEIRA 0.7            // Camada de poeira entre o fundo e o primeiro plano

// Constantes Menu, Pause e Opcoes
// Botoes empilhados: o botao N (1..total) comeca em Y1 + (N - 1) * PASSO
#define BOTAO_LARGURA 200
#define BOTAO_X1 ((SCREEN_W / 2) - (BOTAO_LARGURA / 2))
#define BOTAO_X2 ((SCREEN_W / 2) + (BOTAO_LARGURA / 2))

#define MENU_BOTAO_Y1 90            // Jogar, Opcoes, Sair
#define MENU_BOTAO_ALTURA 45
#define MENU_BOTAO_PASSO 60
#define MENU_TOTAL_BOTOES 3

#define PAUSE_BOTAO_Y1 90           // Continuar, Opcoes, Menu Principal, Sair
#define PAUSE_BOTAO_ALTURA 40
#define PAUSE_BOTAO_PASSO 50
#define PAUSE_TOTAL_BOTOES 4

#define OPCOES_LARGURA 460          // Musica, Efeitos, Som, Voltar
#define OPCOES_X1 ((SCREEN_W - OPCOES_LARGURA) / 2)
#define OPCOES_X2 (OPCOES_X1 + OPCOES_LARGURA)
#define OPCOES_LINHA_Y1 80
#define OPCOES_LINHA_ALTURA 40
#define OPCOES_LINHA_PASSO 50
#define OPCOES_TOTAL_LINHAS 4
#define OPCOES_BARRA_X1 (OPCOES_X1 + 130)   // Barra de volume (clicavel/arrastavel)
#define OPCOES_BARRA_X2 (OPCOES_X2 - 70)

#define DANO_INIMIGO 2
#define DANO_ESPINHO 5
#define ESCALA_PORTA 2.0            // A imagem da porta e pequena: desenhada (e testada) em dobro

// ============================================================
// Estados de Jogo
// ============================================================
enum GAME_STATE {
    STATE_TALKING,
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_GAME_OVER,
    STATE_VICTORY,
    STATE_OPCOES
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

// --- 4. Checkpoints (tochas) ---
typedef struct {
    float x;            // Ativa quando o centro do jogador passa deste ponto
    bool ativo;
} Checkpoint;


// ============================================================
// DECLARACOES EXTERN
// ============================================================

// Variaveis de Estado
extern int estado_do_jogo;
extern int estado_antes_opcoes;     // Para onde voltar ao sair das Opcoes (Menu ou Pause)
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

// Variaveis de Logica
extern const char *dialogo_atual;
extern int mouse_x, mouse_y, botao_selecionado;
extern int player_hp, invicibility_timer;
extern int dano_flash_timer, shake_timer;
extern float fade_alpha;
extern int current_run_frame, current_jump_frame, frame_delay_counter;
extern int coyote_timer, buffer_pulo_timer;

// Posicao e Fisica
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
extern bool pulo_segurado;
extern bool pulo_cortavel;
extern bool tem_pocao;
extern bool pocao_ativa;
extern bool companheiro_entregue;
extern bool tem_npc;                // A fase atual tem o Pecho?
extern bool tem_porta;              // A fase atual tem saida?

// Vetores de Entidades
extern Inimigo lista_inimigos[MAX_INIMIGOS];
extern Plataforma lista_plataformas[MAX_PLATAFORMAS];
extern Espinho lista_espinhos[MAX_ESPINHOS];
extern Checkpoint lista_checkpoints[MAX_CHECKPOINTS];
extern int total_checkpoints;
extern int checkpoint_atual;        // Indice do ultimo ativado (-1 = nenhum)

// Mensagem temporaria no HUD
extern const char *mensagem_hud;
extern int mensagem_timer;

#endif