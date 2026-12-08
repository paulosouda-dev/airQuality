#include "registo.h"

#include <math.h>
#include <stdlib.h>


#define CO_LIMITE_ALERTA 4.0
#define CO_LIMITE_PERIGO 10.0

void colecao_iniciar(ColecaoAr *c) {
    c->dados = NULL;
    c->tamanho = 0;
    c->capacidade = 0;
}

int colecao_adicionar(ColecaoAr *c, const RegistoAr *r) {
    /* a IA avisou-me para fazer uma copia de *r logo no inicio
     * porque se r apontasse para dentro de c->dados o realloc podia
     * mover o array e r ficava a apontar para memoria invalida */
    RegistoAr copia = *r;
    RegistoAr *tmp;

    /* se o array estiver cheio, aumenta a capacidade */
    if (c->tamanho == c->capacidade) {
        if (c->capacidade == 0) {
            c->dados = malloc(CAPACIDADE_INICIAL * sizeof(RegistoAr));
            if (c->dados == NULL) {
                return -1;
            }
            c->capacidade = CAPACIDADE_INICIAL;
        } else {
            /* guardo num tmp antes de atribuir: se realloc falhar e devolver NULL
             * perdia o ponteiro original e nao conseguia libertar a memoria */
            tmp = realloc(c->dados, c->capacidade * 2 * sizeof(RegistoAr));
            if (tmp == NULL) {
                return -1;
            }
            c->dados = tmp;
            c->capacidade *= 2;
        }
    }
    c->dados[c->tamanho++] = copia;
    return 0;
}

void colecao_libertar(ColecaoAr *c) {
    free(c->dados);
    colecao_iniciar(c);
}

double registo_valor(const RegistoAr *r, Sensor s) {
    switch (s) {
    case SENSOR_CO:   return r->co;
    case SENSOR_NOX:  return r->nox;
    case SENSOR_TEMP: return r->temp;
    default:          return NAN;
    }
}

const char *sensor_nome(Sensor s) {
    switch (s) {
    case SENSOR_CO:   return "CO (mg/m3)";
    case SENSOR_NOX:  return "NOx (ppb)";
    case SENSOR_TEMP: return "Temperatura (C)";
    default:          return "?";
    }
}

EstadoAr classificar_estado(const RegistoAr *r) {
    if (isnan(r->co)) {
        return ESTADO_SEM_DADOS;
    }
    if (r->co >= CO_LIMITE_PERIGO) {
        return ESTADO_PERIGO;
    }
    if (r->co >= CO_LIMITE_ALERTA) {
        return ESTADO_ALERTA;
    }
    return ESTADO_SEGURO;
}

const char *estado_nome(EstadoAr e) {
    switch (e) {
    case ESTADO_SEGURO: return "SEGURO";
    case ESTADO_ALERTA: return "ALERTA";
    case ESTADO_PERIGO: return "PERIGO";
    default:            return "SEM DADOS";
    }
}
