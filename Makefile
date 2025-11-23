# ==========================================
# Makefile para Jogo com Allegro 5
# Especialista C
# ==========================================

# --- Definições de Compilador e Flags ---

# Compilador a ser utilizado
CC = gcc

# Flags de compilação:
# -Wall -Wextra: Ativa avisos (warnings) para ajudar a identificar erros.
# -g: Adiciona informações de debug (útil para usar com gdb/valgrind).
CFLAGS = -Wall -Wextra -g

# Flags do Linker (Bibliotecas):
# Aqui listamos os módulos do Allegro usados no seu init.c e outros arquivos.
# -lm: Linka a biblioteca matemática padrão (necessário para fabs, sin, cos, etc).
LDFLAGS = -lallegro -lallegro_image -lallegro_primitives -lallegro_font -lallegro_ttf -lm

# --- Arquivos do Projeto ---

# Nome do executável final
TARGET = jogo

# Lista de todos os arquivos fonte (.c)
# Se você criar novos arquivos, adicione-os aqui.
SRCS = main.c game_state.c init.c input.c update.c draw.c

# Gera a lista de objetos (.o) automaticamente baseada nos SRCS
OBJS = $(SRCS:.c=.o)

# --- Regras de Compilação ---

# Regra padrão (o que acontece quando você digita apenas 'make')
all: $(TARGET)

# Regra de Linkedição: Junta todos os .o para criar o executável
$(TARGET): $(OBJS)
	@echo "Linkando o executável: $(TARGET)"
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)
	@echo "Compilação concluída com sucesso!"

# Regra de Compilação: Transforma cada .c em um .o
# $< é o arquivo fonte, $@ é o arquivo objeto
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- Utilitários ---

# Limpa arquivos temporários e o executável
clean:
	@echo "Limpando arquivos objetos e executável..."
	rm -f $(OBJS) $(TARGET)
# No Windows (cmd), substitua a linha acima por: del *.o $(TARGET).exe

# Compila e executa o jogo imediatamente
run: all
	@echo "Executando o jogo..."
	./$(TARGET)

# Evita conflitos com arquivos que possam ter nomes 'all', 'clean' ou 'run'
.PHONY: all clean run