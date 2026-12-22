#include "draw.h"
#include "game_state.h"
#include "update.h"
#include "audio.h"
#include <stdlib.h>

// ============================================================
// FUNCAO AUXILIAR: Coluna de Botoes (Menu e Pause)
// ============================================================
// O botao 'botao_selecionado' (1..total) e desenhado destacado
static void draw_botoes (const char *rotulos[], int total, int y1, int altura, int passo,
                         ALLEGRO_FONT *fonte) {
    for (int i = 0; i < total; i++) {
        int topo = y1 + i * passo;
        bool selecionado = (botao_selecionado == i + 1);

        ALLEGRO_COLOR cor = selecionado ? al_map_rgb (150, 150, 200) : al_map_rgb (100, 100, 100);
        al_draw_filled_rectangle (BOTAO_X1, topo, BOTAO_X2, topo + altura, cor);
        if (selecionado) {
            al_draw_rectangle (BOTAO_X1, topo, BOTAO_X2, topo + altura, al_map_rgb (255, 255, 255), 2);
        }

        float texto_y = topo + (altura - al_get_font_line_height (fonte)) / 2.0;
        al_draw_text (fonte, al_map_rgb (255, 255, 255), SCREEN_W / 2, texto_y,
                      ALLEGRO_ALIGN_CENTER, rotulos[i]);
    }
}

// ============================================================
// FUNCAO AUXILIAR: Tela de Opcoes (Volume)
// ============================================================
static void draw_barra_volume (int topo, int nivel) {
    const float espaco = 3;
    float largura_seg = (float)(OPCOES_BARRA_X2 - OPCOES_BARRA_X1) / VOLUME_NIVEIS;
    float y1 = topo + 12, y2 = topo + OPCOES_LINHA_ALTURA - 12;

    for (int k = 0; k < VOLUME_NIVEIS; k++) {
        float x1 = OPCOES_BARRA_X1 + k * largura_seg;
        float x2 = x1 + largura_seg - espaco;
        if (k < nivel) {
            al_draw_filled_rectangle (x1, y1, x2, y2, al_map_rgb (210, 190, 120));
        } else {
            al_draw_rectangle (x1, y1, x2, y2, al_map_rgb (120, 120, 120), 1);
        }
    }

    al_draw_textf (font_dialogo, al_map_rgb (255, 255, 255), OPCOES_X2 - 15,
                   topo + 12, ALLEGRO_ALIGN_RIGHT, "%d%%", nivel * 100 / VOLUME_NIVEIS);
}

static void draw_opcoes() {
    // Fundo: o jogo escurecido (veio do Pause) ou o fundo do menu
    if (estado_antes_opcoes == STATE_PAUSE) {
        al_draw_filled_rectangle (0, 0, SCREEN_W, SCREEN_H, al_map_rgba (0, 0, 0, 170));
    } else {
        if (menu_fundo_imagem) {
            al_draw_bitmap (menu_fundo_imagem, 0, 0, 0);
        }
        al_draw_filled_rectangle (0, 0, SCREEN_W, SCREEN_H, al_map_rgba (0, 0, 0, 120));
    }

    al_draw_text (font, al_map_rgb (255, 255, 255), SCREEN_W / 2, 28, ALLEGRO_ALIGN_CENTER, "OPCOES");

    const char *rotulos[OPCOES_TOTAL_LINHAS] = { "Musica", "Efeitos", "Som", "Voltar" };
    ALLEGRO_COLOR branco = al_map_rgb (255, 255, 255);

    for (int i = 0; i < OPCOES_TOTAL_LINHAS; i++) {
        int topo = OPCOES_LINHA_Y1 + i * OPCOES_LINHA_PASSO;
        bool selecionado = (botao_selecionado == i + 1);

        ALLEGRO_COLOR fundo = selecionado ? al_map_rgba (90, 90, 140, 220) : al_map_rgba (40, 40, 40, 200);
        al_draw_filled_rectangle (OPCOES_X1, topo, OPCOES_X2, topo + OPCOES_LINHA_ALTURA, fundo);
        if (selecionado) {
            al_draw_rectangle (OPCOES_X1, topo, OPCOES_X2, topo + OPCOES_LINHA_ALTURA, branco, 2);
        }

        if (i == 3) {
            al_draw_text (font_dialogo, branco, SCREEN_W / 2, topo + 12, ALLEGRO_ALIGN_CENTER, rotulos[i]);
            continue;
        }

        al_draw_text (font_dialogo, branco, OPCOES_X1 + 15, topo + 12, 0, rotulos[i]);

        if (i == 0) {
            draw_barra_volume (topo, obter_volume_musica());
        }
        else if (i == 1) {
            draw_barra_volume (topo, obter_volume_efeitos());
        }
        else {
            bool mudo = som_mudo();
            al_draw_text (font_dialogo, mudo ? al_map_rgb (220, 100, 100) : al_map_rgb (120, 220, 120),
                          OPCOES_X2 - 15, topo + 12, ALLEGRO_ALIGN_RIGHT, mudo ? "Mudo" : "Ligado");
        }
    }

    al_draw_text (font_dialogo, al_map_rgb (180, 180, 180), SCREEN_W / 2, SCREEN_H - 20,
                  ALLEGRO_ALIGN_CENTER, "Setas: escolher e ajustar   ENTER: confirmar   ESC: voltar");
}

