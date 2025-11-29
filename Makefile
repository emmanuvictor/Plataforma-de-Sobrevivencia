# ==========================================
# Makefile para Jogo com Allegro 5 (via pkg-config)
# Especialista C
# ==========================================

# --- Definições de Compilador ---
CC = gcc

# --- Configuração do Allegro via pkg-config ---
# Listamos todos os módulos necessários.
# Adicionei 'allegro_image-5' e 'allegro_ttf-5' pois seu projeto usa imagens e fontes TTF.
ALLEGRO_PKGS = allegro-5 allegro_main-5 allegro_font-5 allegro_ttf-5 allegro_image-5 allegro_primitives-5

# Captura as flags de compilação (cabeçalhos/includes)
ALLEGRO_CFLAGS := $(shell pkg-config $(ALLEGRO_PKGS) --cflags)

# Captura as bibliotecas para o linker
ALLEGRO_LIBS := $(shell pkg-config $(ALLEGRO_PKGS) --libs)

# --- Flags Finais ---

# CFLAGS: Avisos + Debug + Flags do Allegro
CFLAGS = -Wall -Wextra -g $(ALLEGRO_CFLAGS)

# LDFLAGS: Bibliotecas do Allegro + Biblioteca Matemática padrão (-lm)
LDFLAGS = $(ALLEGRO_LIBS) -lm

# --- Arquivos do Projeto ---

# Nome do executável final
TARGET = jogo

# Lista de todos os arquivos fonte (.c)
SRCS = main.c game_state.c init.c input.c update.c draw.c

# Gera a lista de objetos (.o) automaticamente baseada nos SRCS
OBJS = $(SRCS:.c=.o)

# --- Regras de Compilação ---

# Regra padrão
all: $(TARGET)

# Regra de Linkedição
$(TARGET): $(OBJS)
	@echo "Linkando o executável: $(TARGET)"
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)
	@echo "Compilação concluída com sucesso!"

# Regra de Compilação (Objeto)
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- Utilitários ---

clean:
	@echo "Limpando arquivos..."
	rm -f $(OBJS) $(TARGET)

run: all
	@echo "Executando..."
	./$(TARGET)

.PHONY: all clean run