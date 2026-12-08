#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include <stdio.h>

#include "registo.h"


int carregar_csv(const char *caminho, ColecaoAr *c, size_t *ignoradas);


double ler_numero(char *texto);

void imprimir_estatisticas(FILE *out, const RegistoAr *r, size_t n);
size_t listar_outliers(FILE *out, const RegistoAr *r, size_t n, Sensor s);


int exportar_relatorio(const char *caminho, const RegistoAr *r, size_t n);

#endif
