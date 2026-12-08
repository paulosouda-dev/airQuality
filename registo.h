#ifndef REGISTO_H
#define REGISTO_H

#include <stddef.h>



#define DATA_MAX 11            /* "dd/mm/aaaa" (10) + '\0' */
#define HORA_MAX 9             /* "hh.mm.ss"   (8)  + '\0' */
#define CAPACIDADE_INICIAL 50

typedef struct {
    char data[DATA_MAX];
    char hora[HORA_MAX];
    double co;    /* CO(GT)  em mg/m3; NAN quando o sensor falhou (-200 no CSV) */
    double nox;   /* NOx(GT) em ppb */
    double temp;  /* T       em graus C */
} RegistoAr;

typedef struct {
    RegistoAr *dados;
    size_t tamanho;
    size_t capacidade;
} ColecaoAr;

typedef enum {
    ESTADO_SEM_DADOS,
    ESTADO_SEGURO,
    ESTADO_ALERTA,
    ESTADO_PERIGO
} EstadoAr;

typedef enum {
    SENSOR_CO,
    SENSOR_NOX,
    SENSOR_TEMP,
    NUM_SENSORES
} Sensor;

void colecao_iniciar(ColecaoAr *c);
int colecao_adicionar(ColecaoAr *c, const RegistoAr *r); /* 0 = ok, -1 = sem memoria */
void colecao_libertar(ColecaoAr *c);

double registo_valor(const RegistoAr *r, Sensor s);
const char *sensor_nome(Sensor s);
EstadoAr classificar_estado(const RegistoAr *r);
const char *estado_nome(EstadoAr e);

#endif
