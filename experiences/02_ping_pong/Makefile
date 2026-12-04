CONTIKI_PROJECT = ping pong
all: $(CONTIKI_PROJECT)

MAKE_NET = MAKE_NET_NULLNET
TARGET ?= cc2538dk

# Logs de la couche CSMA (diagnostic : envois, ACK, réémissions).
#   gmake TARGET=zoul BOARD=firefly CSMA_LOGS=1 BUILD_DIR=build/csma
# BUILD_DIR séparé : sinon les fichiers déjà compilés sans logs seraient réutilisés.
# Attention : sur la vraie carte, ces printf ralentissent un peu les échanges.
ifeq ($(CSMA_LOGS),1)
  CFLAGS += -DLOG_CONF_LEVEL_MAC=LOG_LEVEL_INFO
endif

CONTIKI ?= ../../../..
include $(CONTIKI)/Makefile.include
