# Makefile do Card Markets
#
#   make          compila a versão de terminal (executável card_markets)
#   make run      compila e abre a versão de terminal
#   make gui      compila a versão com janela (precisa da raylib 5.5)
#   make test     compila e roda todos os testes de tests/
#   make campeonato  compara os níveis dos bots em milhares de partidas
#   make windows  gera o CardMarkets.exe a partir do Linux (MinGW + raylib para Windows)
#   make clean    apaga os arquivos gerados

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -g -Iinclude

# Módulos do jogo (sem interface, para os testes e as duas interfaces reaproveitarem)
MODULOS = src/baralho.c src/mesa.c src/contrato.c src/jogador.c \
          src/mercado.c src/partida.c src/historico.c src/bot.c src/replay.c \
          src/ordenacao.c src/sessao.c src/salvamento.c

TESTES  = teste_baralho teste_mesa teste_contrato teste_jogador \
          teste_mercado teste_partida teste_historico teste_bot teste_replay teste_salvamento

# ---------- interface gráfica (raylib) ----------
# Se a raylib não estiver instalada no sistema, aponte para a pasta que tem
# raylib.h e libraylib.a:  make gui RAYLIB_DIR=/caminho/para/raylib/src
RAYLIB_DIR ?=
ifneq ($(RAYLIB_DIR),)
  RAYLIB_FLAGS = -I$(RAYLIB_DIR) -L$(RAYLIB_DIR)
endif

ifeq ($(OS),Windows_NT)
  GUI_BIN  = CardMarkets.exe
  GUI_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows
else ifeq ($(shell uname -s),Darwin)
  GUI_BIN  = card_markets_gui
  GUI_LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
  GUI_BIN  = card_markets_gui
  GUI_LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

# Compilação cruzada para Windows (a partir do Linux)
MINGW          = x86_64-w64-mingw32
RAYLIB_WIN_DIR ?= ../vendor/raylib-windows

.PHONY: all run gui test campeonato windows clean

all: card_markets

card_markets: $(MODULOS) src/main.c include/*.h
	$(CC) $(CFLAGS) -o $@ $(MODULOS) src/main.c

run: card_markets
	./card_markets

gui: $(MODULOS) src/gui.c src/gui_fontes.h include/*.h
	$(CC) $(CFLAGS) $(RAYLIB_FLAGS) -o $(GUI_BIN) $(MODULOS) src/gui.c $(GUI_LIBS)

windows: $(MODULOS) src/gui.c src/gui_fontes.h include/*.h assets/icone.ico
	@mkdir -p build
	$(MINGW)-windres assets/icone.rc -O coff -o build/icone.o
	$(MINGW)-gcc -std=c99 -Wall -Wextra -O2 -Iinclude -I$(RAYLIB_WIN_DIR) \
	    -o build/CardMarkets.exe $(MODULOS) src/gui.c build/icone.o \
	    -L$(RAYLIB_WIN_DIR) -lraylib -lopengl32 -lgdi32 -lwinmm -static -mwindows
	@echo "Gerado: build/CardMarkets.exe"

# Cada teste é um programa separado: tests/teste_x.c + os módulos.
build/%: tests/%.c $(MODULOS) include/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< $(MODULOS)

test: $(addprefix build/,$(TESTES))
	@for t in $(TESTES); do ./build/$$t || exit 1; done
	@echo "Todos os testes passaram."

campeonato: $(MODULOS) tests/campeonato.c include/*.h
	@mkdir -p build
	$(CC) -std=c99 -Wall -Wextra -O2 -Iinclude -o build/campeonato tests/campeonato.c $(MODULOS)
	./build/campeonato

clean:
	rm -rf build card_markets card_markets.exe card_markets_gui CardMarkets.exe cardmarkets_salvo.txt
