// ============================================================
// Gerador de Sons (clima de masmorra) para o jogo
// Gera os arquivos .wav da pasta 'sons/' por sintese.
// Uso: make sons   (ou compile e rode a partir da raiz do projeto)
// ============================================================
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAXA 22050          // Amostras por segundo (mono, 16 bits)
#define PI 3.14159265358979

// --- Notacao das musicas ---
#define P 0                 // Pausa
#define H -1                // Segura a nota anterior por mais um passo

// ============================================================
// Buffer de Audio
// ============================================================
typedef struct {
    float *dados;
    int n;
} Buffer;

static Buffer novo_buffer (float segundos) {
    Buffer b;
    b.n = (int)(segundos * TAXA);
    b.dados = calloc (b.n, sizeof (float));
    return b;
}

static float duracao (Buffer b) {
    return (float)b.n / TAXA;
}

// Ajusta o volume para que o pico fique em 'pico' (sons consistentes entre si)
static void normalizar (Buffer b, float pico) {
    float maior = 0;
    for (int i = 0; i < b.n; i++) {
        if (fabsf (b.dados[i]) > maior) {
            maior = fabsf (b.dados[i]);
        }
    }
    if (maior > 0) {
        for (int i = 0; i < b.n; i++) {
            b.dados[i] *= pico / maior;
        }
    }
}

// Grava o buffer como WAV PCM 16 bits mono, com limitador suave
static void salvar_wav (const char *caminho, Buffer b) {
    FILE *f = fopen (caminho, "wb");
    if (!f) {
        fprintf (stderr, "Falha ao criar %s\n", caminho);
        exit (1);
    }

    int bytes_dados = b.n * 2;
    int taxa_bytes = TAXA * 2;
    short canais = 1, bits = 16, bloco = 2, formato = 1;
    int tam_fmt = 16, tam_riff = 36 + bytes_dados;
    int taxa = TAXA;

    fwrite ("RIFF", 1, 4, f); fwrite (&tam_riff, 4, 1, f);
    fwrite ("WAVEfmt ", 1, 8, f); fwrite (&tam_fmt, 4, 1, f);
    fwrite (&formato, 2, 1, f); fwrite (&canais, 2, 1, f);
    fwrite (&taxa, 4, 1, f); fwrite (&taxa_bytes, 4, 1, f);
    fwrite (&bloco, 2, 1, f); fwrite (&bits, 2, 1, f);
    fwrite ("data", 1, 4, f); fwrite (&bytes_dados, 4, 1, f);

    for (int i = 0; i < b.n; i++) {
        short s = (short)(tanh (b.dados[i]) * 32000);
        fwrite (&s, 2, 1, f);
    }
    fclose (f);
    free (b.dados);
    printf ("  %s\n", caminho);
}

// ============================================================
// Osciladores
// ============================================================
enum { QUADRADA, QUADRADA_FINA, TRIANGULAR, SENO, SINO };

static float ruido() {
    return (rand() / (float)RAND_MAX) * 2.0f - 1.0f;
}

static float nota_para_freq (int midi) {
    return 440.0f * powf (2.0f, (midi - 69) / 12.0f);
}

static float oscilar (int timbre, double fase) {
    double f = fmod (fase, 1.0);
    switch (timbre) {
        case QUADRADA:      return (f < 0.5) ? 1.0f : -1.0f;
        case QUADRADA_FINA: return (f < 0.25) ? 1.0f : -1.0f;
        case TRIANGULAR:    return (float)(f < 0.5 ? 4.0 * f - 1.0 : 3.0 - 4.0 * f);
        case SENO:          return (float)sin (2 * PI * fase);
        default:
            // Sino: fundamental + parciais inarmonicas (som metalico)
            return (float)((sin (2 * PI * fase) +
                            0.5 * sin (2 * PI * fase * 2.76) +
                            0.25 * sin (2 * PI * fase * 5.40)) / 1.75);
    }
}