// ============================================================
// FUNCAO AUXILIAR: Barra de Vida (HUD)
// ============================================================
static void draw_hud() {
    const float x1 = 10, y1 = 10, largura = 140, altura = 18;

    float fracao = (float)player_hp / PLAYER_MAX_HP;
    if (fracao < 0) fracao = 0;
    if (fracao > 1) fracao = 1;

    // Cor: verde (cheia) -> amarelo (metade) -> vermelho (vazia)
    float r = (fracao > 0.5) ? (1.0 - fracao) * 2.0 : 1.0;
    float g = (fracao > 0.5) ? 1.0 : fracao * 2.0;

    // Fundo, preenchimento e borda
    al_draw_filled_rectangle (x1 - 2, y1 - 2, x1 + largura + 2, y1 + altura + 2, al_map_rgba (0, 0, 0, 160));
    al_draw_filled_rectangle (x1, y1, x1 + largura * fracao, y1 + altura, al_map_rgb_f (r, g, 0));
    al_draw_rectangle (x1, y1, x1 + largura, y1 + altura, al_map_rgb (255, 255, 255), 2);

    al_draw_textf (font_dialogo, al_map_rgb (255, 255, 255), x1 + largura + 10, y1 + 1, 0,
                   "HP %d/%d", player_hp, PLAYER_MAX_HP);
}

// ============================================================
// FUNCAO AUXILIAR: Aviso de Interacao ([E])
// ============================================================
static void draw_aviso_interacao() {
    const char *texto = NULL;

    if (!is_on_ground) {
        return; // 'E' so funciona no chao
    }
    if (perto_do_npc()) {
        texto = "[E] Falar";
    }
    else if (perto_da_porta()) {
        texto = "[E] Sair do castelo";
    }
    if (!texto) {
        return;
    }

    // Pulsa suavemente (0.6 a 1.0 de opacidade)
    float alpha = 0.8 + 0.2 * sin (al_get_time() * 5.0);
    int largura = al_get_text_width (font_dialogo, texto) + 20;
    float x1 = (SCREEN_W - largura) / 2.0;

    al_draw_filled_rounded_rectangle (x1, 10, x1 + largura, 34, 6, 6, al_map_rgba (0, 0, 0, 170));
    al_draw_text (font_dialogo, al_map_rgba_f (alpha, alpha, alpha, alpha),
                  SCREEN_W / 2, 14, ALLEGRO_ALIGN_CENTER, texto);
}

