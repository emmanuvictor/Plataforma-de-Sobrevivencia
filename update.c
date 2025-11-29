#include "update.h" 
#include "game_state.h"   
    
void update_game() {
    if (!player_image || !player_crouch_image) {
        return;
    }

    // Inicia somente se estivermos no estado JOGANDO
    if (estado_do_jogo == STATE_PLAYING) {
        ALLEGRO_KEYBOARD_STATE key_state;
        al_get_keyboard_state(&key_state);

        // --- Logica Agachar ---
        if (al_key_down(&key_state, ALLEGRO_KEY_DOWN) && is_on_ground) {
            is_crouching = true;
        } else {
            is_crouching = false;
        }

        // --- Logica de Movimento e Pulo ---
        if (!is_crouching) {
            bool key_left = al_key_down(&key_state, ALLEGRO_KEY_LEFT);
            bool key_right = al_key_down(&key_state, ALLEGRO_KEY_RIGHT);

            // --- Define Estado (Correndo ou Parado) ---
            if (is_on_ground && (key_left || key_right)) {
                is_running = true;
            } 
            else if (is_on_ground) {
                is_running = false;
            } 
            
            // Movimento Horizontal
            if (key_left) {
                player_x -= SPRINT_SPEED;
                face_direita = false;
            }
            else if (key_right) {
                player_x += SPRINT_SPEED;
                face_direita = true;
            } 

            // Definindo Pulo
            if (((al_key_down(&key_state, ALLEGRO_KEY_UP)) || 
                (al_key_down(&key_state, ALLEGRO_KEY_SPACE))) && is_on_ground) {
                
                player_vy = JUMP;
                is_on_ground = false;
                is_running = false; 

                current_jump_frame = 0;         
                frame_delay_counter = 0;        
            } 
        } else {
            // Se esta agachado, nao corre
            is_running = false;
        }

        // ============================================================
        // 2. ATUALIZAÇÃO DAS PLATAFORMAS
        // ============================================================        
        
        // Logica plataforma quebrar
        for (int i = 0; i < MAX_PLATAFORMAS; i++) {
            if (lista_plataformas[i].ativa && lista_plataformas[i].caindo) {
                lista_plataformas[i].vel_y += 0.5;
                lista_plataformas[i].y += lista_plataformas[i].vel_y;

                if (lista_plataformas[i].y > SCREEN_H + 100) {
                    lista_plataformas[i].ativa = false;
                    lista_plataformas[i].timer_respawn = 150;
                }
            }
            else if (!lista_plataformas[i].ativa && lista_plataformas[i].quebravel) { 
                if (lista_plataformas[i].timer_respawn > 0) {
                    lista_plataformas[i].timer_respawn--;
                } else {
                    lista_plataformas[i].ativa = true;
                    lista_plataformas[i].caindo = false;
                    lista_plataformas[i].y = lista_plataformas[i].y_original;
                    lista_plataformas[i].vel_y = 0;
                    lista_plataformas[i].timer_queda = 30;
                }
            }
        }


        // --- LOGICA DE ANIMACAO DO JOGADOR ---
        frame_delay_counter++; 
        if (frame_delay_counter >= ANIMATION_SPEED) {
            frame_delay_counter = 0;
            
            if (!is_on_ground) {
                current_jump_frame++;
                if (current_jump_frame >= JUMP_FRAMES) {
                    current_jump_frame = JUMP_FRAMES - 1;
                }
            }
            else if (is_running) {
                current_run_frame++;
                if (current_run_frame >= RUN_FRAMES) {
                    current_run_frame = 0;
                }
            }  
        }

        if (is_on_ground) {
            current_jump_frame = 0;
        }
        if (!is_running) {
            current_run_frame = 0;
        }

        // ============================================================
        //       FÍSICA E COLISÃO COM CHÃO/PLATAFORMAS
        // ============================================================

        // 1. Aplica Gravidade
        player_vy += GRAVIDADE;
        player_y += player_vy;

        bool estava_caindo = (player_vy > 0);

        // 2. Calcula dimensões atuais do jogador (necessário para colisão)
        int altura_atual_jogador;
        int largura_player_atual;

        // Altura
        if (is_crouching) {
            altura_atual_jogador = al_get_bitmap_height (player_crouch_image);
            largura_player_atual = al_get_bitmap_width (player_crouch_image);
        }
        else if (!is_on_ground) {
            altura_atual_jogador = al_get_bitmap_height (player_jumping_frames[current_jump_frame]);
            largura_player_atual = al_get_bitmap_width (player_jumping_frames[current_jump_frame]);
        }
        else if (is_running) {
            altura_atual_jogador = al_get_bitmap_height (player_running_frames[current_run_frame]);
            largura_player_atual = al_get_bitmap_width (player_running_frames[current_run_frame]);
        }
        else {
            altura_atual_jogador = al_get_bitmap_height (player_image);
            largura_player_atual = al_get_bitmap_width (player_image);
        }
        
        // Ajuste visual do pé
        const int AJUSTE_PE = 5;
        int altura_colisao = altura_atual_jogador - AJUSTE_PE;

        // Assume que está no ar33
        is_on_ground = false; 

        // 3. Colisão com o CHÃO DO MUNDO (Limite inferior da tela)
        /*int altura_chao = 0;
        if (chao_imagem) {
            altura_chao = al_get_bitmap_height (chao_imagem);
        }*/

        int h_chao = chao_imagem ? al_get_bitmap_height (chao_imagem) : 0;
        float chao_y = SCREEN_H - h_chao - altura_atual_jogador;

        if (player_y >= chao_y) {
            player_y = chao_y;
            player_vy = 0;
            is_on_ground = true;
        }

        // 4.Plataformas
        if (estava_caindo) {
            float pe_jogador = player_y + altura_colisao;
            float x_centro = player_x + (largura_player_atual / 2);

            for (int i = 0; i < MAX_PLATAFORMAS; i++) {
                if (lista_plataformas[i].ativa) {
                    if (x_centro > lista_plataformas[i].x - 10 &&
                        x_centro < lista_plataformas[i].x + lista_plataformas[i].w + 10) {
                        
                        if (pe_jogador >= lista_plataformas[i].y &&
                            pe_jogador <= lista_plataformas[i].y + 16) {

                            player_y =  lista_plataformas[i].y - altura_colisao;
                            player_vy = 0;
                            is_on_ground = true;

                            // Ativa quebra de plataforma
                            if (lista_plataformas[i].quebravel && !lista_plataformas[i].caindo) {
                                lista_plataformas[i].timer_queda--;

                                if (lista_plataformas[i].timer_queda > 0) {
                                    // Efeito tremer
                                    if (lista_plataformas[i].timer_queda % 4 == 0) {
                                        lista_plataformas[i].x += 2;
                                    } else if (lista_plataformas[i].timer_queda % 4 == 2) {
                                        lista_plataformas[i].x -=2;
                                    }
                                } else {
                                    lista_plataformas[i].caindo = true;
                                }
                            }
                        }
                    }
                }
            }
        }

        // --- ATUALIZA LIMITES DO JOGADOR NO MUNDO ---
        int largura_mundo = al_get_bitmap_width(fundo_atual);
        if (largura_mundo < SCREEN_W) {
            largura_mundo = 4000; // Segurança
        }

        if (player_x < 0) {
            player_x = 0;
        }
        if (player_x > tamanho_nivel - largura_player_atual) {
            player_x = tamanho_nivel - largura_player_atual;
        }

        // --- LOGICA CAMERA ---
        camera_x = player_x - (SCREEN_W / 2);

        if (camera_x < 0) {
            camera_x = 0;
        }
        if (camera_x > tamanho_nivel - SCREEN_W) {
            camera_x = tamanho_nivel - SCREEN_W;
        }

        // --- ATUALIZANDO TIMER DE INVENCIBILIDADE ---
        if (invicibility_timer > 0) { 
            invicibility_timer--;
        }

        // --- DETECCAO DE COLISAO CONTRA INIMIGO---
        if (nivel_atual == 1) {    
            float p_x1 = player_x;
            float p_y1 = player_y;
            float p_x2 = player_x + largura_player_atual;
            float p_y2 = player_y + altura_atual_jogador;

            for (int i = 0; i < MAX_INIMIGOS; i++) {
                if (lista_inimigos[i].ativo) {

                    // --- MOVIMENTO INIMIGO ---
                    lista_inimigos[i].x += lista_inimigos[i].vel_x;

                    int largura_ini = al_get_bitmap_width(fantasma_frames[0]); // Usa largura fixa

                    // Bateu no limite esquerdo?
                    if (lista_inimigos[i].x <= lista_inimigos[i].min_x) {
                        lista_inimigos[i].x = lista_inimigos[i].min_x; 
                        lista_inimigos[i].vel_x = fabs(lista_inimigos[i].vel_x); // Direita
                        lista_inimigos[i].direcao = 1;
                    }
                    // Bateu no limite direito?
                    else if (lista_inimigos[i].x >= lista_inimigos[i].max_x - largura_ini) {
                        lista_inimigos[i].x = lista_inimigos[i].max_x - largura_ini; 
                        lista_inimigos[i].vel_x = -fabs(lista_inimigos[i].vel_x); // Esquerda
                        lista_inimigos[i].direcao = -1;
                    }

                    // --- Animação Inimigo ---
                    lista_inimigos[i].anim_timer++;

                    int max_frames = (lista_inimigos[i].tipo == 0) ? FANTASMA_FRAMES : CORVO_FRAMES;

                    if (lista_inimigos[i].anim_timer >= 10) {
                        lista_inimigos[i].anim_timer = 0;
                        lista_inimigos[i].anim_frame++;
                        if (lista_inimigos[i].anim_frame >= max_frames) {
                            lista_inimigos[i].anim_frame = 0;
                        }
                    }

                    // ATUALIZA COM FRAME CORRETO
                    if (lista_inimigos[i].tipo == 0) {
                        lista_inimigos[i].imagem = fantasma_frames[lista_inimigos[i].anim_frame];
                    }
                    else if (lista_inimigos[i].tipo == 1) {
                        lista_inimigos[i].imagem = corvo_frames[lista_inimigos[i].anim_frame];
                    }

                    // --- COLISAO (JOGADOR X INIMIGO) ---
                    const int PAD_X = 90;
                    const int PAD_Y = 0;
                    const float PAD_BAIXO = 90;

                    float e_x1 = lista_inimigos[i].x + PAD_X;
                    float e_y1 = lista_inimigos[i].y + PAD_Y;
                    float e_x2 = (lista_inimigos[i].x + al_get_bitmap_width(lista_inimigos[i].imagem)) - PAD_X;
                    float e_y2 = (lista_inimigos[i].y + al_get_bitmap_height(lista_inimigos[i].imagem)) - PAD_BAIXO;

                    bool colidiu = (p_x1 < e_x2 && p_x2 > e_x1 && p_y1 < e_y2 && p_y2 > e_y1);

                    // Acao quando colide
                    if (colidiu && invicibility_timer == 0) {
                        // --- LOGICA PULO NA CABEÇA
                        float centro_inimigo_y = e_y1 + (e_y2 - e_y1) / 2;

                        if (estava_caindo > 0 && p_y2 < centro_inimigo_y + 30) {
                            // Matou inimigo
                            lista_inimigos[i].ativo = false;
                            player_vy = -10;
                            is_on_ground = false;
                        }
                        else {
                            // Tomou dano (nao esta invencivel)
                            if (invicibility_timer == 0) {
                                player_hp -= 1;
                                invicibility_timer = INVINCIBILITY_DURATION;
                                if (player_hp <= 0) {
                                    estado_do_jogo = STATE_GAME_OVER;
                                }
                            }
                        }
                    }  
                }
            }         
        }

        // ============================================================
        // COLETAR CHOCOLATE
        // ============================================================      
        if (pocao_ativa) {
            int w_pocao = pocao_imagem ? al_get_bitmap_width (pocao_imagem) : 20;
            int h_pocao = pocao_imagem ? al_get_bitmap_height (pocao_imagem) : 20;

            const int MARGEM = 70;

            // Verifica colisão
            if (player_x < (pocao_x + w_pocao) - MARGEM &&    // Lado Direito da Poção (menos margem)
                player_x + largura_player_atual > pocao_x + MARGEM && // Lado Esquerdo da Poção (mais margem)
                player_y < (pocao_y + h_pocao) - MARGEM &&    // Fundo da Poção
                player_y + altura_atual_jogador > pocao_y + MARGEM)   // Topo da Poção
            {
                pocao_ativa = false;
                tem_pocao = true;
            }
        }  
    }
}