// ============================================================
// Tom com variacao de frequencia (f0 -> f1), envelope e vibrato
// ============================================================
// ataque: segundos ate o volume maximo; decaimento: quao rapido some
// vibrato: profundidade (0 = nenhum, 0.01 = 1% da frequencia) a 5 Hz
static void tom (Buffer b, float inicio, float dur, float f0, float f1, int timbre,
                 float volume, float ataque, float decaimento, float vibrato) {
    int i0 = (int)(inicio * TAXA);
    int n = (int)(dur * TAXA);
    double fase = 0;

    for (int i = 0; i < n && i0 + i < b.n; i++) {
        float t = (float)i / TAXA;
        float progresso = (float)i / n;
        float freq = f0 + (f1 - f0) * progresso;
        freq *= 1.0f + vibrato * sinf (2 * PI * 5.0f * t);

        float env = (t < ataque) ? t / ataque : expf (-(t - ataque) * decaimento);
        env *= 1.0f - powf (progresso, 8.0f); // Fecha suavemente no final (sem estalo)

        b.dados[i0 + i] += oscilar (timbre, fase) * volume * env;
        fase += freq / TAXA;
    }
}

// Nota simples por numero MIDI
static void nota (Buffer b, float inicio, float dur, int midi, int timbre,
                  float volume, float ataque, float decaimento, float vibrato) {
    float f = nota_para_freq (midi);
    tom (b, inicio, dur, f, f, timbre, volume, ataque, decaimento, vibrato);
}

// Ruido com filtro passa-baixa (corte 0..1: menor = mais grave)
static void ruido_filtrado (Buffer b, float inicio, float dur, float volume,
                            float corte, float decaimento) {
    int i0 = (int)(inicio * TAXA);
    int n = (int)(dur * TAXA);
    float filtrado = 0;

    for (int i = 0; i < n && i0 + i < b.n; i++) {
        float t = (float)i / TAXA;
        filtrado += corte * (ruido() - filtrado);
        float env = expf (-t * decaimento) * (1.0f - powf ((float)i / n, 8.0f));
        b.dados[i0 + i] += filtrado * volume * env;
    }
}

// Gota d'agua: seno curto com a altura subindo rapido
static void gota (Buffer b, float inicio, float freq, float volume) {
    tom (b, inicio, 0.09f, freq, freq * 2.3f, SENO, volume, 0.001f, 35.0f, 0);
}

// ============================================================
// Reverb (eco de sala de pedra) - algoritmo de Schroeder/Freeverb
// 6 filtros comb em paralelo + 2 all-pass em serie.
// circular = 1: a cauda do final "da a volta" e cai no inicio (loop sem emenda)
// ============================================================
#define NUM_COMBS 6
#define NUM_ALLPASS 2

static void aplicar_reverb (Buffer b, float mistura, float feedback, int circular) {
    const int atrasos_comb[NUM_COMBS] = { 558, 594, 639, 678, 711, 746 };
    const int atrasos_ap[NUM_ALLPASS] = { 278, 170 };
    const float amortecimento = 0.35f; // Abafa os agudos do eco (pedra)

    float *comb[NUM_COMBS], filtro[NUM_COMBS] = { 0 };
    float *ap[NUM_ALLPASS];
    int pos_comb[NUM_COMBS] = { 0 }, pos_ap[NUM_ALLPASS] = { 0 };

    for (int c = 0; c < NUM_COMBS; c++) comb[c] = calloc (atrasos_comb[c], sizeof (float));
    for (int a = 0; a < NUM_ALLPASS; a++) ap[a] = calloc (atrasos_ap[a], sizeof (float));

    float *molhado = calloc (b.n, sizeof (float));
    int passadas = circular ? 2 : 1;

    for (int p = 0; p < passadas; p++) {
        for (int i = 0; i < b.n; i++) {
            float entrada = b.dados[i] * 0.05f;
            float saida = 0;

            for (int c = 0; c < NUM_COMBS; c++) {
                float y = comb[c][pos_comb[c]];
                filtro[c] = y * (1 - amortecimento) + filtro[c] * amortecimento;
                comb[c][pos_comb[c]] = entrada + filtro[c] * feedback;
                pos_comb[c] = (pos_comb[c] + 1) % atrasos_comb[c];
                saida += y;
            }
            for (int a = 0; a < NUM_ALLPASS; a++) {
                float guardado = ap[a][pos_ap[a]];
                float y = -saida + guardado;
                ap[a][pos_ap[a]] = saida + guardado * 0.5f;
                pos_ap[a] = (pos_ap[a] + 1) % atrasos_ap[a];
                saida = y;
            }

            // So a ultima passada vale (na circular, a primeira so "enche" o eco)
            if (p == passadas - 1) {
                molhado[i] = saida;
            }
        }
    }

    for (int i = 0; i < b.n; i++) {
        b.dados[i] += molhado[i] * mistura;
    }

    for (int c = 0; c < NUM_COMBS; c++) free (comb[c]);
    for (int a = 0; a < NUM_ALLPASS; a++) free (ap[a]);
    free (molhado);
}

