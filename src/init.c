#include "game_state.h"
#include "audio.h"
#include "fase.h"

// ============================================================
// Funcao de Inicializacao ALLEGRO e Addons
// ============================================================
bool init_allegro_systems() {
    // --- 1. ALLEGRO ---
    if (!al_init()) {
        fprintf (stderr, "Falha ao inicializar o Allegro!\n");
        return false;
    }
    if (!al_init_image_addon()) {
        fprintf (stderr, "Falha ao inicializar addon de imagem!\n");
        return false;
    }
    if (!al_init_primitives_addon()) {
        fprintf (stderr, "Falha ao inicialiar addon de primitivas!\n");
        return false;
    }
    al_init_font_addon();
    if (!al_init_ttf_addon()) {
        fprintf (stderr, "Falha ao inicialiar addon de ttf!\n");
        return false;
    }
    if (!al_install_keyboard()) {
        fprintf (stderr, "Falha ao incializar o teclado!\n");
        return false;
    }
    if (!al_install_mouse()) {
        fprintf (stderr, "Falha ao inicializar o mouse!\n");
        return false;
    }

    // Audio e opcional: se falhar, o jogo segue sem som
    init_audio();

    // --- 2. Variaveis ---
    timer = al_create_timer (1.0 / FPS);
    if (!timer) {
        fprintf (stderr, "Falha ao criar o timer!\n");
        return false;
    }

    // --- 1. Vetores ---
    ALLEGRO_MONITOR_INFO info;
    if (al_get_monitor_info (0, &info)) {
        int larg_monitor = info.x2 - info.x1;
        int alt_monitor = info.y2 - info.y1;

        // Define posicao X e Y da janela antes de criar
        al_set_new_window_position (
            (larg_monitor - SCREEN_W) / 2,
            (alt_monitor - SCREEN_H) / 2
        );
    }

    janela = al_create_display (SCREEN_W, SCREEN_H);
    if (!janela) {
        fprintf (stderr, "Falha ao criar a janela!\n");
        al_destroy_timer (timer);
        return false;
    }
 
    fila_eventos = al_create_event_queue();
    if (!fila_eventos) {
        fprintf (stderr, "Falha ao criar a fila de eventos!\n");
        al_destroy_display (janela);
        al_destroy_timer (timer);
        return false;
    }

    al_register_event_source (fila_eventos, al_get_display_event_source (janela));
    al_register_event_source (fila_eventos, al_get_keyboard_event_source());
    al_register_event_source (fila_eventos, al_get_timer_event_source (timer));
    al_register_event_source (fila_eventos, al_get_mouse_event_source());
    al_set_blender (ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);
    
    return true;
}

