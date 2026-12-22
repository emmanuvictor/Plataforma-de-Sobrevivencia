#include "update.h"
#include "game_state.h"
#include "init.h"
#include "audio.h"
#include "fase.h"

// ============================================================
// Transicao de Estados (Fade)
// ============================================================
// fade_dir: 0 = parado, 1 = escurecendo, -1 = clareando
static int fade_dir = 0;
static int estado_pendente = STATE_MENU;
static int reinicio_pendente = REINICIO_NENHUM;

void trocar_estado (int novo_estado, int reinicio) {
    if (fade_dir != 0) {
        return; // Ja existe uma transicao em andamento
    }
    estado_pendente = novo_estado;
    reinicio_pendente = reinicio;
    fade_dir = 1;
}

bool transicao_ativa() {
    return fade_dir != 0;
}

// ============================================================
// Funcao Atualiza Efeitos (Fade, Flash e Tremor)
// ============================================================
static void atualizar_efeitos() {
    const float passo = 255.0 / FRAMES (FADE_FRAMES);

    if (fade_dir == 1) {
        fade_alpha += passo;
        // Tela totalmente preta: troca o estado por tras do fade
        if (fade_alpha >= 255) {
            fade_alpha = 255;
            if (reinicio_pendente == REINICIO_JOGO) {
                iniciar_novo_jogo();
            }
            else if (reinicio_pendente == REINICIO_CHECKPOINT) {
                reiniciar_no_checkpoint();
            }
            else if (reinicio_pendente == REINICIO_PROXIMA_FASE) {
                // Se a proxima fase nao abrir, encerra com a vitoria
                if (!avancar_fase()) {
                    estado_pendente = STATE_VICTORY;
                }
            }
            estado_do_jogo = estado_pendente;
            botao_selecionado = 0;
            fade_dir = -1;
        }
    }
    else if (fade_dir == -1) {
        fade_alpha -= passo;
        if (fade_alpha <= 0) {
            fade_alpha = 0;
            fade_dir = 0;
        }
    }

    if (dano_flash_timer > 0) {
        dano_flash_timer--;
    }
    if (shake_timer > 0) {
        shake_timer--;
    }
    if (mensagem_timer > 0) {
        mensagem_timer--;
    }
}

// ============================================================
// Funcao Aplica Dano ao Jogador
// ============================================================
static void aplicar_dano (int dano) {
    player_hp -= dano;
    invicibility_timer = FRAMES (INVINCIBILITY_DURATION);
    dano_flash_timer = FRAMES (EFEITO_DANO_FRAMES);
    shake_timer = FRAMES (EFEITO_DANO_FRAMES);

    if (player_hp <= 0) {
        player_hp = 0;
        tocar_som (SOM_GAME_OVER);
        trocar_estado (STATE_GAME_OVER, REINICIO_NENHUM);
    } else {
        tocar_som (SOM_DANO);
    }
}

// ============================================================
// Funcoes de Proximidade (Interacao com 'E')
// ============================================================
static float centro_jogador_x() {
    return player_x + (al_get_bitmap_width (player_image) / 2);
}

bool perto_do_npc() {
    float centro_npc_x = npc_x + (al_get_bitmap_width (npc_image) / 2);
    return tem_npc && fabs (centro_jogador_x() - centro_npc_x) < INTERACT_RANG;
}

bool perto_da_porta() {
    float centro_porta_x = porta_x + (al_get_bitmap_width (porta_imagem) * ESCALA_PORTA / 2);
    return tem_porta && fabs (centro_jogador_x() - centro_porta_x) < 80.0;
}