// Passa-baixa na mistura inteira (corte 0..1: menor = mais abafado).
// Circular: roda duas vezes para o estado do filtro emendar no loop.
static void abafar (Buffer b, float corte) {
    float estado = 0;
    for (int p = 0; p < 2; p++) {
        for (int i = 0; i < b.n; i++) {
            estado += corte * (b.dados[i] - estado);
            if (p == 1) {
                b.dados[i] = estado;
            }
        }
    }
}

// Efeito sonoro: eco + volume final + grava
static void finalizar_efeito (Buffer b, const char *caminho, float reverb, float pico) {
    aplicar_reverb (b, reverb, 0.82f, 0);
    normalizar (b, pico);
    salvar_wav (caminho, b);
}

// ============================================================
// Elementos de Fundo das Musicas (continuos no loop)
// ============================================================
// Drone grave: dois osciladores levemente desafinados (batimento lento).
// As frequencias sao arredondadas para caber um numero inteiro de ciclos
// no loop, assim o fim emenda no comeco sem estalo.
static void drone (Buffer b, int midi, float volume) {
    float L = duracao (b);
    float f1 = roundf (nota_para_freq (midi) * L) / L;
    float f2 = f1 + 1.0f / L;                   // Desafinado: 1 batimento por loop
    float lfo = roundf (0.15f * L) / L;         // "Respiracao" lenta do volume

    for (int i = 0; i < b.n; i++) {
        double t = (double)i / TAXA;
        float amp = 0.7f + 0.3f * sinf (2 * PI * lfo * t);
        b.dados[i] += volume * amp * (0.6f * sin (2 * PI * f1 * t) +
                                      0.4f * oscilar (TRIANGULAR, f2 * t));
    }
}

// Vento: ruido grave com rajadas que valem zero no inicio e no fim do loop
static void vento (Buffer b, float volume, int rajadas) {
    float filtrado = 0, filtrado2 = 0;
    float L = duracao (b);

    for (int i = 0; i < b.n; i++) {
        float t = (float)i / TAXA;
        float rajada = sinf (PI * rajadas * t / L);
        filtrado += 0.02f * (ruido() - filtrado);
        filtrado2 += 0.05f * (filtrado - filtrado2);
        b.dados[i] += filtrado2 * volume * rajada * rajada * 8.0f;
    }
}

// ============================================================
// Sequenciador: toca uma trilha de notas MIDI (P = pausa, H = segura)
// ============================================================
static void tocar_trilha (Buffer b, const int *notas, int passos, float dur_passo, int timbre,
                          float volume, float ataque, float decaimento, float vibrato) {
    for (int i = 0; i < passos; i++) {
        if (notas[i] <= 0) {
            continue;
        }
        int dur = 1;
        while (i + dur < passos && notas[i + dur] == H) {
            dur++;
        }
        nota (b, i * dur_passo, dur * dur_passo * 0.97f, notas[i], timbre,
              volume, ataque, decaimento, vibrato);
    }
}

// Acordes longos de ataque lento ("pad"), um por compasso.
// oitava_extra: camada de seno uma oitava acima (+12, mais clara) ou abaixo (-12, mais escura)
static void tocar_pads (Buffer b, int acordes[][3], int compassos, float dur_compasso,
                        float volume, int oitava_extra) {
    for (int c = 0; c < compassos; c++) {
        for (int v = 0; v < 3; v++) {
            float inicio = c * dur_compasso;
            nota (b, inicio, dur_compasso * 0.98f, acordes[c][v], TRIANGULAR,
                  volume, 0.9f, 0.25f, 0.004f);
            nota (b, inicio, dur_compasso * 0.98f, acordes[c][v] + oitava_extra, SENO,
                  volume * 0.4f, 1.2f, 0.25f, 0.006f);
        }
    }
}

