# ==========================================
# Makefile para Jogo com Allegro 5 (via pkg-config)
# Especialista C
# ==========================================

# --- Definicoes de Compilador ---
CC = gcc

# --- Configuracao do Allegro via pkg-config ---
# Listamos todos os modulos necessarios.
# Adicionei 'allegro_image-5' e 'allegro_ttf-5' pois seu projeto usa imagens e fontes TTF.
ALLEGRO_PKGS = allegro-5 allegro_main-5 allegro_font-5 allegro_ttf-5 allegro_image-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5

# Captura as flags de compilacao (cabecalhos/includes)
ALLEGRO_CFLAGS := $(shell pkg-config $(ALLEGRO_PKGS) --cflags)

# Captura as bibliotecas para o linker
ALLEGRO_LIBS := $(shell pkg-config $(ALLEGRO_PKGS) --libs)

# --- Flags Finais ---

# CFLAGS: Avisos + Debug + Flags do Allegro
# -MMD -MP: gera arquivos .d para recompilar quando um .h mudar
CFLAGS = -Wall -Wextra -g -MMD -MP $(ALLEGRO_CFLAGS)

# LDFLAGS: Bibliotecas do Allegro + Biblioteca Matematica padrao (-lm)
LDFLAGS = $(ALLEGRO_LIBS) -lm

# --- Arquivos do Projeto ---

# Nome do executavel final
TARGET = jogo

# Pastas do codigo-fonte e dos arquivos intermediarios (.o/.d)
SRC_DIR = src
BUILD_DIR = build

# Lista de todos os arquivos fonte (.c)
SRCS = $(addprefix $(SRC_DIR)/, main.c game_state.c init.c input.c update.c draw.c audio.c fase.c)

# Gera a lista de objetos (.o) automaticamente baseada nos SRCS
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

# Gerador de sons (ferramenta separada, nao faz parte do jogo)
GERADOR_SONS = ferramentas/gerar_sons

# --- Regras de Compilacao ---

# Regra padrao
all: $(TARGET)

# Regra de Linkedicao
$(TARGET): $(OBJS)
	@echo "Linkando o executavel: $(TARGET)"
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)
	@echo "Compilacao concluida com sucesso!"

# Regra de Compilacao (Objeto)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# --- Utilitarios ---

clean:
	@echo "Limpando arquivos..."
	rm -rf $(BUILD_DIR) $(TARGET) $(TARGET).exe $(GERADOR_SONS) $(GERADOR_SONS).exe

run: all
	@echo "Executando..."
	./$(TARGET)

# Regera os arquivos .wav da pasta 'sons/' (so precisa rodar se mudar o gerador)
sons: $(GERADOR_SONS)
	mkdir -p sons
	./$(GERADOR_SONS)

$(GERADOR_SONS): ferramentas/gerar_sons.c
	$(CC) -Wall -Wextra -O2 -o $@ $< -lm

.PHONY: all clean run sons

-include $(DEPS)