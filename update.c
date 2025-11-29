#include "update.h" 
#include "game_state.h"   
    
// ============================================================
// Função de Funcionalidades Jogo
// ============================================================
void update_game() {
    if (!player_image || !player_crouch_image) {
        return;
    }

    // Inicia somente se estivermos no estado JOGANDO
    if (estado_do_jogo == STATE_PLAYING) {
        ALLEGRO_KEYBOARD_STATE key_state;
        al_get_keyboard_state(&key_state);

        // --- 1. Logica Agachar ---
        if (al_key_down(&key_state, ALLEGRO_KEY_DOWN) && is_on_ground) {
            is_crouching = true;
        } else {
            is_crouching = false;
        }

        // --- 2. Logica de Movimento e Pulo ---
        if (!is_crouching) {
            bool key_left = al_key_down(&key_state, ALLEGRO_KEY_LEFT);
            bool key_right = al_key_down(&key_state, ALLEGRO_KEY_RIGHT);

            // --- 2.1. Define Estado (Correndo ou Parado) ---
            if (is_on_ground && (key_left || key_right)) {
                is_running = true;
            } 
            else if (is_on_ground) {
                is_running = false;
            } 
            
            // 2.2. Movimento Horizontal
            if (key_left) {
                player_x -= SPRINT_SPEED;
                face_direita = false;
            }
            else if (key_right) {
                player_x += SPRINT_SPEED;
                face_direita = true;
            } 

            // 2.3. Definindo Pulo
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


        // ATUALIZAÇÃO DAS PLATAFORMAS
        // --- 3. Logica plataforma quebrar ---
        for (int i = 0; i < MAX_PLATAFORMAS; i++) {
            if (lista_plataformas[i].ativa && lista_plataformas[i].caindo) {
                lista_plataformas[i].vel_y += 0.5;
                lista_plataformas[i].y += lista_plataformas[i].vel_y;

                if (lista_plataformas[i].y > SCREEN_H + 100) {
                    lista_plataformas[i].ativa = false;
                    lista_plataformas[i].timer_respawn = 90;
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
                    lista_plataformas[i].timer_queda = 15;
                }
            }
        }


        // --- 4. LOGICA DE ANIMACAO DO JOGADOR ---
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

        // --- 5. LOGICA DE FÍSICA E COLISÃO COM CHÃO/PLATAFORMAS ---
        // 5.1. Aplica Gravidade
        player_vy += GRAVIDADE;
        player_y += player_vy;

        bool estava_caindo = (player_vy > 0);

        // 5.2. Calcula dimensões atuais do jogador (necessário para colisão)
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

        // 5.3. Colisão com o CHÃO DO MUNDO (Limite inferior da tela)
        int h_chao = chao_imagem ? al_get_bitmap_height (chao_imagem) : 0;
        float chao_y = SCREEN_H - h_chao - altura_atual_jogador;

        if (player_y >= chao_y) {
            player_y = chao_y;
            player_vy = 0;
            is_on_ground = true;
        }

        // 5.4.Plataformas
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

        // --- 6. ATUALIZA LIMITES DO JOGADOR NO MUNDO ---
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

        // --- 7. LOGICA CAMERA ---
        camera_x = player_x - (SCREEN_W / 2);

        if (camera_x < 0) {
            camera_x = 0;
        }
        if (camera_x > tamanho_nivel - SCREEN_W) {
            camera_x = tamanho_nivel - SCREEN_W;
        }

        // --- 8. ATUALIZANDO TIMER DE INVENCIBILIDADE ---
        if (invicibility_timer > 0) { 
            invicibility_timer--;
        }

        // --- 9. DETECCAO DE COLISAO CONTRA INIMIGO---
        if (nivel_atual == 1) {    
            float p_x1 = player_x;
            float p_y1 = player_y;
            float p_x2 = player_x + largura_player_atual;
            float p_y2 = player_y + altura_atual_jogador;

            for (int i = 0; i < MAX_INIMIGOS; i++) {
                if (lista_inimigos[i].ativo) {

                    // --- 9.1. MOVIMENTO INIMIGO ---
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

                    // --- 9.2. Animação Inimigo ---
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

                    // --- 9.3. COLISAO (JOGADOR X INIMIGO) ---
                    const int PAD_X = 90;
                    const int PAD_Y = 0;
                    const float PAD_BAIXO = 91;

                    float e_x1 = lista_inimigos[i].x + PAD_X;
                    float e_y1 = lista_inimigos[i].y + PAD_Y;
                    float e_x2 = (lista_inimigos[i].x + al_get_bitmap_width(lista_inimigos[i].imagem)) - PAD_X;
                    float e_y2 = (lista_inimigos[i].y + al_get_bitmap_height(lista_inimigos[i].imagem)) - PAD_BAIXO;

                    bool colidiu = (p_x1 < e_x2 && p_x2 > e_x1 && p_y1 < e_y2 && p_y2 > e_y1);

                    // Ação quando colide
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
                                player_hp -= DANO_INIMIGO;
                                invicibility_timer = INVINCIBILITY_DURATION;
                                if (player_hp <= 0) {
                                    estado_do_jogo = STATE_GAME_OVER;
                                }
                            }
                        }
                    }  
                }
            }
            
            // --- 10. ESPINHOS ---
            if (invicibility_timer == 0) {
                for (int i = 0; i < MAX_ESPINHOS; i++) {
                    if (lista_espinhos[i].ativa) {
                        // AJUSTE A MARGEM DO DANO AQUI
                        const int PAD_ESPINHO_X = 85;  
                        const int PAD_ESPINHO_Y = 5; // Aumente este valor se estiver tomando dano muito fácil

                        float e_x1 = lista_espinhos[i].x + PAD_ESPINHO_X;
                        float e_y1 = lista_espinhos[i].y + PAD_ESPINHO_Y; 
                        float e_x2 = lista_espinhos[i].x + lista_espinhos[i].w - PAD_ESPINHO_X;
                        float e_y2 = lista_espinhos[i].y + lista_espinhos[i].h;

                        if (p_x1 < e_x2 && p_x2 > e_x1 && p_y2 > e_y1 && p_y1 < e_y2) {
                            player_hp -= DANO_ESPINHO; 
                            invicibility_timer = INVINCIBILITY_DURATION;
                            player_vy = -5.0; 
                            is_on_ground = false; 
                            is_climbing = false;
                            
                            if (player_hp <= 0) {
                                estado_do_jogo = STATE_GAME_OVER;
                            }
                        }
                    }
                }
            }
        }

        // --- 11. ESPINHOS ---    
        if (pocao_ativa) {
            int w_pocao = pocao_imagem ? al_get_bitmap_width(pocao_imagem) : 30;
            int h_pocao = pocao_imagem ? al_get_bitmap_height(pocao_imagem) : 30;

            const int PADDING = 35;

            // Caixa do jogador
            float p_left = player_x;
            float p_right = player_x + largura_player_atual;
            float p_top = player_y;
            float p_bottom = player_y + altura_atual_jogador;

            // Caixa da poção
            float o_left = pocao_x + PADDING;
            float o_right = (pocao_x + w_pocao) - PADDING;
            float o_top = pocao_y + PADDING;
            float o_bottom = (pocao_y + h_pocao) - PADDING;


            // Teste se um retangulo sobrepoe o outro
            if (p_left < o_right &&
                p_right > o_left &&
                p_top < o_bottom &&
                p_bottom > o_top) 
            {
                pocao_ativa = false;
                tem_pocao = true;
                // Dica: Adicionar player_hp = PLAYER_MAX_HP se quiser curar ao pegar
            }
        }
    }
}