// ============================================================
// EFEITOS SONOROS
// ============================================================
static void gerar_efeitos() {
    Buffer b;

    // --- 1. Pulo: sopro curto subindo, abafado ---
    b = novo_buffer (0.6f);
    tom (b, 0, 0.16f, 160, 380, TRIANGULAR, 0.5f, 0.003f, 10.0f, 0);
    tom (b, 0, 0.14f, 320, 760, SENO, 0.2f, 0.003f, 12.0f, 0);
    finalizar_efeito (b, "sons/pulo.wav", 0.25f, 0.55f);

    // --- 2. Dano: pancada grave + ruido ---
    b = novo_buffer (1.0f);
    tom (b, 0, 0.35f, 180, 55, QUADRADA, 0.3f, 0.002f, 7.0f, 0);
    tom (b, 0, 0.3f, 90, 40, SENO, 0.6f, 0.002f, 8.0f, 0);
    ruido_filtrado (b, 0, 0.3f, 0.6f, 0.25f, 10.0f);
    finalizar_efeito (b, "sons/dano.wav", 0.3f, 0.85f);

    // --- 3. Inimigo derrotado: suspiro fantasma se dissipando ---
    b = novo_buffer (1.4f);
    tom (b, 0, 0.55f, 700, 150, SENO, 0.4f, 0.01f, 4.0f, 0.04f);
    tom (b, 0.03f, 0.5f, 1050, 230, SENO, 0.15f, 0.01f, 5.0f, 0.05f);
    ruido_filtrado (b, 0, 0.45f, 0.35f, 0.15f, 6.0f);
    finalizar_efeito (b, "sons/inimigo.wav", 0.45f, 0.7f);

    // --- 4. Pegar item: arpejo de sinos ---
    b = novo_buffer (1.8f);
    int item[] = { 81, 84, 88, 93 };
    for (int i = 0; i < 4; i++) {
        nota (b, i * 0.09f, 0.8f, item[i], SINO, 0.35f, 0.002f, 4.0f, 0);
    }
    finalizar_efeito (b, "sons/item.wav", 0.4f, 0.7f);

    // --- 5. Cura: sinos subindo sobre um acorde suave ---
    b = novo_buffer (2.6f);
    int cura[] = { 69, 72, 76, 81, 84 };
    for (int i = 0; i < 5; i++) {
        nota (b, i * 0.12f, 1.2f, cura[i], SINO, 0.3f, 0.002f, 3.0f, 0);
    }
    nota (b, 0, 1.6f, 57, TRIANGULAR, 0.2f, 0.3f, 1.0f, 0.005f);
    nota (b, 0, 1.6f, 64, TRIANGULAR, 0.2f, 0.3f, 1.0f, 0.005f);
    finalizar_efeito (b, "sons/cura.wav", 0.5f, 0.75f);

    // --- 6. Plataforma desmoronando: ronco de pedra + cascalho ---
    b = novo_buffer (1.6f);
    ruido_filtrado (b, 0, 0.8f, 1.0f, 0.06f, 3.0f);
    tom (b, 0, 0.6f, 70, 35, SENO, 0.5f, 0.01f, 4.0f, 0);
    for (int i = 0; i < 6; i++) {
        ruido_filtrado (b, 0.1f + 0.09f * i + (rand() % 40) / 1000.0f, 0.03f, 0.4f, 0.7f, 60.0f);
    }
    finalizar_efeito (b, "sons/desmoronar.wav", 0.35f, 0.8f);

    // --- 7. Menu: mover selecao (sino baixo e curto) ---
    b = novo_buffer (0.8f);
    nota (b, 0, 0.4f, 69, SINO, 0.3f, 0.001f, 8.0f, 0);
    finalizar_efeito (b, "sons/menu_mover.wav", 0.3f, 0.45f);

    // --- 8. Menu: confirmar (dois sinos graves) ---
    b = novo_buffer (1.6f);
    nota (b, 0, 0.9f, 62, SINO, 0.35f, 0.001f, 4.0f, 0);
    nota (b, 0.1f, 0.9f, 69, SINO, 0.35f, 0.001f, 4.0f, 0);
    finalizar_efeito (b, "sons/menu_confirmar.wav", 0.4f, 0.6f);

    // --- 9. Dialogo: murmurio curto ---
    b = novo_buffer (0.7f);
    tom (b, 0, 0.08f, 300, 340, SENO, 0.4f, 0.005f, 15.0f, 0);
    tom (b, 0.08f, 0.1f, 450, 420, SENO, 0.4f, 0.005f, 15.0f, 0);
    finalizar_efeito (b, "sons/dialogo.wav", 0.3f, 0.5f);

    // --- 10. Vitoria: sinos em Re menor que resolvem em Re maior ---
    b = novo_buffer (4.5f);
    int subida[] = { 74, 77, 81, 86 };
    for (int i = 0; i < 4; i++) {
        nota (b, i * 0.25f, 1.0f, subida[i], SINO, 0.3f, 0.002f, 3.0f, 0);
    }
    int acorde_final[] = { 74, 78, 81, 86 }; // Fa# = terca maior: luz no fim
    for (int i = 0; i < 4; i++) {
        nota (b, 1.1f, 2.8f, acorde_final[i], SINO, 0.25f, 0.002f, 1.2f, 0);
    }
    nota (b, 1.1f, 3.0f, 50, TRIANGULAR, 0.3f, 0.4f, 0.6f, 0.004f);
    nota (b, 1.1f, 3.0f, 57, TRIANGULAR, 0.25f, 0.4f, 0.6f, 0.004f);
    finalizar_efeito (b, "sons/vitoria.wav", 0.5f, 0.8f);

    // --- 11. Game over: sino grave dobrando + drone descendo ---
    b = novo_buffer (4.5f);
    for (int i = 0; i < 3; i++) {
        nota (b, i * 0.9f, 1.5f, 50, SINO, 0.5f, 0.002f, 1.5f, 0);
    }
    tom (b, 0, 2.8f, 73, 55, TRIANGULAR, 0.3f, 0.5f, 0.5f, 0);
    finalizar_efeito (b, "sons/game_over.wav", 0.55f, 0.8f);
}

