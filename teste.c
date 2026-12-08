/* Auto-verificacao: make test */
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "estatistica.h"
#include "persistencia.h"
#include "registo.h"

static int perto(double a, double b) { return fabs(a - b) < 1e-6; }

int main(void) {
    /* CO validos: 1 1 2 2 2 2 3 3 50 (+1 em falta) */
    double co[] = {1, 2, 3, 2, NAN, 1, 2, 50, 3, 2};
    size_t n = sizeof co / sizeof co[0], freq;
    ColecaoAr c;
    colecao_iniciar(&c);
    for (size_t i = 0; i < n; i++) {
        RegistoAr r = {"01/01/2004", "00.00.00", co[i], NAN, 20.0};
        assert(colecao_adicionar(&c, &r) == 0);
    }

    assert(estat_contar_validos(c.dados, n, SENSOR_CO) == 9);
    assert(perto(estat_media(c.dados, n, SENSOR_CO), 66.0 / 9));
    assert(perto(estat_desvio_padrao(c.dados, n, SENSOR_CO), sqrt(228.0)));
    assert(perto(estat_mediana(c.dados, n, SENSOR_CO), 2));
    assert(perto(estat_moda(c.dados, n, SENSOR_CO, &freq), 2) && freq == 4);
    assert(perto(estat_minimo(c.dados, n, SENSOR_CO), 1));
    assert(perto(estat_maximo(c.dados, n, SENSOR_CO), 50));
    assert(estat_contar_outliers(c.dados, n, SENSOR_CO) == 1);
    assert(isnan(estat_media(c.dados, n, SENSOR_NOX))); /* sensor sem dados */
    assert(perto(estat_mediana(c.dados, 2, SENSOR_CO), 1.5)); /* n par */
    assert(estat_contar_outliers(c.dados, n, SENSOR_TEMP) == 0); /* desvio 0 */

    /* Crescimento: 50 -> 100 -> 200 via realloc */
    assert(c.capacidade == 50);
    for (int i = 0; i < 120; i++) {
        assert(colecao_adicionar(&c, &c.dados[0]) == 0);
    }
    assert(c.tamanho == 130 && c.capacidade == 200);
    colecao_libertar(&c);
    assert(c.dados == NULL && c.capacidade == 0);

    RegistoAr e = {"", "", 12.0, NAN, NAN};
    assert(classificar_estado(&e) == ESTADO_PERIGO);
    e.co = NAN;
    assert(classificar_estado(&e) == ESTADO_SEM_DADOS);

    char t1[] = "2,6", t2[] = "-200", t3[] = "", t4[] = "abc";
    assert(perto(ler_numero(t1), 2.6));
    assert(isnan(ler_numero(t2)) && isnan(ler_numero(t3)) && isnan(ler_numero(t4)));

    ordenar_valores(NULL, 0); /* n == 0 nao pode rebentar */

    printf("Todos os testes passaram.\n");
    return 0;
}
