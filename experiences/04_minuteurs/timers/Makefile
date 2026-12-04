CONTIKI_PROJECT = t_etimer t_ctimer t_rtimer t_timer t_stimer
all: $(CONTIKI_PROJECT)

# Code commun aux cinq programmes
PROJECT_SOURCEFILES += mesure.c charge.c

MAKE_NET = MAKE_NET_NULLNET

TARGET ?= zoul

BOARD ?= firefly

# Charge du processeur (voir charge.h) :
#   CHARGE=0      sans charge (par defaut)
#   CHARGE=1      un processus de calcul occupe le processeur
#   ITERATIONS    taille d'un bloc de calcul (100000 par defaut)
# Changer un reglage => utiliser un autre BUILD_DIR, par exemple :
#   gmake CHARGE=1 BUILD_DIR=build/charge
CHARGE ?= 0
ITERATIONS ?= 100000
CFLAGS += -DCHARGE=$(CHARGE) -DITERATIONS=$(ITERATIONS)

CONTIKI ?= ../../../../..

include $(CONTIKI)/Makefile.include
