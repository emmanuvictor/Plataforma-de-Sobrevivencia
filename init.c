#include "game_state.h"

// Funcao para incializar o Allegro e seus addons
bool init_allegro_systems() {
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

    timer = al_create_timer (1.0/FPS);
    if (!timer) {
        fprintf (stderr, "Falha ao criar o timer!\n");
        return false;
    }

    // Centraliza janela no monitor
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

// Funcao para carregar todas as imagens e fontes
bool load_all_assets() {
    // --- CARREGA IMAGEM DO CAVALEIRO ---
    player_image = al_load_bitmap ("imagens/cavaleiro/knight.png");
    if (!player_image) {
        fprintf (stderr, "Falha ao carregar imagem 'knight.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (player_image, al_map_rgb (0, 0, 0));

    // --- CARREGA IMAGEM CAVALEIRO AGACHANDO ---
    player_crouch_image = al_load_bitmap ("imagens/cavaleiro/knight_agachando.png");
    if (!player_crouch_image) {
        fprintf (stderr, "Falha ao carregar imagem 'knight_agachando.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (player_crouch_image, al_map_rgb (0, 0, 0));
    
    // --- CARREGA IMAGEM CAVALEIRO CORRENDO (ANIMACAO) ---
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
    
    // --- CARREGA IMAGEM CAVALEIRO PULANDO (ANIMACAO) ---
    for (int i = 0; i < JUMP_FRAMES; i++) {
        sprintf (nome_arquivo, "imagens/cavaleiro/knight_pulando%d.png", i + 1);
        
        player_jumping_frames[i] = al_load_bitmap (nome_arquivo);
        if (!player_jumping_frames[i]) { 
            fprintf (stderr, "Falha ao carregar %s\n", nome_arquivo); 
            return false; 
        } 
        al_convert_mask_to_alpha (player_jumping_frames[i], al_map_rgb (0, 0, 0));
    }
    
    // --- CARREGA IMAGEM NPC DORMINDO ---
    npc_dormindo_image = al_load_bitmap ("imagens/pecho/pecho_dormindo.png");
    if (!npc_dormindo_image) {
        fprintf (stderr, "Falha ao carregar imagem 'pecho_dormindo.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (npc_dormindo_image, al_map_rgb (0, 0,0));

    // --- CARREGA IMAGEM DO NPC ---
    npc_image = al_load_bitmap ("imagens/pecho/pecho_acordado.png");
    if (!npc_image) {
        fprintf (stderr, "Falha ao carregar imagem 'pecho_acordado.png'!\n");
        return false;
    }
    al_convert_mask_to_alpha (npc_image, al_map_rgb (0, 0, 0));

    // --- POSICIONA NPC NO CHÃO ---
    npc_x = 1.0;
    npc_y = SCREEN_H - al_get_bitmap_height (npc_dormindo_image) + 40;

    // --- CARREGA IMAGEM DO FANTASMA ---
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
    
    // --- CARREGA IMAGEM DO CORVO ---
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

    // --- CARREGA IMAGEM DE FUNDO ---
    fundo_imagem = al_load_bitmap ("imagens/fundos/interior-castelo-escuro.png");
    if (!fundo_imagem) {
        fprintf (stderr, "Falha ao carregar imagem 'interior-castelo-fundo.png'!\n");
        al_destroy_bitmap (player_image);
        al_destroy_display (janela);
        al_destroy_timer (timer);
        return false;
    }

    // --- CARREGA IMAGEM GAME OVER ---
    game_over_imagem = al_load_bitmap ("imagens/fundos/floresta-gameover.png");
    if (!game_over_imagem) {
        fprintf (stderr, "Falha ao carregar imagem 'floresta-gameover.png'!\n");
        return false;
    }

    // --- CARREGA CHAO ---
    chao_imagem = al_load_bitmap ("imagens/plataformas/chao.png");
    if (!chao_imagem) {
        fprintf (stderr, "Falha ao carregar 'chao.png'!\n");
        return false;
    }

    // --- CARREGA IMAGEM DE FUNDO DO MENU ---
    menu_fundo_imagem = al_load_bitmap ("imagens/fundos_menu/cascata.jpg");
    if (!menu_fundo_imagem) {
        fprintf (stderr, "Falha ao carregar 'cascata.jpg'!\n");
        return false;
    }

    // --- CARREGA IMAGENS PLATAFORMA ---
    plataforma_imagem = al_load_bitmap ("imagens/plataformas/plataforma-rocha.png");
    if (!plataforma_imagem) {
        fprintf (stderr, "Falha ao carregar 'plataforma-rocha.png'!\n");
    }

    plataforma_madeira_imagem = al_load_bitmap ("imagens/plataformas/plataforma-corda.png");
    if (!plataforma_madeira_imagem) {
        fprintf (stderr, "Falha ao carregar 'plataforma-corda.png'!\n");
    }

    plataforma_rocha_imagem = al_load_bitmap ("imagens/plataformas/rocha.png");
    if (!plataforma_rocha_imagem) {
        fprintf (stderr, "Falha ao carregar 'rocha.png'!\n");
    }

    // --- CARREGA IMAGEM ESCADA ---
    escada_imagem = al_load_bitmap ("imagens/objetos/escada.png");
    if (!escada_imagem) {
        fprintf (stderr, "Falha ao carregar 'escada.png'!\n");
    }

    // --- CARREGA IMAGEM PORTA  ---
    porta_imagem = al_load_bitmap ("imagens/objetos/porta.png");
    if (!porta_imagem) {
        fprintf (stderr, "Falha ao carregar 'porta.png'!\n");
        return false;
    }

    // CARREGA POÇÃO ---
    pocao_imagem = al_load_bitmap ("imagens/objetos/pc.png");

    // --- DEFINE FONTE MENU ---
    font = al_load_font ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 32, 0);
    if (!font) {
        fprintf (stderr, "Falha ao carregar 'DejaVuSansMono.ttf'!\n");
        return false;
    }

    // --- DEFINE FONTE DIALOGO ---
    font_dialogo = al_load_font ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 14, 0);
    if (!font_dialogo) {
        fprintf (stderr, "Falha ao carregar 'DejaVuSansMono.ttf'!\n");
        return false;
    }
    
    font_debug = al_load_font ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 14, 0);
    if (!font_debug) {
        fprintf (stderr, "Falha ao carregar 'DejaVuSansMono.ttf'!\n");
        return false;
    }

    return true; // Deu tudo certo
}

// Função para criar inimigos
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
                // Tamanho padrão se não tiver imagem
                lista_plataformas[i].w = 100; 
                lista_plataformas[i].h = 20;
                lista_plataformas[i].imagem = NULL;
            }

            return;
        }
    }
}