// ============================================================
// MUSICAS (loops)
// ============================================================

// --- Castelo: Re frigio, sombria (Dm Eb Dm C#dim | Dm Bb Gm A(b9)), 56 BPM ---
static void gerar_musica_castelo() {
    const float dur_passo = 60.0f / 56.0f / 2.0f;   // Colcheia
    const int passos = 64;                           // 8 compassos de 4 tempos
    const float dur_compasso = dur_passo * 8;

    int acordes[8][3] = {
        { 50, 53, 57 }, { 51, 55, 58 }, { 50, 53, 57 }, { 49, 52, 55 },   // Dm Eb Dm C#dim
        { 50, 53, 57 }, { 46, 50, 53 }, { 50, 55, 58 }, { 49, 52, 58 }    // Dm Bb Gm A(b9)
    };

    // Sinos graves, notas longas e meios-tons (Re-Mib, La-Sib): tensao
    int melodia[64] = {
        69, H, H, H, P, P, 70, H,       // La ... Sib
        70, H, H, H, 67, H, H, H,       // Sib, Sol
        65, H, H, H, 62, H, H, H,       // Fa, Re
        61, H, H, H, P, P, P, P,        // Do#
        62, H, 63, H, 62, H, H, H,      // Re Mib Re
        65, H, H, H, 70, H, H, H,       // Fa, Sib
        67, H, H, H, 63, H, H, H,       // Sol, Mib
        61, H, H, H, H, H, P, P         // Do#
    };

    Buffer b = novo_buffer (passos * dur_passo);

    drone (b, 26, 0.4f);                                     // Re bem grave
    drone (b, 32, 0.12f);                                    // Lab: tritono, inquietante
    tocar_pads (b, acordes, 8, dur_compasso, 0.13f, -12);    // Camada uma oitava abaixo
    tocar_trilha (b, melodia, passos, dur_passo, SINO, 0.2f, 0.002f, 1.0f, 0);
    vento (b, 0.3f, 2);

    // Sino grave distante a cada dois compassos
    for (int c = 0; c < 8; c += 2) {
        nota (b, c * dur_compasso, dur_compasso * 1.5f, 38, SINO, 0.35f, 0.003f, 0.9f, 0);
    }

    // Batimento cardiaco lento e grave
    for (int c = 0; c < 8; c++) {
        float t = c * dur_compasso;
        tom (b, t, 0.35f, 55, 30, SENO, 0.5f, 0.003f, 8.0f, 0);
        tom (b, t + dur_passo * 0.7f, 0.3f, 50, 28, SENO, 0.32f, 0.003f, 9.0f, 0);
    }

    // Lamento fantasma: notas agudas raras deslizando com vibrato largo
    tom (b, 6.0f, 4.0f, 880, 830, SENO, 0.05f, 1.5f, 0.5f, 0.02f);
    tom (b, 23.0f, 4.0f, 932, 880, SENO, 0.05f, 1.5f, 0.5f, 0.02f);

    // Gotas d'agua, mais espacadas
    float tempos_gota[] = { 2.1f, 9.4f, 14.8f, 21.3f, 29.6f };
    for (int i = 0; i < 5; i++) {
        gota (b, tempos_gota[i], 900.0f + (rand() % 600), 0.09f);
    }

    aplicar_reverb (b, 0.65f, 0.88f, 1);
    abafar (b, 0.45f);                                       // Tira o brilho da mistura
    normalizar (b, 0.7f);
    salvar_wav ("sons/musica_castelo.wav", b);
}

