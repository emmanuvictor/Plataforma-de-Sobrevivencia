#include "draw.h"
#include "game_state.h"

// ============================================================
// FUNÇÃO AUXILIAR: Desenha o mundo do jogo 
// ============================================================
void draw_world() {
    // 1. DESENHA O FUNDO
    if (fundo_atual) {
        int largura_bg = al_get_bitmap_width (fundo_atual);
        // Evita divisão por zero se a imagem não carregou
        if (largura_bg > 0) {
            float bg_x = -(int)camera_x % largura_bg;
            while (bg_x < SCREEN_W) {
                al_draw_bitmap (fundo_atual, bg_x, 0, 0);
                bg_x += largura_bg;
            }
        }
    }

    // 2. DESENHA O CHÃO
    if (chao_imagem) {
        int w_chao = al_get_bitmap_width(chao_imagem);
        int h_chao = al_get_bitmap_height(chao_imagem);
        
        if (w_chao > 0) {
            float chao_draw_x = -(int)camera_x % w_chao;
            while (chao_draw_x < SCREEN_W) {
                al_draw_bitmap(chao_imagem, chao_draw_x, SCREEN_H - h_chao, 0);
                chao_draw_x += w_chao;
            }
        }
    }

    // 3. DESENHA PORTA
    if (porta_imagem) {
        al_draw_bitmap (porta_imagem, porta_x - camera_x, porta_y, 0);
    }

    // 4. DESENHA PLATAFORMAS
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        if (lista_plataformas[i].ativa) {
            if (lista_plataformas[i].imagem) {
                al_draw_bitmap(lista_plataformas[i].imagem,
                               lista_plataformas[i].x - camera_x,
                               lista_plataformas[i].y, 0);
            } else {
                // Retângulo verde se não houver imagem
                al_draw_filled_rectangle(
                    lista_plataformas[i].x - camera_x, lista_plataformas[i].y,
                    lista_plataformas[i].x - camera_x + lista_plataformas[i].w,
                    lista_plataformas[i].y + lista_plataformas[i].h,
                    al_map_rgb(0, 200, 0)
                );
            }
        }
    }

    // 5. DESENHA NPC
    // Verifica se o NPC está dormindo ou acordado
    ALLEGRO_BITMAP *img_npc = (estado_do_jogo == STATE_TALKING) ? npc_image : npc_dormindo_image;
    if (img_npc) {
         // Pequeno ajuste visual se estiver falando, conforme código original
         float y_offset = (estado_do_jogo == STATE_TALKING) ? -60 : 0; 
         al_draw_bitmap(img_npc, npc_x - camera_x, npc_y + y_offset, 0);
    }

    // 6. DESENHA INIMIGOS
    for (int i = 0; i < MAX_INIMIGOS; i++) {
        if (lista_inimigos[i].ativo && lista_inimigos[i].imagem) {
            int flags_inimigo = (lista_inimigos[i].direcao == -1) ? ALLEGRO_FLIP_HORIZONTAL : 0;
            al_draw_bitmap(
                lista_inimigos[i].imagem,
                lista_inimigos[i].x - camera_x,
                lista_inimigos[i].y,
                flags_inimigo
            );
        }
    }

    // 7. DESENHA POCAO
    if (pocao_ativa) {
        if (pocao_imagem) {
            //al_set_blender (ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO);
            al_draw_bitmap (pocao_imagem, pocao_x - camera_x, pocao_y, 0);
            //al_set_blender (ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);
        } else {
            al_draw_filled_rectangle (pocao_x - camera_x, pocao_y,
                                     pocao_x - camera_x + 20, pocao_y + 20,
                                     al_map_rgb (255, 0, 255));
        }
    }

    // 8. DESENHA ESPINHOS
    for (int i = 0; i < MAX_ESPINHOS; i++) {
        if (lista_espinhos[i].ativa) {
            if (lista_espinhos[i].imagem) {
                al_draw_bitmap(lista_espinhos[i].imagem, 
                               lista_espinhos[i].x - camera_x, 
                               lista_espinhos[i].y, 0);
            } else {
                // Se não tiver imagem, desenha triângulos vermelhos
                float x1 = lista_espinhos[i].x - camera_x;
                float y1 = lista_espinhos[i].y + lista_espinhos[i].h;
                float x2 = x1 + (lista_espinhos[i].w / 2);
                float y2 = lista_espinhos[i].y; // Ponta
                float x3 = x1 + lista_espinhos[i].w;
                float y3 = y1;
                
                al_draw_filled_triangle(x1, y1, x2, y2, x3, y3, al_map_rgb(255, 0, 0));
            }
        }
    }

    // 9. DESENHA O JOGADOR
    if (player_image) {
        // Lógica de piscar quando invencível (apenas desenha se par ou se timer for 0)
        bool draw_player = true;

        if (invicibility_timer > 0) {
            if ((invicibility_timer / 6) % 2 == 0) draw_player = false;
        }

        if (draw_player) {
            int flags = face_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL;
            float player_screen_x = player_x - camera_x;
            
            // Seleção de sprite
            ALLEGRO_BITMAP *img_to_draw = player_image; // Padrão (Idle)

            if (is_crouching && player_crouch_image) {
                img_to_draw = player_crouch_image;
            } 
            else if (!is_on_ground) {
                // Proteção de índice de array
                int frame = (current_jump_frame < JUMP_FRAMES) ? current_jump_frame : 0;
                if(player_jumping_frames[frame]) img_to_draw = player_jumping_frames[frame];
            }
            else if (is_running) {
                // Proteção de índice de array
                int frame = (current_run_frame < RUN_FRAMES) ? current_run_frame : 0;
                if(player_running_frames[frame]) img_to_draw = player_running_frames[frame];
            }

            al_draw_bitmap(img_to_draw, player_screen_x, player_y, flags);
        }
    }
}

