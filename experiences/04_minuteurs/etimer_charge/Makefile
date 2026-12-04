CONTIKI_PROJECT = etimer_charge
all: $(CONTIKI_PROJECT)

MAKE_NET = MAKE_NET_NULLNET

TARGET ?= zoul

BOARD ?= firefly

# Taille d'un bloc de calcul (voir etimer_charge.c)
# Exemple : gmake ITERATIONS=50000 BUILD_DIR=build/i50000
ITERATIONS ?= 100000
CFLAGS += -DITERATIONS=$(ITERATIONS)

CONTIKI ?= ../../../../..

include $(CONTIKI)/Makefile.include
