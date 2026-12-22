#include "input.h"
#include "game_state.h"
#include "init.h"
#include "update.h"
#include "audio.h"
#include "fase.h"

// Mouse segurando a barra de volume (linha 1 ou 2 das Opcoes; 0 = nenhuma)
static int barra_arrastada = 0;

// ============================================================
// Funcoes Auxiliares dos Menus
// ============================================================
// Move a selecao circularmente entre os botoes 1..total
static void navegar_botoes (int delta, int total) {
    botao_selecionado += delta;
    if (botao_selecionado < 1) {
        botao_selecionado = total;
    }
    if (botao_selecionado > total) {
        botao_selecionado = 1;
    }
    tocar_som (SOM_MENU_MOVER);
}

// Retorna o botao (1..total) sob o mouse numa coluna de botoes empilhados, ou 0
static int botao_sob_mouse (int x1, int x2, int y1, int altura, int passo, int total) {
    if (mouse_x < x1 || mouse_x > x2) {
        return 0;
    }
    for (int i = 0; i < total; i++) {
        int topo = y1 + i * passo;
        if (mouse_y >= topo && mouse_y <= topo + altura) {
            return i + 1;
        }
    }
    return 0;
}

// Botao sob o mouse na tela atual
static int botao_da_tela_sob_mouse() {
    switch (estado_do_jogo) {
        case STATE_MENU:
            return botao_sob_mouse (BOTAO_X1, BOTAO_X2, MENU_BOTAO_Y1,
                                    MENU_BOTAO_ALTURA, MENU_BOTAO_PASSO, MENU_TOTAL_BOTOES);
        case STATE_PAUSE:
            return botao_sob_mouse (BOTAO_X1, BOTAO_X2, PAUSE_BOTAO_Y1,
                                    PAUSE_BOTAO_ALTURA, PAUSE_BOTAO_PASSO, PAUSE_TOTAL_BOTOES);
        case STATE_OPCOES:
            return botao_sob_mouse (OPCOES_X1, OPCOES_X2, OPCOES_LINHA_Y1,
                                    OPCOES_LINHA_ALTURA, OPCOES_LINHA_PASSO, OPCOES_TOTAL_LINHAS);
        default:
            return 0;
    }
}

// ============================================================
// Funcoes da Tela de Opcoes
// ============================================================
static void abrir_opcoes() {
    estado_antes_opcoes = estado_do_jogo;
    estado_do_jogo = STATE_OPCOES;
    botao_selecionado = 1;
    tocar_som (SOM_MENU_CONFIRMAR);
}

static void fechar_opcoes() {
    estado_do_jogo = estado_antes_opcoes;
    botao_selecionado = 2; // Volta com "Opcoes" selecionado
    barra_arrastada = 0;
    tocar_som (SOM_MENU_MOVER);
}

// Muda o volume de uma linha (1 = Musica, 2 = Efeitos) para 'nivel'
static void definir_volume_linha (int linha, int nivel) {
    if (linha == 1) {
        definir_volume_musica (nivel);
    }
    else if (linha == 2) {
        int antes = obter_volume_efeitos();
        definir_volume_efeitos (nivel);
        if (obter_volume_efeitos() != antes) {
            tocar_som (SOM_MENU_MOVER); // Amostra do novo volume
        }
    }
}

// Ajuste por teclado (setas esquerda/direita) na linha selecionada
static void ajustar_linha_opcoes (int delta) {
    if (botao_selecionado == 1) {
        definir_volume_linha (1, obter_volume_musica() + delta);
    }
    else if (botao_selecionado == 2) {
        definir_volume_linha (2, obter_volume_efeitos() + delta);
    }
    else if (botao_selecionado == 3) {
        alternar_mudo();
    }
}

// Converte a posicao X do mouse na barra para um nivel de volume (0..10)
static int nivel_pela_posicao_mouse() {
    float fracao = (float)(mouse_x - OPCOES_BARRA_X1) / (OPCOES_BARRA_X2 - OPCOES_BARRA_X1);
    int nivel = (int)(fracao * VOLUME_NIVEIS + 0.5);
    if (nivel < 0) nivel = 0;
    if (nivel > VOLUME_NIVEIS) nivel = VOLUME_NIVEIS;
    return nivel;
}

// ============================================================
// Funcoes de Ativacao (mouse ou ENTER)
// ============================================================
// Menu Principal: 1 Jogar, 2 Opcoes, 3 Sair
static void ativar_botao_menu (bool *running) {
    if (botao_selecionado == 1) {
        tocar_som (SOM_MENU_CONFIRMAR);
        trocar_estado (STATE_PLAYING, REINICIO_JOGO);
    }
    else if (botao_selecionado == 2) {
        abrir_opcoes();
    }
    else if (botao_selecionado == 3) {
        *running = false;
    }
}

