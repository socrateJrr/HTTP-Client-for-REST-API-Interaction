# Python + Flask makefile with C client compilation

VENV = .venv
VENV_PYTHON3 = $(VENV)/bin/python3

CC = gcc
CFLAGS = -Wall -Wextra -g
CLIENT_SRC = client.c utils.c requests.c parson.c
CLIENT_OBJ = $(CLIENT_SRC:.c=.o)
CLIENT_TARGET = client

ADMIN ?= test:testpass
PROGRAM ?= ./$(CLIENT_TARGET)
A ?= --debug --admin "$(ADMIN)"

.PHONY: all venv deps client run clean

all: venv deps client

venv: $(VENV_PYTHON3)
$(VENV_PYTHON3):
	python3 -m venv "$(VENV)"

deps: venv
	$(VENV_PYTHON3) -m pip install -r requirements.txt

client: $(CLIENT_TARGET)

$(CLIENT_TARGET): $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: client
	$(VENV_PYTHON3) checker.py $(PROGRAM) $(A)

clean:
	rm -rf $(VENV)
	rm -f $(CLIENT_OBJ) $(CLIENT_TARGET)