// ============================================================
// Funcao de Inicializacao Imagens e Fontes
// ============================================================
bool load_all_assets() {
    // --- 1. CARREGA IMAGEM DO CAVALEIRO ---
    player_image = al_load_bitmap ("imagens/cavaleiro/knight.png");
    if (!player_image) {
        fprintf (stderr, "Falha ao carregar imagem 'knight.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (player_image, al_map_rgb (0, 0, 0));

    // --- 2. CARREGA IMAGEM CAVALEIRO AGACHANDO ---
    player_crouch_image = al_load_bitmap ("imagens/cavaleiro/knight_agachando.png");
    if (!player_crouch_image) {
        fprintf (stderr, "Falha ao carregar imagem 'knight_agachando.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (player_crouch_image, al_map_rgb (0, 0, 0));
    
    // --- 3. CARREGA IMAGEM CAVALEIRO CORRENDO (ANIMACAO) ---
    char nome_arquivo[100];
    for (int i = 0; i < RUN_FRAMES; i++) {
        sprintf (nome_arquivo, "imagens/cavaleiro/knight_correndo%d.png", i + 1);
        
        player_running_frames[i] = al_load_bitmap (nome_arquivo);
        if (!player_running_frames[i]) { 
            fprintf (stderr, "Falha ao carregar %s\n", nome_arquivo); 
            return false; 
        }
        al_convert_mask_to_alpha (player_running_frames[i], al_map_rgb (0, 0, 0));
    }
    
    // --- 4. CARREGA IMAGEM CAVALEIRO PULANDO (ANIMACAO) ---
    for (int i = 0; i < JUMP_FRAMES; i++) {
        sprintf (nome_arquivo, "imagens/cavaleiro/knight_pulando%d.png", i + 1);
        
        player_jumping_frames[i] = al_load_bitmap (nome_arquivo);
        if (!player_jumping_frames[i]) { 
            fprintf (stderr, "Falha ao carregar %s\n", nome_arquivo); 
            return false; 
        } 
        al_convert_mask_to_alpha (player_jumping_frames[i], al_map_rgb (0, 0, 0));
    }
    
    // --- 5. CARREGA IMAGEM NPC DORMINDO ---
    npc_dormindo_image = al_load_bitmap ("imagens/pecho/pecho_dormindo.png");
    if (!npc_dormindo_image) {
        fprintf (stderr, "Falha ao carregar imagem 'pecho_dormindo.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (npc_dormindo_image, al_map_rgb (0, 0,0));

    // --- 6. CARREGA IMAGEM DO NPC ---
    npc_image = al_load_bitmap ("imagens/pecho/pecho_acordado.png");
    if (!npc_image) {
        fprintf (stderr, "Falha ao carregar imagem 'pecho_acordado.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (npc_image, al_map_rgb (0, 0, 0));

    // --- 6.1 POSICIONA NPC NO CHAO ---
    npc_x = 1.0;
    npc_y = SCREEN_H - al_get_bitmap_height (npc_dormindo_image) + 40;

    // --- 7. CARREGA IMAGEM DO FANTASMA ---
    char nome_arq_fant[100];
    for (int i = 0; i <  FANTASMA_FRAMES; i++) {
        sprintf (nome_arq_fant, "imagens/inimigos/fantasma/fantasma_andando%d.png", i);

        fantasma_frames[i] = al_load_bitmap (nome_arq_fant);
        if (!fantasma_frames[i]) {
            fprintf (stderr, "Falha ao carregar %s\n", nome_arq_fant);
            return false;
        }
        al_convert_mask_to_alpha (fantasma_frames[i], al_map_rgb (0, 0, 0));
    }
    
    // --- 8. CARREGA IMAGEM DO CORVO ---
    char nome_arq_corvo[100];
    for (int i = 0; i <  CORVO_FRAMES; i++) {
        sprintf (nome_arq_corvo, "imagens/inimigos/corvo/corvo_voando%d.png", i);

        corvo_frames[i] = al_load_bitmap (nome_arq_corvo);
        if (!corvo_frames[i]) {
            fprintf (stderr, "Falha ao carregar %s\n", nome_arq_corvo);
            return false;
        }
        al_convert_mask_to_alpha (corvo_frames[i], al_map_rgb (0, 0, 0));
    }

    // --- 9. CARREGA IMAGEM DE FUNDO ---
    fundo_imagem = al_load_bitmap ("imagens/fundos/interior-castelo-escuro.png");
    if (!fundo_imagem) {
        fprintf (stderr, "Falha ao carregar imagem 'interior-castelo-fundo.png'!\n");
        return false; // shutdown_game() libera o resto
    }

    // --- 10. CARREGA IMAGEM GAME OVER ---
    game_over_imagem = al_load_bitmap ("imagens/fundos/floresta-gameover.png");
    if (!game_over_imagem) {
        fprintf (stderr, "Falha ao carregar imagem 'floresta-gameover.png'!\n");
        return false;
    }

    // --- 11. CARREGA CHAO ---
    chao_imagem = al_load_bitmap ("imagens/plataformas/chao.png");
    if (!chao_imagem) {
        fprintf (stderr, "Falha ao carregar 'chao.png'!\n");
        return false;
    }

    // --- 12. CARREGA IMAGEM DE FUNDO DO MENU ---
    menu_fundo_imagem = al_load_bitmap ("imagens/fundos_menu/paisagem.png");
    if (!menu_fundo_imagem) {
        fprintf (stderr, "Falha ao carregar 'cascata.jpg'!\n");
        return false;
    }

    // --- 13. CARREGA IMAGENS PLATAFORMA ---
    plataforma_imagem = al_load_bitmap ("imagens/plataformas/plataforma-rocha.png");
    if (!plataforma_imagem) {
        fprintf (stderr, "Falha ao carregar 'plataforma-rocha.png'!\n");
    }
    
    
    // --- 14. CARREGA IMAGENS PLATAFORMA ROCHA ---
    plataforma_rocha_imagem = al_load_bitmap ("imagens/plataformas/rocha.png");
    if (!plataforma_rocha_imagem) {
        fprintf (stderr, "Falha ao carregar 'rocha.png'!\n");
    }

    // --- 15. CARREGA IMAGEM PORTA  ---
    porta_imagem = al_load_bitmap ("imagens/objetos/porta.png");


    // --- 16. CARREGA POCAO ---
    pocao_imagem = al_load_bitmap ("imagens/objetos/ursinho.png");

    // --- 17. CARREGA IMAGEM ESPINHO ---
    espinho_imagem = al_load_bitmap ("imagens/objetos/armadilhas/espinhos.png");

    // --- 18. DEFINE FONTE MENU ---
    font = al_load_font ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 32, 0);
    if (!font) font = al_load_font ("C:/Windows/Fonts/consola.ttf", 32, 0); // fallback Windows
    if (!font) {
        fprintf (stderr, "Falha ao carregar 'DejaVuSansMono.ttf'!\n");
        return false;
    }

    // --- 19. DEFINE FONTE DIALOGO ---
    font_dialogo = al_load_font ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 14, 0);
    if (!font_dialogo) font_dialogo = al_load_font ("C:/Windows/Fonts/consola.ttf", 14, 0); // fallback Windows
    if (!font_dialogo) {
        fprintf (stderr, "Falha ao carregar 'DejaVuSansMono.ttf'!\n");
        return false;
    }

    // --- 20. CARREGA SONS E MUSICAS ---
    load_audio_assets();

    return true; // Deu tudo certo
}

// ============================================================
// Funcao Para Criar Inimigos
// ============================================================
void criar_inimigo (float x, float y, float velocidade, float min_x, float max_x, int tipo, ALLEGRO_BITMAP *img) {
    for (int i = 0; i < MAX_INIMIGOS; i++) {
        if (!lista_inimigos[i].ativo) {
            lista_inimigos[i].x = x;
            lista_inimigos[i].y = y;
            lista_inimigos[i].vel_x = velocidade;
            
            lista_inimigos[i].tipo = tipo;

            // Inicialia animacao
            lista_inimigos[i].anim_frame = 0;
            lista_inimigos[i].anim_timer = 0;

            lista_inimigos[i].imagem = img;

            lista_inimigos[i].min_x = min_x;
            lista_inimigos[i].max_x = max_x;

            lista_inimigos[i].imagem = img;
            lista_inimigos[i].ativo = true;
            lista_inimigos[i].direcao = (velocidade > 0) ? 1 : -1;

            lista_inimigos[i].y = y - al_get_bitmap_height (img);
            
            return;
        }
    }
}

// ============================================================
// Funcao Criar Plataformas
// ============================================================
void criar_plataforma (float x, float y, ALLEGRO_BITMAP *img) {
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        if (!lista_plataformas[i].ativa) {
            lista_plataformas[i].ativa = true;
            lista_plataformas[i].x = x;
            lista_plataformas[i].y = y;
            
            lista_plataformas[i].y_original = y;
            lista_plataformas[i].timer_respawn = 0;
            lista_plataformas[i].vel_y = 0;

            lista_plataformas[i].quebravel = false;
            lista_plataformas[i].caindo = false;

            ALLEGRO_BITMAP *img_usar = (img != NULL) ? img : plataforma_imagem;


            if (img_usar) {
                lista_plataformas[i].w = al_get_bitmap_width (img_usar);
                lista_plataformas[i].h = al_get_bitmap_height (img_usar);
                lista_plataformas[i].imagem = img_usar;
            } else {
                // Tamanho padrao se nao tiver imagem
                lista_plataformas[i].w = 100; 
                lista_plataformas[i].h = 20;
                lista_plataformas[i].imagem = NULL;
            }

            return;
        }
    }
}

// ============================================================
// Funcao Funcao Criar Plataformas Quebraveis
// ============================================================
void criar_plataforma_quebravel (float x, float y, ALLEGRO_BITMAP *img) {
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        if (!lista_plataformas[i].ativa) {
            lista_plataformas[i].ativa = true;
            lista_plataformas[i].x = x;
            lista_plataformas[i].y = y;
            lista_plataformas[i].y_original = y;

            lista_plataformas[i].timer_respawn = 0;

            // Logica de queda
            lista_plataformas[i].quebravel = true;
            lista_plataformas[i].caindo = false;
            lista_plataformas[i].timer_queda = FRAMES (15);
            lista_plataformas[i].vel_y = 0;

            ALLEGRO_BITMAP *img_usar = (img !=  NULL) ? img : plataforma_imagem;
            if (img_usar) {
                lista_plataformas[i].w = al_get_bitmap_width (img_usar);
                lista_plataformas[i].h = al_get_bitmap_height (img_usar);
                lista_plataformas[i].imagem = img_usar;
            } else {
                lista_plataformas[i].w = 100;
                lista_plataformas[i].h = 20;
                lista_plataformas[i].imagem = NULL;
            }

            return;
        }
    }
}

// ============================================================
// Funcao Criar Espinhos
// ============================================================
void criar_espinho (float x, float y) {
    for (int i = 0; i < MAX_ESPINHOS; i++) {
       if (!lista_espinhos[i].ativa) {
            lista_espinhos[i].ativa = true;
            lista_espinhos[i].x = x;
            lista_espinhos[i].y = y;
            
            if (espinho_imagem) {
                lista_espinhos[i].w = al_get_bitmap_width(espinho_imagem);
                lista_espinhos[i].h = al_get_bitmap_height(espinho_imagem);
                lista_espinhos[i].imagem = espinho_imagem;
            } else {
                lista_espinhos[i].w = 30; // Tamanho padrao
                lista_espinhos[i].h = 30;
                lista_espinhos[i].imagem = NULL;
            }
            return; 
       }
    }
}

// ============================================================
// Funcao Criar Checkpoint (em ordem crescente de X)
// ============================================================
void criar_checkpoint (float x) {
    if (total_checkpoints < MAX_CHECKPOINTS) {
        lista_checkpoints[total_checkpoints].x = x;
        lista_checkpoints[total_checkpoints].ativo = false;
        total_checkpoints++;
    }
}

// ============================================================
// Funcao de Inicializacao Posicoes Iniciais
// ============================================================
bool init_game_positions() {
    // --- 1. POSICAO JOGADOR (x padrao; a fase pode mudar com 'jogador') ---
    player_x = 100;

    if (chao_imagem && player_image) {
        int h_chao = al_get_bitmap_height (chao_imagem);
        int h_player = al_get_bitmap_height (player_image);
        player_y = SCREEN_H - h_chao - h_player;
    } else {
        player_y = 250;
    }

    // Comecou no chao
    is_on_ground = true; 
    player_vy = 0;
    
    // Zera variaveis de controle
    is_running = false;
    is_crouching = false;
    face_direita = true;

    // Zera vida, invencibilidade, animacao e camera
    player_hp = PLAYER_MAX_HP;
    invicibility_timer = 0;
    dano_flash_timer = 0;
    shake_timer = 0;
    current_run_frame = 0;
    current_jump_frame = 0;
    frame_delay_counter = 0;
    camera_x = 0;

    // Zera controle do pulo
    coyote_timer = 0;
    buffer_pulo_timer = 0;
    pulo_segurado = false;
    pulo_cortavel = false;

    // Zera progresso da historia e mensagens
    tem_pocao = false;
    companheiro_entregue = false;
    mensagem_timer = 0;

    // --- 2. CONTEUDO DA FASE (inimigos, plataformas, etc.) vem do arquivo ---
    return carregar_fase_atual();
}

// ============================================================
// Funcoes de Checkpoint
// ============================================================
// Progresso da historia no momento em que o checkpoint foi ativado
static bool cp_tem_pocao = false;
static bool cp_pocao_ativa = true;
static bool cp_companheiro_entregue = false;

void salvar_progresso_checkpoint() {
    cp_tem_pocao = tem_pocao;
    cp_pocao_ativa = pocao_ativa;
    cp_companheiro_entregue = companheiro_entregue;
}

// Recomeca a fase (inimigos e plataformas voltam), mas no ultimo checkpoint
void reiniciar_no_checkpoint() {
    int cp = checkpoint_atual;
    if (cp < 0) {
        init_game_positions();
        return;
    }

    float x = lista_checkpoints[cp].x;
    init_game_positions();

    // Restaura checkpoints ja ativados e o progresso salvo
    for (int i = 0; i <= cp; i++) {
        lista_checkpoints[i].ativo = true;
    }
    checkpoint_atual = cp;
    tem_pocao = cp_tem_pocao;
    pocao_ativa = cp_pocao_ativa;
    companheiro_entregue = cp_companheiro_entregue;

    // Jogador centralizado na tocha, protegido por alguns instantes
    player_x = x - al_get_bitmap_width (player_image) / 2;
    invicibility_timer = FRAMES (INVENCIVEL_RESPAWN);

    camera_x = player_x - (SCREEN_W / 2);
    if (camera_x < 0) camera_x = 0;
    if (camera_x > tamanho_nivel - SCREEN_W) camera_x = tamanho_nivel - SCREEN_W;
}

// ============================================================
// Funcao Limpar Memoria
// ============================================================
void shutdown_game() {
    shutdown_audio();
    liberar_fase();

    al_destroy_bitmap (player_image);
    al_destroy_bitmap (player_crouch_image);
    
    for (int i = 0; i < RUN_FRAMES; i++) {
        al_destroy_bitmap (player_running_frames[i]);
    }
    for (int i = 0; i < JUMP_FRAMES; i++) {
        al_destroy_bitmap (player_jumping_frames[i]);
    }
    
    al_destroy_bitmap (npc_image);
    al_destroy_bitmap (npc_dormindo_image);
    
    al_destroy_bitmap (fantasma_image);
    for (int i = 0; i < FANTASMA_FRAMES; i++) {
        al_destroy_bitmap (fantasma_frames[i]);
    }
    
    al_destroy_bitmap (corvo_image);
    for (int i = 0; i < CORVO_FRAMES; i++) {
        al_destroy_bitmap (corvo_frames[i]);
    }

    al_destroy_bitmap (porta_imagem);

    al_destroy_bitmap (fundo_imagem);

    al_destroy_bitmap (game_over_imagem);

    if (chao_imagem) {
        al_destroy_bitmap (chao_imagem);
    }

    al_destroy_bitmap (menu_fundo_imagem);
    
    if (plataforma_imagem) {
        al_destroy_bitmap (plataforma_imagem);
    }
    if (plataforma_madeira_imagem) {
        al_destroy_bitmap (plataforma_madeira_imagem);
    }
    if (plataforma_rocha_imagem) {
        al_destroy_bitmap (plataforma_rocha_imagem);
    }
    
    if (pocao_imagem) {
        al_destroy_bitmap (pocao_imagem);
    }

    if (espinho_imagem) {
        al_destroy_bitmap(espinho_imagem);
    }

    al_destroy_font (font);
    al_destroy_font (font_dialogo);
    
    al_shutdown_image_addon();
    al_shutdown_primitives_addon();
    al_shutdown_font_addon(); 
    al_shutdown_ttf_addon();
    
    al_destroy_timer (timer);
    al_destroy_display (janela);
    al_destroy_event_queue (fila_eventos);
    
    al_uninstall_mouse();
    al_uninstall_keyboard();
    al_uninstall_system();
}