// ============================================================
// Funcao de Funcionalidades Jogo
// ============================================================
void update_game() {
    if (!player_image || !player_crouch_image) {
        return;
    }

    atualizar_efeitos();
    atualizar_musica();

    // Congela o jogo enquanto a tela escurece
    if (fade_dir == 1) {
        return;
    }

    // Inicia somente se estivermos no estado JOGANDO
    if (estado_do_jogo == STATE_PLAYING) {
        ALLEGRO_KEYBOARD_STATE key_state;
        al_get_keyboard_state(&key_state);

        // --- 0. Leitura do Pulo ---
        // So o momento de APERTAR conta; o pedido fica guardado por alguns quadros (buffer)
        bool tecla_pulo = al_key_down(&key_state, ALLEGRO_KEY_UP) ||
                          al_key_down(&key_state, ALLEGRO_KEY_SPACE);
        if (tecla_pulo && !pulo_segurado) {
            buffer_pulo_timer = FRAMES (BUFFER_PULO_FRAMES);
        }
        pulo_segurado = tecla_pulo;

        // SHIFT segurado = correr; sem SHIFT = andar
        bool correndo_rapido = al_key_down(&key_state, ALLEGRO_KEY_LSHIFT) ||
                               al_key_down(&key_state, ALLEGRO_KEY_RSHIFT);
        float velocidade = correndo_rapido ? SPRINT_SPEED : WALK_SPEED;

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
                player_x -= velocidade * DT;
                face_direita = false;
            }
            else if (key_right) {
                player_x += velocidade * DT;
                face_direita = true;
            }

            // 2.3. Definindo Pulo (pedido guardado + no chao ou acabou de sair dele)
            if (buffer_pulo_timer > 0 && coyote_timer > 0) {

                player_vy = JUMP;
                is_on_ground = false;
                is_running = false;

                buffer_pulo_timer = 0;
                coyote_timer = 0;
                pulo_cortavel = true;

                current_jump_frame = 0;
                frame_delay_counter = 0;

                tocar_som (SOM_PULO);
            }
        } else {
            // Se esta agachado, nao corre
            is_running = false;
        }

        if (buffer_pulo_timer > 0) {
            buffer_pulo_timer--;
        }

        // 2.4. Pulo Variavel: soltar a tecla enquanto sobe encurta o pulo
        if (pulo_cortavel) {
            if (player_vy >= 0) {
                pulo_cortavel = false;
            }
            else if (!tecla_pulo) {
                player_vy *= CORTE_PULO;
                pulo_cortavel = false;
            }
        }


        // ATUALIZACAO DAS PLATAFORMAS
        // --- 3. Logica plataforma quebrar ---
        for (int i = 0; i < MAX_PLATAFORMAS; i++) {
            if (lista_plataformas[i].ativa && lista_plataformas[i].caindo) {
                lista_plataformas[i].vel_y += 0.5 * DT;
                lista_plataformas[i].y += lista_plataformas[i].vel_y * DT;

                if (lista_plataformas[i].y > SCREEN_H + 100) {
                    lista_plataformas[i].ativa = false;
                    lista_plataformas[i].timer_respawn = FRAMES (90);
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
                    lista_plataformas[i].timer_queda = FRAMES (15);
                }
            }
        }


        // --- 4. LOGICA DE ANIMACAO DO JOGADOR ---
        // Andando, as pernas mexem mais devagar (proporcional a velocidade)
        int atraso_animacao = FRAMES (ANIMATION_SPEED);
        if (is_running && !correndo_rapido) {
            atraso_animacao = FRAMES (ANIMATION_SPEED * SPRINT_SPEED / WALK_SPEED);
        }

        frame_delay_counter++;
        if (frame_delay_counter >= atraso_animacao) {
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

        // --- 5. LOGICA DE FISICA E COLISAO COM CHAO/PLATAFORMAS ---
        // 5.1. Aplica Gravidade
        player_vy += GRAVIDADE * DT;
        if (player_vy > QUEDA_MAXIMA) {
            player_vy = QUEDA_MAXIMA;
        }
        player_y += player_vy * DT;

        bool estava_caindo = (player_vy > 0);

        // 5.2. Calcula dimensoes atuais do jogador (necessario para colisao)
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
        
        // Ajuste visual do pe
        const int AJUSTE_PE = 5;
        int altura_colisao = altura_atual_jogador - AJUSTE_PE;

        // Assume que esta no ar33
        is_on_ground = false; 

        // 5.3. Colisao com o CHAO DO MUNDO (Limite inferior da tela)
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
                                    tocar_som (SOM_DESMORONAR);
                                }
                            }
                        }
                    }
                }
            }
        }

        // 5.5. Coyote Time: renova no chao, conta para baixo no ar
        if (is_on_ground) {
            coyote_timer = FRAMES (COYOTE_FRAMES);
        } else if (coyote_timer > 0) {
            coyote_timer--;
        }

        // --- 6. ATUALIZA LIMITES DO JOGADOR NO MUNDO ---
        int largura_mundo = al_get_bitmap_width(fundo_atual);
        if (largura_mundo < SCREEN_W) {
            largura_mundo = 4000; // Seguranca
        }

        if (player_x < 0) {
            player_x = 0;
        }
        if (player_x > tamanho_nivel - largura_player_atual) {
            player_x = tamanho_nivel - largura_player_atual;
        }

        // --- 6.1. CHECKPOINTS: acende a tocha quando o centro do jogador passa por ela ---
        float centro_jogador = player_x + largura_player_atual / 2.0;
        for (int i = 0; i < total_checkpoints; i++) {
            if (!lista_checkpoints[i].ativo && centro_jogador >= lista_checkpoints[i].x) {
                lista_checkpoints[i].ativo = true;
                if (i > checkpoint_atual) {
                    checkpoint_atual = i;
                }
                salvar_progresso_checkpoint();
                tocar_som (SOM_CHECKPOINT);
                mensagem_hud = "Checkpoint!";
                mensagem_timer = FRAMES (MENSAGEM_FRAMES);
            }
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
        {   // (antes so valia no nivel 1; agora qualquer fase tem inimigos e espinhos)
            float p_x1 = player_x;
            float p_y1 = player_y;
            float p_x2 = player_x + largura_player_atual;
            float p_y2 = player_y + altura_atual_jogador;

            for (int i = 0; i < MAX_INIMIGOS; i++) {
                if (lista_inimigos[i].ativo) {

                    // --- 9.1. MOVIMENTO INIMIGO ---
                    lista_inimigos[i].x += lista_inimigos[i].vel_x * DT;

                    // Largura do proprio sprite (corvo e fantasma tem tamanhos diferentes)
                    int largura_ini = al_get_bitmap_width(lista_inimigos[i].imagem);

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

                    // --- 9.2. Animacao Inimigo ---
                    lista_inimigos[i].anim_timer++;

                    int max_frames = (lista_inimigos[i].tipo == 0) ? FANTASMA_FRAMES : CORVO_FRAMES;

                    if (lista_inimigos[i].anim_timer >= FRAMES (10)) {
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
                    // PAD_X = metade da largura do sprite do jogador (180 px, com muita
                    // margem transparente): na pratica, colide quando o CENTRO do jogador
                    // esta dentro da largura do inimigo. Vale para qualquer tamanho de inimigo.
                    const int PAD_X = 90;
                    const int PAD_Y = 0;
                    const float PAD_BAIXO = 91;

                    float e_x1 = lista_inimigos[i].x + PAD_X;
                    float e_y1 = lista_inimigos[i].y + PAD_Y;
                    float e_x2 = (lista_inimigos[i].x + al_get_bitmap_width(lista_inimigos[i].imagem)) - PAD_X;
                    float e_y2 = (lista_inimigos[i].y + al_get_bitmap_height(lista_inimigos[i].imagem)) - PAD_BAIXO;

                    bool colidiu = (p_x1 < e_x2 && p_x2 > e_x1 && p_y1 < e_y2 && p_y2 > e_y1);

                    // Acao quando colide
                    if (colidiu && invicibility_timer == 0) {
                        // --- LOGICA PULO NA CABECA
                        float centro_inimigo_y = e_y1 + (e_y2 - e_y1) / 2;

                        if (estava_caindo > 0 && p_y2 < centro_inimigo_y + 30) {
                            // Matou inimigo
                            lista_inimigos[i].ativo = false;
                            player_vy = -10;
                            is_on_ground = false;
                            coyote_timer = 0;
                            pulo_cortavel = false; // Quique tem altura fixa
                            tocar_som (SOM_INIMIGO);
                        }
                        else {
                            // Tomou dano (nao esta invencivel)
                            aplicar_dano (DANO_INIMIGO);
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
                        const int PAD_ESPINHO_Y = 5; // Aumente este valor se estiver tomando dano muito facil

                        float e_x1 = lista_espinhos[i].x + PAD_ESPINHO_X;
                        float e_y1 = lista_espinhos[i].y + PAD_ESPINHO_Y; 
                        float e_x2 = lista_espinhos[i].x + lista_espinhos[i].w - PAD_ESPINHO_X;
                        float e_y2 = lista_espinhos[i].y + lista_espinhos[i].h;

                        if (p_x1 < e_x2 && p_x2 > e_x1 && p_y2 > e_y1 && p_y1 < e_y2) {
                            aplicar_dano (DANO_ESPINHO);
                            player_vy = -5.0;
                            is_on_ground = false;
                            is_climbing = false;
                            coyote_timer = 0;
                            pulo_cortavel = false;
                        }
                    }
                }
            }
        }

        // --- 11. POCAO (URSINHO) ---
        if (pocao_ativa) {
            int w_pocao = pocao_imagem ? al_get_bitmap_width(pocao_imagem) : 30;
            int h_pocao = pocao_imagem ? al_get_bitmap_height(pocao_imagem) : 30;

            const int PADDING = 35;

            // Caixa do jogador
            float p_left = player_x;
            float p_right = player_x + largura_player_atual;
            float p_top = player_y;
            float p_bottom = player_y + altura_atual_jogador;

            // Caixa da pocao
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
                tocar_som (SOM_ITEM);
                // Dica: Adicionar player_hp = PLAYER_MAX_HP se quiser curar ao pegar
            }
        }
    }
}