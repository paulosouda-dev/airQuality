CC ?= gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic
SRC = registo.c estatistica.c persistencia.c

gestor_ar: main.c $(SRC) *.h
	$(CC) $(CFLAGS) main.c $(SRC) -o $@ -lm

test: teste.c $(SRC) *.h
	$(CC) $(CFLAGS) teste.c $(SRC) -o teste -lm && ./teste

clean:
	rm -f gestor_ar teste relatorio_anomalias.csv

.PHONY: test clean