// ============================================================
// FUNCAO AUXILIAR: Poeira flutuando (camada intermediaria do parallax)
// ============================================================
// Posicoes vem de formulas sobre o indice: nao precisa guardar estado
static void draw_poeira() {
    const int TOTAL = 45;
    const float LARGURA_CICLO = 1400;   // A poeira se repete a cada 1400 px
    float t = al_get_time();

    for (int i = 0; i < TOTAL; i++) {
        float base_x = fmodf (i * 137.0f, LARGURA_CICLO);
        float base_y = 30 + fmodf (i * 71.0f, SCREEN_H - 60);

        float x = base_x + sinf (t * 0.3f + i) * 20 - camera_x * FATOR_POEIRA;
        float y = base_y + sinf (t * 0.5f + i * 1.7f) * 10;

        x = fmodf (x, LARGURA_CICLO);
        if (x < 0) x += LARGURA_CICLO;
        x -= 100;
        if (x > SCREEN_W) continue;

        int alpha = 25 + (i * 13) % 40;
        float raio = 1.0f + (i % 3) * 0.5f;
        al_draw_filled_circle (x, y, raio, al_map_rgba (200, 190, 160, alpha));
    }
}

// ============================================================
// FUNCAO AUXILIAR: Tochas dos Checkpoints
// ============================================================
static void draw_checkpoints() {
    int h_chao = chao_imagem ? al_get_bitmap_height (chao_imagem) : 0;
    float chao_y = SCREEN_H - h_chao;
    float t = al_get_time();

    for (int i = 0; i < total_checkpoints; i++) {
        float sx = lista_checkpoints[i].x - camera_x;
        if (sx < -40 || sx > SCREEN_W + 40) {
            continue;
        }

        // Poste e braseiro
        al_draw_filled_rectangle (sx - 2, chao_y - 46, sx + 2, chao_y, al_map_rgb (70, 60, 50));
        al_draw_filled_rectangle (sx - 9, chao_y - 52, sx + 9, chao_y - 46, al_map_rgb (95, 85, 70));

        if (!lista_checkpoints[i].ativo) {
            continue; // Apagada
        }

        // Brilho (mistura aditiva: soma luz ao que esta atras)
        float tremor = sinf (t * 12.0f + i) * 2.0f + sinf (t * 7.3f + i * 2) * 1.0f;
        al_set_blender (ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_ONE);
        al_draw_filled_circle (sx, chao_y - 60, 34 + tremor, al_map_rgba (255, 120, 30, 18));
        al_draw_filled_circle (sx, chao_y - 60, 18 + tremor / 2, al_map_rgba (255, 150, 50, 35));
        al_set_blender (ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);

        // Chama
        al_draw_filled_ellipse (sx, chao_y - 61, 6, 10 + tremor, al_map_rgb (255, 130, 30));
        al_draw_filled_ellipse (sx, chao_y - 58, 3, 5 + tremor / 2, al_map_rgb (255, 230, 120));
    }
}

