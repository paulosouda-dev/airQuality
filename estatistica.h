#ifndef ESTATISTICA_H
#define ESTATISTICA_H

#include <stddef.h>

#include "registo.h"


void ordenar_valores(double valores[], size_t n);

size_t estat_contar_validos(const RegistoAr *r, size_t n, Sensor s);
double estat_media(const RegistoAr *r, size_t n, Sensor s);
double estat_desvio_padrao(const RegistoAr *r, size_t n, Sensor s);
double estat_mediana(const RegistoAr *r, size_t n, Sensor s);
double estat_moda(const RegistoAr *r, size_t n, Sensor s, size_t *frequencia);
double estat_minimo(const RegistoAr *r, size_t n, Sensor s);
double estat_maximo(const RegistoAr *r, size_t n, Sensor s);

int estat_e_outlier(double valor, double media, double desvio);
size_t estat_contar_outliers(const RegistoAr *r, size_t n, Sensor s);

#endif
