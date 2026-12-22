#include "audio.h"
#include "game_state.h"
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

// ============================================================
// Configuracao
// ============================================================
#define MAX_SONS_SIMULTANEOS 16
#define VOLUME_EFEITOS 0.8          // Ganho maximo (nivel 10)
#define VOLUME_MUSICA 0.45          // Ganho maximo (nivel 10)
#define FATOR_MUSICA_PAUSE 0.33     // No pause, a musica toca a 1/3 do volume

static const char *arquivos_som[SOM_TOTAL] = {
    [SOM_PULO]           = "sons/pulo.wav",
    [SOM_DANO]           = "sons/dano.wav",
    [SOM_INIMIGO]        = "sons/inimigo.wav",
    [SOM_ITEM]           = "sons/item.wav",
    [SOM_CURA]           = "sons/cura.wav",
    [SOM_DESMORONAR]     = "sons/desmoronar.wav",
    [SOM_MENU_MOVER]     = "sons/menu_mover.wav",
    [SOM_MENU_CONFIRMAR] = "sons/menu_confirmar.wav",
    [SOM_DIALOGO]        = "sons/dialogo.wav",
    [SOM_VITORIA]        = "sons/vitoria.wav",
    [SOM_GAME_OVER]      = "sons/game_over.wav",
    [SOM_CHECKPOINT]     = "sons/checkpoint.wav",
};

static const char *arquivos_musica[MUSICA_TOTAL] = {
    [MUSICA_MENU]    = "sons/musica_menu.wav",
    [MUSICA_CASTELO] = "sons/musica_castelo.wav",
};

// ============================================================
// Estado do Audio
// ============================================================
static bool audio_ativo = false;
static bool mudo = false;
static int musica_atual = MUSICA_NENHUMA;
static int nivel_musica = 7;
static int nivel_efeitos = 8;

static ALLEGRO_SAMPLE *sons[SOM_TOTAL];
static ALLEGRO_SAMPLE *musicas[MUSICA_TOTAL];
static ALLEGRO_SAMPLE_INSTANCE *instancias_musica[MUSICA_TOTAL];

// ============================================================
// Configuracoes (arquivo texto: chave=valor)
// ============================================================
static int limitar_nivel (int nivel) {
    if (nivel < 0) return 0;
    if (nivel > VOLUME_NIVEIS) return VOLUME_NIVEIS;
    return nivel;
}

static void carregar_config() {
    FILE *f = fopen (ARQUIVO_CONFIG, "r");
    if (!f) {
        return; // Primeira vez: usa os valores padrao
    }

    char linha[64];
    int valor;
    while (fgets (linha, sizeof (linha), f)) {
        if (sscanf (linha, "musica=%d", &valor) == 1) {
            nivel_musica = limitar_nivel (valor);
        } else if (sscanf (linha, "efeitos=%d", &valor) == 1) {
            nivel_efeitos = limitar_nivel (valor);
        } else if (sscanf (linha, "mudo=%d", &valor) == 1) {
            mudo = (valor != 0);
        }
    }
    fclose (f);
}

static void salvar_config() {
    FILE *f = fopen (ARQUIVO_CONFIG, "w");
    if (!f) {
        fprintf (stderr, "Aviso: nao foi possivel salvar '%s'\n", ARQUIVO_CONFIG);
        return;
    }
    fprintf (f, "musica=%d\nefeitos=%d\nmudo=%d\n", nivel_musica, nivel_efeitos, mudo ? 1 : 0);
    fclose (f);
}

static void aplicar_mudo() {
    if (audio_ativo) {
        al_set_mixer_gain (al_get_default_mixer(), mudo ? 0.0 : 1.0);
    }
}

// ============================================================
// Funcao de Inicializacao do Audio
// ============================================================
bool init_audio() {
    carregar_config();

    if (!al_install_audio()) {
        fprintf (stderr, "Aviso: audio indisponivel, o jogo seguira sem som.\n");
        return false;
    }
    if (!al_init_acodec_addon()) {
        fprintf (stderr, "Aviso: falha ao iniciar codecs de audio, o jogo seguira sem som.\n");
        al_uninstall_audio();
        return false;
    }
    // Cria o mixer padrao e reserva canais para os efeitos
    if (!al_reserve_samples (MAX_SONS_SIMULTANEOS)) {
        fprintf (stderr, "Aviso: nenhum dispositivo de som, o jogo seguira sem som.\n");
        al_uninstall_audio();
        return false;
    }

    audio_ativo = true;
    aplicar_mudo();
    return true;
}

