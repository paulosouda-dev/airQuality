#include "persistencia.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "estatistica.h"


#define SEPARADOR ';'
#define VALOR_EM_FALTA -200.0
#define COL_DATA 0
#define COL_HORA 1
#define COL_CO 2
#define COL_NOX 7
#define COL_TEMP 12
#define MAX_CAMPOS 17
#define LINHA_MAX 512

/* divide a linha pelos separadores e guarda os ponteiros em campos[]
 * primeiro tentei usar strtok mas a IA explicou que strtok salta campos vazios
 * por exemplo ";;" e tratado como um so separador e perdia uma coluna inteira
 * com isso os indices COL_NOX e COL_TEMP ficavam todos errados */
static size_t dividir(char *linha, char sep, char *campos[], size_t max) {
    size_t n = 0;
    while (n < max) {
        campos[n++] = linha;
        linha = strchr(linha, sep);
        if (linha == NULL) {
            break;
        }
        *linha++ = '\0';
    }
    return n;
}

double ler_numero(char *texto) {
    char *fim;
    double v;

    /* o dataset usa virgula como separador decimal (formato europeu)
     * mas strtod so aceita ponto, a IA mostrou-me que a solucao e
     * substituir todas as virgulas por pontos antes de converter */
    for (char *p = texto; *p != '\0'; p++) {
        if (*p == ',') {
            *p = '.';
        }
    }
    /* a IA explicou porque usar strtod em vez de atof:
     * strtod guarda em "fim" onde parou de ler, se fim == texto nao leu nada
     * com atof nao da para saber se o texto era invalido ou era mesmo zero */
    v = strtod(texto, &fim);
    if (fim == texto || *fim != '\0' || v == VALOR_EM_FALTA) {
        return NAN;
    }
    return v;
}

int carregar_csv(const char *caminho, ColecaoAr *c, size_t *ignoradas) {
    char linha[LINHA_MAX];
    FILE *f = fopen(caminho, "r");

    *ignoradas = 0;
    if (f == NULL) {
        printf("Erro: nao foi possivel abrir o ficheiro %s\n", caminho);
        return -1;
    }

    /* Salta a linha de cabecalho. */
    if (fgets(linha, sizeof linha, f) == NULL) {
        fclose(f);
        return 0;
    }

    while (fgets(linha, sizeof linha, f) != NULL) {
        char *campos[MAX_CAMPOS];
        size_t nc;
        RegistoAr reg;

        linha[strcspn(linha, "\r\n")] = '\0';
        nc = dividir(linha, SEPARADOR, campos, MAX_CAMPOS);

        /* Linhas vazias (";;;;;" no fim do ficheiro) ou incompletas. */
        if (nc <= COL_TEMP || campos[COL_DATA][0] == '\0') {
            (*ignoradas)++;
            continue;
        }

        snprintf(reg.data, sizeof reg.data, "%s", campos[COL_DATA]);
        snprintf(reg.hora, sizeof reg.hora, "%s", campos[COL_HORA]);
        reg.co = ler_numero(campos[COL_CO]);
        reg.nox = ler_numero(campos[COL_NOX]);
        reg.temp = ler_numero(campos[COL_TEMP]);

        if (colecao_adicionar(c, &reg) != 0) {
            fclose(f);
            return -2;
        }
    }

    fclose(f);
    return 0;
}

void imprimir_estatisticas(FILE *out, const RegistoAr *r, size_t n) {
    size_t contagem[ESTADO_PERIGO + 1] = {0};

    fprintf(out, "%-16s %7s %9s %9s %9s %13s %9s %9s %8s\n",
            "Sensor", "Validos", "Media", "DesvPad", "Mediana",
            "Moda (freq)", "Minimo", "Maximo", "Outliers");
    for (int s = 0; s < NUM_SENSORES; s++) {
        size_t freq = 0;
        double moda = estat_moda(r, n, (Sensor)s, &freq);
        fprintf(out, "%-16s %7zu %9.2f %9.2f %9.2f %7.0f (%3zu) %9.2f %9.2f %8zu\n",
                sensor_nome((Sensor)s),
                estat_contar_validos(r, n, (Sensor)s),
                estat_media(r, n, (Sensor)s),
                estat_desvio_padrao(r, n, (Sensor)s),
                estat_mediana(r, n, (Sensor)s),
                moda, freq,
                estat_minimo(r, n, (Sensor)s),
                estat_maximo(r, n, (Sensor)s),
                estat_contar_outliers(r, n, (Sensor)s));
    }

    for (size_t i = 0; i < n; i++) {
        contagem[classificar_estado(&r[i])]++;
    }
    fprintf(out, "\nEstado por CO: SEGURO=%zu  ALERTA=%zu  PERIGO=%zu  SEM DADOS=%zu\n",
            contagem[ESTADO_SEGURO], contagem[ESTADO_ALERTA],
            contagem[ESTADO_PERIGO], contagem[ESTADO_SEM_DADOS]);
}

size_t listar_outliers(FILE *out, const RegistoAr *r, size_t n, Sensor s) {
    double media = estat_media(r, n, s);
    double desvio = estat_desvio_padrao(r, n, s);
    size_t k = 0;

    fprintf(out, "Anomalias de %s (fora de [%.2f, %.2f] = media +/- 2 desvios):\n",
            sensor_nome(s), media - 2 * desvio, media + 2 * desvio);
    for (size_t i = 0; i < n; i++) {
        double v = registo_valor(&r[i], s);
        if (estat_e_outlier(v, media, desvio)) {
            fprintf(out, "  %s %s  %9.2f  [%s]\n", r[i].data, r[i].hora, v,
                    estado_nome(classificar_estado(&r[i])));
            k++;
        }
    }
    fprintf(out, "Total: %zu anomalia(s)\n", k);
    return k;
}

/* escreve o numero com virgula decimal para compatibilidade com Excel PT */
void escrever_decimal(FILE *f, double v) {
    char buf[32];
    snprintf(buf, sizeof buf, "%.2f", v);
    for (char *p = buf; *p != '\0'; p++) {
        if (*p == '.') {
            *p = ',';
        }
    }
    fputs(buf, f);
}

int exportar_relatorio(const char *caminho, const RegistoAr *r, size_t n) {
    FILE *f = fopen(caminho, "w");

    if (f == NULL) {
        printf("Erro: nao foi possivel criar o ficheiro %s\n", caminho);
        return -1;
    }

    fprintf(f, "Data;Hora;Sensor;Valor;Limite_Inferior;Limite_Superior;Estado_CO\n");
    for (int s = 0; s < NUM_SENSORES; s++) {
        double media = estat_media(r, n, (Sensor)s);
        double desvio = estat_desvio_padrao(r, n, (Sensor)s);
        for (size_t i = 0; i < n; i++) {
            double v = registo_valor(&r[i], (Sensor)s);
            if (!estat_e_outlier(v, media, desvio)) {
                continue;
            }
            fprintf(f, "%s;%s;%s;", r[i].data, r[i].hora, sensor_nome((Sensor)s));
            escrever_decimal(f, v);
            fputc(SEPARADOR, f);
            escrever_decimal(f, media - 2 * desvio);
            fputc(SEPARADOR, f);
            escrever_decimal(f, media + 2 * desvio);
            fprintf(f, ";%s\n", estado_nome(classificar_estado(&r[i])));
        }
    }

    fclose(f);
    return 0;
}