void criar_plataforma_quebravel (float x, float y, ALLEGRO_BITMAP *img) {
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        if (!lista_plataformas[i].ativa) {
            lista_plataformas[i].ativa = true;
            lista_plataformas[i].x = x;
            lista_plataformas[i].y = y;

            lista_plataformas[i].y_original = y;

            // Logica de queda
            lista_plataformas[i].quebravel = true;
            lista_plataformas[i].caindo = false;
            lista_plataformas[i].timer_queda = 30;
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

// Função para definir posições iniciais
void init_game_positions() {  
    // --- CONFIGURACAO NIVEL 1 ---
    tamanho_nivel = 4000;

    // --- POSICAO JOGADOR ---
    player_x = 100;

    if (chao_imagem && player_image) {
        int h_chao = al_get_bitmap_height (chao_imagem);
        int h_player = al_get_bitmap_height (player_image);
        player_y = SCREEN_H - h_chao - h_player;
    } else {
        player_y = 250;
    }

    // Começou no chão
    is_on_ground = true; 
    player_vy = 0;
    
    // Zera variáveis de controle
    is_running = false;
    is_crouching = false;
    face_direita = true;

    // --- POSICAO NPC (PECHO) ---
    npc_x = 200;
    npc_y = SCREEN_H - al_get_bitmap_height (npc_dormindo_image) + 40;
    
    // --- POSICAO PORTA ---
    int largura_porta = al_get_bitmap_width (porta_imagem);
    porta_x = (tamanho_nivel - 100) - largura_porta - 50;
    porta_y = (SCREEN_H + 50) - al_get_bitmap_height (porta_imagem);

    for (int i = 0; i < MAX_INIMIGOS; i++) {
        lista_inimigos[i].ativo = false;
    }

    // --- CRIA INIMIGOS ---
    // Fantasmas (tipo 0)
    criar_inimigo (2300, SCREEN_H, -2.0, 2300, tamanho_nivel, 0, fantasma_frames[0]);
    criar_inimigo (2500, SCREEN_H, -3.0, 2500, tamanho_nivel, 0, fantasma_frames[0]);
    criar_inimigo (1231, SCREEN_H - 182, 1.0, 1220, 1400, 0, fantasma_frames[0]);
    criar_inimigo (1650, SCREEN_H, 1.0, 1650, 2000, 0, fantasma_frames[0]);
    //criar_inimigo (540, SCREEN_H - 40, 1.0, 540, 700, fantasma_frames[0]);
    
    // Corvo (tipo 1)
    criar_inimigo (1000, SCREEN_H - 150, 3.0, 1000, 1200, 1, corvo_frames[0]);
    criar_inimigo (2200, SCREEN_H - 150, 3.0, 2200, 2500    , 1, corvo_frames[0]);

    // Define fundo inicial
    fundo_atual = fundo_imagem;

    //criar_porta (3900, SCREEN_H, porta_imagem);   

    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        lista_plataformas[i].ativa = false;
    }

    if (fundo_atual == fundo_imagem) {
        // Plataforma Pequena
        criar_plataforma (1515, SCREEN_H - 80, plataforma_imagem);
        criar_plataforma (1650, SCREEN_H - 150, plataforma_imagem);
        criar_plataforma (1700, SCREEN_H - 150, plataforma_imagem);
        criar_plataforma (1750, SCREEN_H - 150, plataforma_imagem);
        criar_plataforma (1800, SCREEN_H - 150, plataforma_imagem);
        criar_plataforma (1950, SCREEN_H - 80, plataforma_imagem);
        
        // Plataforma Rocha
        criar_plataforma (1230, SCREEN_H - 180, plataforma_rocha_imagem);
        criar_plataforma (1278, SCREEN_H - 180, plataforma_rocha_imagem);
        criar_plataforma (1326, SCREEN_H - 180, plataforma_rocha_imagem);
        criar_plataforma (2300, SCREEN_H - 130, plataforma_rocha_imagem);
        //criar_plataforma (2300, SCREEN_H - 100, plataforma_rocha_imagem);
        //criar_plataforma (2300, SCREEN_H - 50, plataforma_rocha_imagem);
        //criar_plataforma (1700, SCREEN_H - 150, plataforma_madeira_imagem);

        // Plataforma Quebravel
        criar_plataforma_quebravel (600, SCREEN_H - 80, plataforma_imagem);
        criar_plataforma_quebravel (1035, SCREEN_H - 80, plataforma_imagem);


        for (int i = 0; i < MAX_PLATAFORMAS; i++) {
            if (lista_plataformas[i].x == 600 && lista_plataformas[i].y == SCREEN_H - 80) {
                lista_plataformas[i].quebravel = true;
                lista_plataformas[i].timer_queda = 15;
            }
        }
    }

    // --- CONFIGURA POÇÃO ---
    pocao_x = 1000;
    pocao_y = SCREEN_H - 150;
    pocao_ativa = true;
    tem_pocao = false;
}


// Função para limpar toda a memória
void shutdown_game() {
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

    al_destroy_bitmap (pocao_imagem);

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
        al_destroy_bitmap (plataforma_madeira_imagem);
    }
    
    if (pocao_imagem) {
        al_destroy_bitmap (pocao_imagem);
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