// ============================================================
// Funcao Carrega Sons e Musicas
// ============================================================
void load_audio_assets() {
    if (!audio_ativo) {
        return;
    }

    // --- 1. EFEITOS ---
    for (int i = 0; i < SOM_TOTAL; i++) {
        sons[i] = al_load_sample (arquivos_som[i]);
        if (!sons[i]) {
            fprintf (stderr, "Aviso: falha ao carregar '%s'\n", arquivos_som[i]);
        }
    }

    // --- 2. MUSICAS (instancias em loop ligadas ao mixer) ---
    for (int i = 0; i < MUSICA_TOTAL; i++) {
        musicas[i] = al_load_sample (arquivos_musica[i]);
        if (!musicas[i]) {
            fprintf (stderr, "Aviso: falha ao carregar '%s'\n", arquivos_musica[i]);
            continue;
        }
        instancias_musica[i] = al_create_sample_instance (musicas[i]);
        al_set_sample_instance_playmode (instancias_musica[i], ALLEGRO_PLAYMODE_LOOP);
        al_attach_sample_instance_to_mixer (instancias_musica[i], al_get_default_mixer());
    }
}

// ============================================================
// Funcoes de Reproducao
// ============================================================
void tocar_som (int som) {
    if (!audio_ativo || som < 0 || som >= SOM_TOTAL || !sons[som]) {
        return;
    }
    float ganho = VOLUME_EFEITOS * nivel_efeitos / VOLUME_NIVEIS;
    if (ganho > 0) {
        al_play_sample (sons[som], ganho, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
    }
}

void tocar_musica (int musica) {
    if (!audio_ativo || musica == musica_atual) {
        return;
    }

    // Para a musica anterior
    if (musica_atual != MUSICA_NENHUMA && instancias_musica[musica_atual]) {
        al_stop_sample_instance (instancias_musica[musica_atual]);
    }

    musica_atual = musica;

    // Inicia a nova do comeco
    if (musica != MUSICA_NENHUMA && instancias_musica[musica]) {
        al_set_sample_instance_position (instancias_musica[musica], 0);
        al_play_sample_instance (instancias_musica[musica]);
    }
}

// ============================================================
// Funcao Escolhe a Musica pelo Estado do Jogo (chamada a cada quadro)
// ============================================================
void atualizar_musica() {
    if (!audio_ativo) {
        return;
    }

    switch (estado_do_jogo) {
        case STATE_MENU:
            tocar_musica (MUSICA_MENU);
            break;
        case STATE_PLAYING:
        case STATE_TALKING:
        case STATE_PAUSE:
            tocar_musica (MUSICA_CASTELO);
            break;
        case STATE_OPCOES:
            // Mantem a musica de onde veio, para ouvir o ajuste de volume
            break;
        default:
            // Vitoria e Game Over: silencio para o jingle aparecer
            tocar_musica (MUSICA_NENHUMA);
            break;
    }

    // Aplica o volume escolhido (mais baixo no pause)
    if (musica_atual != MUSICA_NENHUMA && instancias_musica[musica_atual]) {
        float ganho = VOLUME_MUSICA * nivel_musica / VOLUME_NIVEIS;
        if (estado_do_jogo == STATE_PAUSE) {
            ganho *= FATOR_MUSICA_PAUSE;
        }
        al_set_sample_instance_gain (instancias_musica[musica_atual], ganho);
    }
}

// ============================================================
// Funcoes de Volume (Tela de Opcoes e tecla M)
// ============================================================
void alternar_mudo() {
    mudo = !mudo;
    aplicar_mudo();
    salvar_config();
}

bool som_mudo() {
    return mudo;
}

int obter_volume_musica() {
    return nivel_musica;
}

int obter_volume_efeitos() {
    return nivel_efeitos;
}

void definir_volume_musica (int nivel) {
    nivel = limitar_nivel (nivel);
    if (nivel != nivel_musica) {
        nivel_musica = nivel;
        salvar_config();
    }
}

void definir_volume_efeitos (int nivel) {
    nivel = limitar_nivel (nivel);
    if (nivel != nivel_efeitos) {
        nivel_efeitos = nivel;
        salvar_config();
    }
}

// ============================================================
// Funcao Limpar Memoria do Audio
// ============================================================
void shutdown_audio() {
    if (!audio_ativo) {
        return;
    }

    for (int i = 0; i < MUSICA_TOTAL; i++) {
        if (instancias_musica[i]) {
            al_destroy_sample_instance (instancias_musica[i]);
        }
        if (musicas[i]) {
            al_destroy_sample (musicas[i]);
        }
    }
    for (int i = 0; i < SOM_TOTAL; i++) {
        if (sons[i]) {
            al_destroy_sample (sons[i]);
        }
    }

    al_uninstall_audio();
    audio_ativo = false;
}