// Pause: 1 Continuar, 2 Opcoes, 3 Menu Principal, 4 Sair
static void ativar_botao_pause (bool *running) {
    if (botao_selecionado == 1) {
        tocar_som (SOM_MENU_CONFIRMAR);
        estado_do_jogo = STATE_PLAYING;
        botao_selecionado = 0;
    }
    else if (botao_selecionado == 2) {
        abrir_opcoes();
    }
    else if (botao_selecionado == 3) {
        tocar_som (SOM_MENU_CONFIRMAR);
        trocar_estado (STATE_MENU, REINICIO_JOGO);
    }
    else if (botao_selecionado == 4) {
        *running = false;
    }
}

// Opcoes: 1 Musica, 2 Efeitos, 3 Som (liga/desliga), 4 Voltar
static void ativar_linha_opcoes() {
    if (botao_selecionado == 3) {
        alternar_mudo();
    }
    else if (botao_selecionado == 4) {
        fechar_opcoes();
    }
}

// ============================================================
// Funcao Decisoes de Interacoes
// ============================================================
void handle_input (ALLEGRO_EVENT *evento, bool *running) {
    // --- 1. FECHAR A JANELA (X) ---
    if (evento->type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
        *running = false;
        return;
    }

    // Ignora entradas durante o fade entre telas
    if (transicao_ativa()) {
        return;
    }

    // --- 2. EVENTO MOVIMENTO MOUSE ---
    if (evento->type == ALLEGRO_EVENT_MOUSE_AXES) {
        int botao_anterior = botao_selecionado;

        // Atualiza as coordenadas do mouse
        mouse_x = evento->mouse.x;
        mouse_y = evento->mouse.y;

        // 2.1. Arrastando a barra de volume: segue o mouse
        if (estado_do_jogo == STATE_OPCOES && barra_arrastada != 0) {
            definir_volume_linha (barra_arrastada, nivel_pela_posicao_mouse());
            return;
        }

        // 2.2. Destaca o botao sob o mouse (Menu, Pause e Opcoes)
        if (estado_do_jogo == STATE_MENU || estado_do_jogo == STATE_PAUSE ||
            estado_do_jogo == STATE_OPCOES) {
            botao_selecionado = botao_da_tela_sob_mouse();
        }

        // Som ao passar o mouse sobre um botao novo
        if (botao_selecionado != botao_anterior && botao_selecionado != 0) {
            tocar_som (SOM_MENU_MOVER);
        }
    }

    // --- 3. EVENTO CLIQUE DO MOUSE ---
    else if (evento->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        mouse_x = evento->mouse.x;
        mouse_y = evento->mouse.y;

        // So conta o clique em cima de um botao
        int botao = botao_da_tela_sob_mouse();
        if (botao == 0) {
            return;
        }
        botao_selecionado = botao;

        if (estado_do_jogo == STATE_MENU) {
            ativar_botao_menu (running);
        }
        else if (estado_do_jogo == STATE_PAUSE) {
            ativar_botao_pause (running);
        }
        else if (estado_do_jogo == STATE_OPCOES) {
            // Clique na barra de volume: ajusta e comeca a arrastar
            if ((botao == 1 || botao == 2) &&
                mouse_x >= OPCOES_BARRA_X1 - 10 && mouse_x <= OPCOES_BARRA_X2 + 10) {
                barra_arrastada = botao;
                definir_volume_linha (botao, nivel_pela_posicao_mouse());
            } else {
                ativar_linha_opcoes();
            }
        }
    }

    // --- 3.1. SOLTOU O MOUSE: para de arrastar ---
    else if (evento->type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
        barra_arrastada = 0;
    }

    // --- 3.2. SETAS esquerda/direita NAS OPCOES (KEY_CHAR repete ao segurar) ---
    else if (evento->type == ALLEGRO_EVENT_KEY_CHAR) {
        int tecla = evento->keyboard.keycode;
        if (estado_do_jogo == STATE_OPCOES &&
            (tecla == ALLEGRO_KEY_LEFT || tecla == ALLEGRO_KEY_RIGHT)) {
            // Som liga/desliga so no primeiro aperto, nao na repeticao
            if (botao_selecionado == 3 && evento->keyboard.repeat) {
                return;
            }
            ajustar_linha_opcoes ((tecla == ALLEGRO_KEY_LEFT) ? -1 : 1);
        }
    }

    // --- 4. EVENTO TECLADO ---
    else if (evento->type == ALLEGRO_EVENT_KEY_DOWN) {
        int tecla = evento->keyboard.keycode;

        // --- 4.1. Logica de Interacao (Tecla E) ---
        if (tecla == ALLEGRO_KEY_E) {

            // Se estamos JOGANDO, tentamos FALAR ou USAR PORTA
            if (estado_do_jogo == STATE_PLAYING && is_on_ground) {

                // --- 1. Interacao com NPC ---
                if (perto_do_npc()) {
                    estado_do_jogo = STATE_TALKING;

                    if (tem_pocao) {
                        dialogo_atual = "Oh! Voce conseguiu acha-lo!!";
                        player_hp = PLAYER_MAX_HP;
                        tem_pocao = false;
                        companheiro_entregue = true;
                        tocar_som (SOM_CURA);
                    }
                    else if (companheiro_entregue) {
                         dialogo_atual = "Estou me sentindo otimo agora, obrigado!";
                         tocar_som (SOM_DIALOGO);
                    }
                    else {
                        dialogo_atual = "Perdi meu companheiro... consegue encontra-lo??";
                        tocar_som (SOM_DIALOGO);
                    }
                }

                // --- 2. Interacao com Porta (Vitoria) ---
                else if (perto_da_porta()) {
                    if (tem_proxima_fase()) {
                        // Segue para a proxima fase
                        tocar_som (SOM_CHECKPOINT);
                        trocar_estado (STATE_PLAYING, REINICIO_PROXIMA_FASE);
                    } else {
                        // Ultima fase: vitoria
                        tocar_som (SOM_VITORIA);
                        trocar_estado (STATE_VICTORY, REINICIO_NENHUM);
                    }
                }
            }
            // Se ja estamos FALANDO, 'E' fecha dialogo
            else if (estado_do_jogo == STATE_TALKING) {
                estado_do_jogo = STATE_PLAYING;
            }
        }

        // --- 4.2. LIGAR/DESLIGAR SOM (Tecla M) ---
        if (tecla == ALLEGRO_KEY_M) {
            alternar_mudo();
        }

        // --- 4.3. NAVEGACAO DOS MENUS (SETAS cima/baixo) ---
        if (tecla == ALLEGRO_KEY_UP || tecla == ALLEGRO_KEY_DOWN) {
            int delta = (tecla == ALLEGRO_KEY_UP) ? -1 : 1;

            if (estado_do_jogo == STATE_MENU) {
                navegar_botoes (delta, MENU_TOTAL_BOTOES);
            }
            else if (estado_do_jogo == STATE_PAUSE) {
                navegar_botoes (delta, PAUSE_TOTAL_BOTOES);
            }
            else if (estado_do_jogo == STATE_OPCOES) {
                navegar_botoes (delta, OPCOES_TOTAL_LINHAS);
            }
        }

        // --- 5. LOGICA DO 'ESC' (depende do estado) ---
        if (tecla == ALLEGRO_KEY_ESCAPE) {
            if (estado_do_jogo == STATE_PLAYING) {
                estado_do_jogo = STATE_PAUSE;
                botao_selecionado = 0;
                tocar_som (SOM_MENU_MOVER);
            }
            else if (estado_do_jogo == STATE_PAUSE) {
                estado_do_jogo = STATE_PLAYING;
                botao_selecionado = 0;
            }
            else if (estado_do_jogo == STATE_OPCOES) {
                fechar_opcoes();
            }
            else if (estado_do_jogo == STATE_TALKING) {
                estado_do_jogo = STATE_PLAYING;
            }
            else if (estado_do_jogo == STATE_GAME_OVER) {
                // Desiste do checkpoint e volta ao menu
                tocar_som (SOM_MENU_CONFIRMAR);
                trocar_estado (STATE_MENU, REINICIO_JOGO);
            }
            else if (estado_do_jogo == STATE_MENU) {
                *running = false;
            }
        }

        // --- 6. LOGICA DO 'ENTER' ---
        if (tecla == ALLEGRO_KEY_ENTER) {
            if (estado_do_jogo == STATE_MENU) {
                // Sem nada selecionado, ENTER inicia o jogo
                if (botao_selecionado == 0) {
                    botao_selecionado = 1;
                }
                ativar_botao_menu (running);
            }
            else if (estado_do_jogo == STATE_PAUSE) {
                ativar_botao_pause (running);
            }
            else if (estado_do_jogo == STATE_OPCOES) {
                ativar_linha_opcoes();
            }
            else if (estado_do_jogo == STATE_GAME_OVER && checkpoint_atual >= 0) {
                // Tenta de novo a partir da ultima tocha acesa
                tocar_som (SOM_MENU_CONFIRMAR);
                trocar_estado (STATE_PLAYING, REINICIO_CHECKPOINT);
            }
            else if (estado_do_jogo == STATE_GAME_OVER || estado_do_jogo == STATE_VICTORY) {
                // Reseta o jogo e volta ao menu
                tocar_som (SOM_MENU_CONFIRMAR);
                trocar_estado (STATE_MENU, REINICIO_JOGO);
            }
        }
    }
}