// ============================================================
// FUNCAO AUXILIAR: Desenha o mundo do jogo
// ============================================================
void draw_world() {
    // 1. DESENHA O FUNDO (parallax: anda mais devagar que a camera)
    if (fundo_atual) {
        int largura_bg = al_get_bitmap_width (fundo_atual);
        // Evita divisao por zero se a imagem nao carregou
        if (largura_bg > 0) {
            float bg_x = -(int)(camera_x * FATOR_PARALLAX) % largura_bg;
            while (bg_x < SCREEN_W) {
                al_draw_bitmap (fundo_atual, bg_x, 0, 0);
                bg_x += largura_bg;
            }
        }
    }

    // 1.1. POEIRA (entre o fundo e o primeiro plano)
    draw_poeira();

    // 2. DESENHA O CHAO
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
    if (porta_imagem && tem_porta) {
        int w_porta = al_get_bitmap_width (porta_imagem);
        int h_porta = al_get_bitmap_height (porta_imagem);
        al_draw_scaled_bitmap (porta_imagem, 0, 0, w_porta, h_porta,
                               porta_x - camera_x, porta_y,
                               w_porta * ESCALA_PORTA, h_porta * ESCALA_PORTA, 0);
    }

    // 3.1. DESENHA TOCHAS (CHECKPOINTS)
    draw_checkpoints();

    // 4. DESENHA PLATAFORMAS
    for (int i = 0; i < MAX_PLATAFORMAS; i++) {
        if (lista_plataformas[i].ativa) {
            if (lista_plataformas[i].imagem) {
                al_draw_bitmap(lista_plataformas[i].imagem,
                               lista_plataformas[i].x - camera_x,
                               lista_plataformas[i].y, 0);
            } else {
                // Retangulo verde se nao houver imagem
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
    // Verifica se o NPC esta dormindo ou acordado
    ALLEGRO_BITMAP *img_npc = (estado_do_jogo == STATE_TALKING) ? npc_image : npc_dormindo_image;
    if (img_npc && tem_npc) {
         // Pequeno ajuste visual se estiver falando, conforme codigo original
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
                // Se nao tiver imagem, desenha triangulos vermelhos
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
        // Logica de piscar quando invencivel (apenas desenha se par ou se timer for 0)
        bool draw_player = true;

        if (invicibility_timer > 0) {
            if ((invicibility_timer / FRAMES (6)) % 2 == 0) draw_player = false;
        }

        if (draw_player) {
            int flags = face_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL;
            float player_screen_x = player_x - camera_x;
            
            // Selecao de sprite
            ALLEGRO_BITMAP *img_to_draw = player_image; // Padrao (Idle)

            if (is_crouching && player_crouch_image) {
                img_to_draw = player_crouch_image;
            } 
            else if (!is_on_ground) {
                // Protecao de indice de array
                int frame = (current_jump_frame < JUMP_FRAMES) ? current_jump_frame : 0;
                if(player_jumping_frames[frame]) img_to_draw = player_jumping_frames[frame];
            }
            else if (is_running) {
                // Protecao de indice de array
                int frame = (current_run_frame < RUN_FRAMES) ? current_run_frame : 0;
                if(player_running_frames[frame]) img_to_draw = player_running_frames[frame];
            }

            al_draw_bitmap(img_to_draw, player_screen_x, player_y, flags);
        }
    }
}

// ============================================================
// FUNCAO PRINCIPAL: Gerencia os estados e a Interface
// ============================================================
void draw_game() {
    // Limpa a tela (Fundo preto base)
    al_clear_to_color(al_map_rgb(0, 0, 0));

    // Se estivermos em um estado que mostra o mundo, desenhamos ele primeiro
    bool opcoes_sobre_jogo = (estado_do_jogo == STATE_OPCOES && estado_antes_opcoes == STATE_PAUSE);

    if (estado_do_jogo == STATE_PLAYING ||
        estado_do_jogo == STATE_TALKING ||
        estado_do_jogo == STATE_PAUSE ||
        opcoes_sobre_jogo) {

        // Tremor de dano: desloca so o mundo, nao a interface
        if (shake_timer > 0) {
            float forca = 4.0 * shake_timer / FRAMES (EFEITO_DANO_FRAMES);
            ALLEGRO_TRANSFORM tremor;
            al_identity_transform (&tremor);
            al_translate_transform (&tremor,
                                    ((rand() % 201) / 100.0 - 1.0) * forca,
                                    ((rand() % 201) / 100.0 - 1.0) * forca);
            al_use_transform (&tremor);
        }

        draw_world();

        ALLEGRO_TRANSFORM identidade;
        al_identity_transform (&identidade);
        al_use_transform (&identidade);

        // Flash vermelho de dano (some gradualmente)
        if (dano_flash_timer > 0) {
            int alpha = 110 * dano_flash_timer / FRAMES (EFEITO_DANO_FRAMES);
            al_draw_filled_rectangle (0, 0, SCREEN_W, SCREEN_H, al_map_rgba (255, 0, 0, alpha));
        }
    }

    // Agora desenhamos a Interface por cima
    switch (estado_do_jogo) {
        case STATE_MENU:
            if (menu_fundo_imagem) {
                al_draw_bitmap(menu_fundo_imagem, 0, 0, 0);
            }
            {
                const char *rotulos[MENU_TOTAL_BOTOES] = { "Jogar", "Opcoes", "Sair" };
                draw_botoes (rotulos, MENU_TOTAL_BOTOES, MENU_BOTAO_Y1,
                             MENU_BOTAO_ALTURA, MENU_BOTAO_PASSO, font);
            }
            break;

        case STATE_OPCOES:
            draw_opcoes();
            break;

        case STATE_PLAYING:
            draw_hud();
            draw_aviso_interacao();

            // Mensagem temporaria (ex.: "Checkpoint!"), sumindo no final
            if (mensagem_timer > 0) {
                float alpha = (mensagem_timer < FRAMES (15)) ? (float)mensagem_timer / FRAMES (15) : 1.0f;
                al_draw_text (font_dialogo, al_map_rgba_f (alpha, 0.85f * alpha, 0.5f * alpha, alpha),
                              SCREEN_W / 2, 44, ALLEGRO_ALIGN_CENTER, mensagem_hud);
            }
            break;

        case STATE_TALKING:
            draw_hud();

            // Caixa de Dialogo (abaixo da barra de vida)
            al_draw_filled_rounded_rectangle(10, 42, SCREEN_W - 10, 122, 8, 8, al_map_rgba(0, 0, 0, 200)); // Um pouco transparente
            al_draw_rounded_rectangle(10, 42, SCREEN_W - 10, 122, 8, 8, al_map_rgb(200, 200, 200), 1);

            al_draw_text(font_dialogo, al_map_rgb(255, 255, 255), SCREEN_W / 2, 62, ALLEGRO_ALIGN_CENTER, dialogo_atual);
            al_draw_text(font_dialogo, al_map_rgb(200, 200, 200), SCREEN_W / 2, 92, ALLEGRO_ALIGN_CENTER, "(Pressione 'E' para fechar)");
            break;

        case STATE_PAUSE:
            al_draw_filled_rectangle(0, 0, SCREEN_W, SCREEN_H, al_map_rgba(0, 0, 0, 150));

            // Menu de Pause
            al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 40, ALLEGRO_ALIGN_CENTER, "JOGO PAUSADO");
            {
                const char *rotulos[PAUSE_TOTAL_BOTOES] = { "Continuar", "Opcoes", "Menu Principal", "Sair" };
                draw_botoes (rotulos, PAUSE_TOTAL_BOTOES, PAUSE_BOTAO_Y1,
                             PAUSE_BOTAO_ALTURA, PAUSE_BOTAO_PASSO, font_dialogo);
            }
            break;

        case STATE_GAME_OVER:
            if(game_over_imagem) {
                al_draw_bitmap(game_over_imagem, 0, 0, 0);
            }
            
            al_draw_text(font, al_map_rgb(0, 0, 0), SCREEN_W / 2, SCREEN_H / 2 - 40, ALLEGRO_ALIGN_CENTER, "GAME OVER");
            if (checkpoint_atual >= 0) {
                al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, SCREEN_H / 2 + 10, ALLEGRO_ALIGN_CENTER, "ENTER: voltar ao checkpoint");
                al_draw_text(font_dialogo, al_map_rgb(220, 220, 220), SCREEN_W / 2, SCREEN_H / 2 + 55, ALLEGRO_ALIGN_CENTER, "ESC: voltar ao Menu");
            } else {
                al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, SCREEN_H / 2 + 20, ALLEGRO_ALIGN_CENTER, "Pressione ENTER para voltar ao Menu");
            }
            break;

        case STATE_VICTORY:
            // 1. Fundo
            if (game_over_imagem) {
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
            // 4. Instrucao para sair                        
            al_draw_text (font_dialogo, al_map_rgb (150, 150, 150), 
                        SCREEN_W / 2, SCREEN_H / 2 + 50,
                        ALLEGRO_ALIGN_CENTER, "Pressione ENTER para voltar ao Menu.");
            break;
    }

    // Fade entre telas (por cima de tudo)
    if (fade_alpha > 0) {
        al_draw_filled_rectangle (0, 0, SCREEN_W, SCREEN_H, al_map_rgba (0, 0, 0, (int)fade_alpha));
    }

    al_flip_display();
}
// ============================================================
// FERRAMENTA: Mapa da Fase (jogo --mapa)
// ============================================================
// Desenha a fase inteira em uma imagem larga, tela por tela, e
// marca por cima: regua de posicoes (x), patrulha dos inimigos e
// a altura maxima do pulo a partir do chao. Serve para montar fases.
#define MAPA_PEDACO 1000    // Largura de cada imagem em pedacos

static void draw_anotacoes_mapa() {
    ALLEGRO_COLOR branco = al_map_rgba (255, 255, 255, 200);

    // Regua: linha a cada 100 px, mais forte a cada 500
    for (int x = 0; x <= tamanho_nivel; x += 100) {
        bool forte = (x % 500 == 0);
        al_draw_line (x, 0, x, SCREEN_H, al_map_rgba (255, 255, 255, forte ? 90 : 35), 1);
        al_draw_textf (font_dialogo, branco, x + 2, SCREEN_H - 18, 0, "%d", x);
    }

    // Alturas de referencia (medidas a partir da base, como no arquivo da fase)
    const int alturas[] = { 100, 200 };
    for (int i = 0; i < 2; i++) {
        float y = SCREEN_H - alturas[i];
        al_draw_line (0, y, tamanho_nivel, y, al_map_rgba (120, 160, 255, 40), 1);
        for (int x = 0; x < tamanho_nivel; x += 500) {
            al_draw_textf (font_dialogo, al_map_rgba (120, 160, 255, 160), x + 2, y - 16, 0,
                           "alt %d", alturas[i]);
        }
    }

    // Patrulha dos inimigos (de min_x a max_x, na altura do meio do sprite)
    for (int i = 0; i < MAX_INIMIGOS; i++) {
        Inimigo *e = &lista_inimigos[i];
        if (!e->ativo || !e->imagem) {
            continue;
        }
        float y = e->y + al_get_bitmap_height (e->imagem) / 2.0;
        ALLEGRO_COLOR cor = (e->tipo == 0) ? al_map_rgba (255, 80, 80, 200) : al_map_rgba (255, 180, 40, 200);
        al_draw_line (e->min_x, y, e->max_x, y, cor, 2);
        al_draw_line (e->min_x, y - 6, e->min_x, y + 6, cor, 2);
        al_draw_line (e->max_x, y - 6, e->max_x, y + 6, cor, 2);
    }
}

bool salvar_mapa_fase (const char *prefixo) {
    ALLEGRO_BITMAP *mapa = al_create_bitmap (tamanho_nivel, SCREEN_H);
    if (!mapa) {
        fprintf (stderr, "Erro: nao foi possivel criar a imagem do mapa.\n");
        return false;
    }

    // Jogador fica na posicao inicial; a camera anda tela por tela
    for (int cx = 0; cx < tamanho_nivel; cx += SCREEN_W) {
        int largura = (cx + SCREEN_W <= tamanho_nivel) ? SCREEN_W : tamanho_nivel - cx;
        ALLEGRO_BITMAP *tela = al_create_sub_bitmap (mapa, cx, 0, largura, SCREEN_H);
        al_set_target_bitmap (tela);
        al_clear_to_color (al_map_rgb (0, 0, 0));
        camera_x = cx;
        draw_world();
        al_destroy_bitmap (tela);
    }

    al_set_target_bitmap (mapa);
    draw_anotacoes_mapa();

    char nome[300];
    snprintf (nome, sizeof (nome), "%s.png", prefixo);
    bool ok = al_save_bitmap (nome, mapa);
    printf ("%s %s\n", ok ? "Mapa salvo em" : "Falha ao salvar", nome);

    // Pedacos menores (mais faceis de ver na tela)
    for (int p = 0; ok && p * MAPA_PEDACO < tamanho_nivel; p++) {
        int x = p * MAPA_PEDACO;
        int largura = (x + MAPA_PEDACO <= tamanho_nivel) ? MAPA_PEDACO : tamanho_nivel - x;
        ALLEGRO_BITMAP *pedaco = al_create_sub_bitmap (mapa, x, 0, largura, SCREEN_H);
        snprintf (nome, sizeof (nome), "%s_%d.png", prefixo, p + 1);
        ok = al_save_bitmap (nome, pedaco);
        al_destroy_bitmap (pedaco);
    }

    al_set_target_backbuffer (janela);
    al_destroy_bitmap (mapa);
    return ok;
}
