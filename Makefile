# Python + Flask makefile

VENV = .venv
VENV_PYTHON3 = $(VENV)/bin/python3

ADMIN ?= razvan.bobes:cf7c706d4121
PROGRAM ?= ./client

all: venv deps

venv: $(VENV_PYTHON3)
$(VENV_PYTHON3):
	python3 -m venv "$(VENV)"

deps: venv
	$(VENV_PYTHON3) -m pip install -r requirements.txt

A ?= --debug --admin "$(ADMIN)"
run:
	$(VENV_PYTHON3) checker.py $(PROGRAM) $(A)

client: client.c requests.c helpers.c buffer.c parson.c
	gcc -o client client.c requests.c helpers.c buffer.c parson.c -Iparson -lpthread -lm

clean:
	rm -f *.o client

cleanup:
	$(VENV_PYTHON3) checker.py $(PROGRAM) --script CLEANUP $(A)
