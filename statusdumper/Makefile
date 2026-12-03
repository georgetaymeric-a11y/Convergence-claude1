EXEC = statusdumper

COMMON_DIR = ../common
SPEC_DIR = ../specific
OBJ_DIR = obj

SRC_COMMON = $(wildcard $(COMMON_DIR)/*.c)
SRC_SPEC = $(wildcard $(SPEC_DIR)/*.c)
SRC = $(wildcard *.c)

OBJS_COMMON = $(SRC_COMMON:$(COMMON_DIR)/%.c=$(COMMON_DIR)/$(OBJ_DIR)/%.o)
OBJS_SPEC = $(SRC_SPEC:$(SPEC_DIR)/%.c=$(SPEC_DIR)/$(OBJ_DIR)/%.o)
OBJS = $(SRC:%.c=$(OBJ_DIR)/%.o)

CFLAGS = -g -O0 -std=c99 -pthread -Wall -Werror -fno-strict-aliasing
#CFLAGS = -O3 -std=c99 -pthread -Wall -Werror -fno-strict-aliasing
LDFLAGS = -lm

IGNORE := $(shell mkdir -p $(CURDIR)/$(COMMON_DIR)/$(OBJ_DIR))
IGNORE := $(shell mkdir -p $(CURDIR)/$(SPEC_DIR)/$(OBJ_DIR))
IGNORE := $(shell mkdir -p $(CURDIR)/$(OBJ_DIR))

all: $(EXEC)

$(COMMON_DIR)/$(OBJ_DIR)/%.o : $(COMMON_DIR)/%.c
	$(CC) $(CFLAGS) -o $@ -c $<

$(SPEC_DIR)/$(OBJ_DIR)/%.o : $(SPEC_DIR)/%.c
	$(CC) $(CFLAGS) -o $@ -c $<

obj/%.o : %.c
	$(CC) $(CFLAGS) -o $@ -c $<

$(EXEC): $(OBJS_COMMON) $(OBJS_SPEC) $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -rf $(COMMON_DIR)/$(OBJ_DIR)/*
	rm -rf $(SPEC_DIR)/$(OBJ_DIR)/*
	rm -rf $(OBJ_DIR)/*