// ============================================================
// FUNÇÃO PRINCIPAL: Gerencia os estados e a Interface
// ============================================================
void draw_game() {
    // Limpa a tela (Fundo preto base)
    al_clear_to_color(al_map_rgb(0, 0, 0));

    // Se estivermos em um estado que mostra o mundo, desenhamos ele primeiro
    if (estado_do_jogo == STATE_PLAYING || 
        estado_do_jogo == STATE_TALKING || 
        estado_do_jogo == STATE_PAUSE) {
        
        draw_world();
    }

    // Agora desenhamos a Interface por cima
    switch (estado_do_jogo) {
        case STATE_MENU:
            if (menu_fundo_imagem) {
                al_draw_bitmap(menu_fundo_imagem, 0, 0, 0);
            }

            ALLEGRO_COLOR cor_jogar = (botao_selecionado == 1) ? al_map_rgb(150, 150, 200) : al_map_rgb(100, 100, 100);
            ALLEGRO_COLOR cor_sair  = (botao_selecionado == 2) ? al_map_rgb(200, 150, 150) : al_map_rgb(100, 100, 100);
            ALLEGRO_COLOR cor_texto = al_map_rgb(255, 255, 255);

            al_draw_filled_rectangle(BOTAO_X1, BOTAO_JOGAR_Y1, BOTAO_X2, BOTAO_JOGAR_Y2, cor_jogar);
            al_draw_filled_rectangle(BOTAO_X1, BOTAO_SAIR_Y1, BOTAO_X2, BOTAO_SAIR_Y2, cor_sair);

            al_draw_text(font, cor_texto, SCREEN_W / 2, BOTAO_JOGAR_Y1 + 10, ALLEGRO_ALIGN_CENTER, "Jogar");
            al_draw_text(font, cor_texto, SCREEN_W / 2, BOTAO_SAIR_Y1 + 10, ALLEGRO_ALIGN_CENTER, "Sair");
            break;

        case STATE_PLAYING:
            // HUD: Barra de Vida
            al_draw_filled_rectangle(10, 10, 110, 30, al_map_rgb(100, 0, 0)); // Fundo vermelho
            al_draw_filled_rectangle(10, 10, 10 + (player_hp * 10), 30, al_map_rgb(0, 255, 0)); // Vida verde
            break;

        case STATE_TALKING:
            // HUD de vida 
            al_draw_filled_rectangle(10, 10, 110, 30, al_map_rgb(100, 0, 0));
            al_draw_filled_rectangle(10, 10, 10 + (player_hp * 10), 30, al_map_rgb(0, 255, 0));

            // Caixa de Diálogo
            al_draw_filled_rectangle(10, 10, SCREEN_W - 10, 100, al_map_rgba(0, 0, 0, 200)); // Um pouco transparente
            
            al_draw_text(font_dialogo, al_map_rgb(255, 255, 255), SCREEN_W / 2, 30, ALLEGRO_ALIGN_CENTER, dialogo_atual);
            al_draw_text(font_dialogo, al_map_rgb(200, 200, 200), SCREEN_W / 2, 60, ALLEGRO_ALIGN_CENTER, "(Pressione 'E' para fechar)");
            break;

        case STATE_PAUSE:
            al_draw_filled_rectangle(0, 0, SCREEN_W, SCREEN_H, al_map_rgba(0, 0, 0, 150));

            // Menu de Pause
            al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 50, ALLEGRO_ALIGN_CENTER, "JOGO PAUSADO");

            ALLEGRO_COLOR cor_retomar = (botao_selecionado == 1) ? al_map_rgb(150, 150, 200) : al_map_rgb(100, 100, 100);
            ALLEGRO_COLOR cor_menu    = (botao_selecionado == 2) ? al_map_rgb(150, 200, 150) : al_map_rgb(100, 100, 100);
            ALLEGRO_COLOR cor_sair_p  = (botao_selecionado == 3) ? al_map_rgb(200, 150, 150) : al_map_rgb(100, 100, 100);
            ALLEGRO_COLOR txt_col     = al_map_rgb(255, 255, 255);

            al_draw_filled_rectangle(BOTAO_X1, PAUSE_BOTAO_Y1, BOTAO_X2, PAUSE_BOTAO_Y1 + PAUSE_BOTAO_ALTURA, cor_retomar);
            al_draw_text(font_dialogo, txt_col, SCREEN_W / 2, PAUSE_BOTAO_Y1 + 10, ALLEGRO_ALIGN_CENTER, "Continuar");

            al_draw_filled_rectangle(BOTAO_X1, PAUSE_BOTAO_Y2, BOTAO_X2, PAUSE_BOTAO_Y2 + PAUSE_BOTAO_ALTURA, cor_menu);
            al_draw_text(font_dialogo, txt_col, SCREEN_W / 2, PAUSE_BOTAO_Y2 + 10, ALLEGRO_ALIGN_CENTER, "Menu Principal");

            al_draw_filled_rectangle(BOTAO_X1, PAUSE_BOTAO_Y3, BOTAO_X2, PAUSE_BOTAO_Y3 + PAUSE_BOTAO_ALTURA, cor_sair_p);
            al_draw_text(font_dialogo, txt_col, SCREEN_W / 2, PAUSE_BOTAO_Y3 + 10, ALLEGRO_ALIGN_CENTER, "Sair");
            break;

        case STATE_GAME_OVER:
            if(game_over_imagem) {
                al_draw_bitmap(game_over_imagem, 0, 0, 0);
            }
            
            al_draw_text(font, al_map_rgb(0, 0, 0), SCREEN_W / 2, SCREEN_H / 2 - 40, ALLEGRO_ALIGN_CENTER, "GAME OVER");
            al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, SCREEN_H / 2 + 20, ALLEGRO_ALIGN_CENTER, "Pressione ENTER para voltar ao Menu");
            break;

        case STATE_VICTORY:
            // 1. Fundo
            if (menu_fundo_imagem) {
                al_draw_bitmap (game_over_imagem, 0, 0, 0);
            } else {
                al_clear_to_color (al_map_rgb (20, 20, 50));
            }

            // 2. Titulo de Vitoria 
            al_draw_text (font, al_map_rgb (255, 215, 0), 
                        SCREEN_W / 2, SCREEN_H / 2 - 50,
                        ALLEGRO_ALIGN_CENTER, "VOCE VENCEU!");
            // 3. Subtitulo            
            al_draw_text (font_dialogo, al_map_rgb (0, 0, 0), 
                        SCREEN_W / 2, SCREEN_H / 2 - 80,
                        ALLEGRO_ALIGN_CENTER, "Parabens! Voce escapou do castelo.");
            // 4. Instrução para sair                        
            al_draw_text (font_dialogo, al_map_rgb (150, 150, 150), 
                        SCREEN_W / 2, SCREEN_H / 2 + 50,
                        ALLEGRO_ALIGN_CENTER, "Pressione ENTER para voltar ao Menu.");
            break;
    }

    al_flip_display();
}