// --- Menu: La menor, misteriosa e calma (Am F Dm E), 60 BPM ---
static void gerar_musica_menu() {
    const float dur_passo = 60.0f / 60.0f / 2.0f;
    const int passos = 64;
    const float dur_compasso = dur_passo * 8;

    int acordes[8][3] = {
        { 57, 60, 64 }, { 53, 57, 60 }, { 50, 53, 57 }, { 52, 56, 59 },
        { 57, 60, 64 }, { 53, 57, 60 }, { 50, 53, 57 }, { 52, 56, 59 }
    };

    // Caixinha de musica: arpejo nas notas do acorde, uma oitava acima
    int notas_arpejo[8][4] = {
        { 69, 72, 76, 81 }, { 65, 69, 72, 77 }, { 62, 65, 69, 74 }, { 64, 68, 71, 76 },
        { 69, 72, 76, 81 }, { 65, 69, 72, 77 }, { 62, 65, 69, 74 }, { 64, 68, 71, 76 }
    };
    int ordem[8] = { 0, 1, 2, 3, 2, 1, 0, 1 };
    int arpejo[64];
    for (int c = 0; c < 8; c++) {
        for (int s = 0; s < 8; s++) {
            arpejo[c * 8 + s] = notas_arpejo[c][ordem[s]] + 12;
        }
    }

    // Melodia grave com vibrato (como uma flauta distante)
    int melodia[64] = {
        76, H, H, H, H, H, 74, H,
        72, H, H, H, 69, H, H, H,
        74, H, H, H, 77, H, 76, H,
        71, H, H, H, H, H, P, P,
        76, H, H, H, 79, H, 77, H,
        76, H, 72, H, 69, H, H, H,
        74, H, 72, H, 71, H, 69, H,
        68, H, H, H, H, H, P, P
    };

    Buffer b = novo_buffer (passos * dur_passo);

    drone (b, 33, 0.3f);                                     // La grave continuo
    tocar_pads (b, acordes, 8, dur_compasso, 0.1f, 12);
    tocar_trilha (b, arpejo, passos, dur_passo, SINO, 0.08f, 0.002f, 3.0f, 0);
    tocar_trilha (b, melodia, passos, dur_passo, TRIANGULAR, 0.18f, 0.15f, 0.6f, 0.008f);
    vento (b, 0.2f, 3);

    aplicar_reverb (b, 0.5f, 0.86f, 1);
    normalizar (b, 0.7f);
    salvar_wav ("sons/musica_menu.wav", b);
}

// --- Checkpoint: chama da tocha acendendo + sinos ---
// Gerado depois das musicas para nao mudar a sequencia aleatoria delas
static void gerar_som_checkpoint() {
    Buffer b = novo_buffer (2.0f);
    ruido_filtrado (b, 0, 0.5f, 0.6f, 0.1f, 5.0f);          // "Fuuu" da chama
    tom (b, 0, 0.4f, 60, 110, SENO, 0.3f, 0.05f, 4.0f, 0);  // Corpo grave subindo
    nota (b, 0.08f, 1.3f, 74, SINO, 0.3f, 0.002f, 2.5f, 0);
    nota (b, 0.2f, 1.3f, 81, SINO, 0.25f, 0.002f, 2.5f, 0);
    finalizar_efeito (b, "sons/checkpoint.wav", 0.45f, 0.75f);
}

int main (void) {
    srand (42); // Semente fixa: sempre gera os mesmos arquivos

    printf ("Gerando sons em 'sons/':\n");
    gerar_efeitos();
    gerar_musica_castelo();
    gerar_musica_menu();
    gerar_som_checkpoint();
    printf ("Pronto!\n");

    return 0;
}
