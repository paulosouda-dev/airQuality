#include "estatistica.h"

#include <math.h>
#include <stdlib.h>

/* ordena o array com bubble sort
 * tive duvida porque o n e size_t (sem sinal) e fiz (int)n para poder
 * fazer n - 1 sem problemas, a IA explicou que size_t nao tem sinal
 * entao se n fosse 0 e fizesse n - 1 dava um numero enorme em vez de -1 */
void ordenar_valores(double valores[], size_t n) {
    int i, j;
    double temp;
    for (i = 0; i < (int)n - 1; i++) {
        for (j = 0; j < (int)n - i - 1; j++) {
            if (valores[j] > valores[j + 1]) {
                temp = valores[j];
                valores[j] = valores[j + 1];
                valores[j + 1] = temp;
            }
        }
    }
}


/* copia os valores do sensor para um array auxiliar e ordena-o
 * perguntei a IA porque o malloc e (n > 0 ? n : 1) e nao so n:
 * malloc(0) pode devolver NULL em alguns sistemas e isso ia partir o codigo */
size_t extrair_ordenados(const RegistoAr *r, size_t n, Sensor s, double **saida) {
    double *v = malloc((n > 0 ? n : 1) * sizeof(double));
    size_t k = 0;

    *saida = v;
    if (v == NULL) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        double x = registo_valor(&r[i], s);
        if (!isnan(x)) {
            v[k++] = x;
        }
    }
    ordenar_valores(v, k);
    return k;
}

size_t estat_contar_validos(const RegistoAr *r, size_t n, Sensor s) {
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        if (!isnan(registo_valor(&r[i], s))) {
            k++;
        }
    }
    return k;
}

double estat_media(const RegistoAr *r, size_t n, Sensor s) {
    double soma = 0.0;
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        double x = registo_valor(&r[i], s);
        if (!isnan(x)) {
            soma += x;
            k++;
        }
    }
    if (k == 0) {
        return NAN;
    }
    return soma / (double)k;
}

/* calcula o desvio padrao: sqrt( soma((x - media)^2) / N )
 * a formula tirei da wikipedia mas nao percebi bem a diferenca entre
 * dividir por N e por N-1, perguntei a IA:
 * - dividir por N e o desvio populacional (usamos aqui, temos todos os dados)
 * - dividir por N-1 e o desvio amostral, usado quando so tens uma amostra */
double estat_desvio_padrao(const RegistoAr *r, size_t n, Sensor s) {
    double media = estat_media(r, n, s);
    double soma = 0.0;
    size_t k = 0;

    if (isnan(media)) {
        return NAN;
    }
    for (size_t i = 0; i < n; i++) {
        double x = registo_valor(&r[i], s);
        if (!isnan(x)) {
            soma += pow(x - media, 2);
            k++;
        }
    }
    return sqrt(soma / (double)k);
}

double estat_mediana(const RegistoAr *r, size_t n, Sensor s) {
    double *v;
    size_t k = extrair_ordenados(r, n, s, &v);
    double mediana = NAN;

    if (k > 0) {
        /* a IA ajudou-me aqui: a mediana tem dois casos
         * se o numero de elementos e impar -> pega o do meio
         * se for par -> faz a media dos dois elementos do meio
         * ex: {1,2,3,4} -> (2+3)/2 = 2.5 */
        if (k % 2 == 1) {
            mediana = v[k / 2];
        } else {
            mediana = (v[k / 2 - 1] + v[k / 2]) / 2.0;
        }
    }
    free(v);
    return mediana;
}


/* para calcular a moda precisava do valor que aparece mais vezes
 * a IA sugeriu ordenar o array primeiro - assim os valores iguais ficam juntos
 * e so preciso de contar sequencias seguidas em vez de comparar tudo com tudo */
double estat_moda(const RegistoAr *r, size_t n, Sensor s, size_t *frequencia) {
    double *v;
    size_t k = extrair_ordenados(r, n, s, &v);
    double moda = NAN;
    size_t melhor = 0;
    size_t i = 0;

    while (i < k) {
        long atual = lround(v[i]);
        size_t j = i;
        /* conta quantos seguidos tem o mesmo valor arredondado */
        while (j < k && lround(v[j]) == atual) {
            j++;
        }
        if (j - i > melhor) {
            melhor = j - i;
            moda = (double)atual;
        }
        i = j;
    }
    free(v);
    if (frequencia != NULL) {
        *frequencia = melhor;
    }
    return moda;
}


/* a IA explicou que fmin e fmax ignoram NAN automaticamente
 * ou seja fmin(NAN, 5.0) devolve 5.0, o que e perfeito para iniciar com NAN
 * e ir atualizando sem ter que verificar manualmente se o valor e valido */
double estat_minimo(const RegistoAr *r, size_t n, Sensor s) {
    double m = NAN;
    for (size_t i = 0; i < n; i++) {
        m = fmin(m, registo_valor(&r[i], s));
    }
    return m;
}

double estat_maximo(const RegistoAr *r, size_t n, Sensor s) {
    double m = NAN;
    for (size_t i = 0; i < n; i++) {
        m = fmax(m, registo_valor(&r[i], s));
    }
    return m;
}

/* verifica se o valor esta fora do intervalo media +/- 2 desvios
 * escolhi 2 desvios depois de pesquisar e perguntar a IA:
 * com 2 desvios ficam fora so os 5% mais extremos dos dados
 * com 3 desvios so ficavam fora 0.3% o que era muito restritivo para anomalias */
int estat_e_outlier(double valor, double media, double desvio) {
    if (isnan(valor)) {
        return 0;
    }
    return valor > media + 2 * desvio || valor < media - 2 * desvio;
}

size_t estat_contar_outliers(const RegistoAr *r, size_t n, Sensor s) {
    double media = estat_media(r, n, s);
    double desvio = estat_desvio_padrao(r, n, s);
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        if (estat_e_outlier(registo_valor(&r[i], s), media, desvio)) {
            k++;
        }
    }
    return k;
}
