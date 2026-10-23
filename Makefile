# Makefile do Card Markets
#
#   make        compila o jogo (gera o executável card_markets)
#   make run    compila e abre o jogo
#   make test   compila e roda todos os testes de tests/
#   make clean  apaga os arquivos gerados

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -g -Iinclude

# Módulos do jogo (tudo menos o main.c, para os testes poderem reaproveitar)
MODULOS = src/baralho.c src/mesa.c src/contrato.c src/jogador.c \
          src/mercado.c src/partida.c

TESTES  = teste_baralho teste_mesa teste_contrato teste_jogador \
          teste_mercado teste_partida

.PHONY: all run test clean

all: card_markets

card_markets: $(MODULOS) src/main.c include/*.h
	$(CC) $(CFLAGS) -o $@ $(MODULOS) src/main.c

run: card_markets
	./card_markets

# Cada teste é um programa separado: tests/teste_x.c + os módulos.
build/%: tests/%.c $(MODULOS) include/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< $(MODULOS)

test: $(addprefix build/,$(TESTES))
	@for t in $(TESTES); do ./build/$$t || exit 1; done
	@echo "Todos os testes passaram."

clean:
	rm -rf build card_markets card_markets.exe
