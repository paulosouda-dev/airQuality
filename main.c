#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "estatistica.h"
#include "persistencia.h"
#include "registo.h"

/* Interface: menu interativo. */

#define FICHEIRO_DATASET "AirQualityUCI.csv"
#define FICHEIRO_RELATORIO "relatorio_anomalias.csv"
#define ENTRADA_MAX 256

/* le uma linha do teclado e remove o newline */
static int ler_linha(const char *pergunta, char *buf, size_t tam) {
    printf("%s", pergunta);
    fflush(stdout);
    if (fgets(buf, (int)tam, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    if (strchr(buf, '\n') == NULL) { /* linha maior que o buffer: descarta o resto */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int ler_inteiro(const char *pergunta) {
    char buf[ENTRADA_MAX];
    char *fim;
    long v;

    if (!ler_linha(pergunta, buf, sizeof buf)) {
        return 0; /* EOF = sair */
    }
    v = strtol(buf, &fim, 10);
    if (fim == buf || *fim != '\0') {
        return -1;
    }
    return (int)v;
}

/* le um numero do utilizador, Enter vazio = NAN (valor em falta)
 * a IA avisou-me que nao posso comparar NAN com == porque NAN != NAN em C
 * por isso uso isnan() que e a funcao certa para verificar se um valor e NAN */
static double ler_valor(const char *pergunta) {
    char buf[ENTRADA_MAX];
    for (;;) {
        double v;
        if (!ler_linha(pergunta, buf, sizeof buf) || buf[0] == '\0') {
            return NAN;
        }
        v = ler_numero(buf);
        if (!isnan(v)) {
            return v;
        }
        printf("Valor invalido. Tente novamente.\n");
    }
}

static int escolher_sensor(void) {
    printf("Sensor: 1. CO   2. NOx   3. Temperatura\n");
    int op = ler_inteiro("Escolha o sensor: ");
    if (op < 1 || op > NUM_SENSORES) {
        printf("Sensor invalido.\n");
        return -1;
    }
    return op - 1;
}

static int tem_dados(const ColecaoAr *c) {
    if (c->tamanho == 0) {
        printf("Sem dados. Carregue primeiro o dataset (opcao 1).\n");
        return 0;
    }
    return 1;
}

static void opcao_carregar(ColecaoAr *c) {
    char caminho[ENTRADA_MAX];
    ColecaoAr nova;
    size_t ignoradas;
    int rc;

    ler_linha("Caminho do ficheiro [" FICHEIRO_DATASET "]: ", caminho, sizeof caminho);
    if (caminho[0] == '\0') {
        strcpy(caminho, FICHEIRO_DATASET);
    }

    colecao_iniciar(&nova);
    rc = carregar_csv(caminho, &nova, &ignoradas);
    if (rc != 0) {
        if (rc == -2) {
            printf("Erro: memoria insuficiente.\n");
        }
        colecao_libertar(&nova);
        return;
    }
    colecao_libertar(c);
    *c = nova;
    printf("Carregados %zu registos (%zu linhas vazias/invalidas ignoradas).\n",
           c->tamanho, ignoradas);
}

static void opcao_adicionar(ColecaoAr *c) {
    RegistoAr r;
    char buf[ENTRADA_MAX];
    int d, m, a, hh, mm, ss;

    for (;;) {
        if (!ler_linha("Data (dd/mm/aaaa): ", buf, sizeof buf)) {
            return;
        }
        if (sscanf(buf, "%2d/%2d/%4d", &d, &m, &a) == 3 &&
            d >= 1 && d <= 31 && m >= 1 && m <= 12) {
            break;
        }
        printf("Data invalida.\n");
    }
    snprintf(r.data, sizeof r.data, "%02d/%02d/%04d", d, m, a);

    for (;;) {
        if (!ler_linha("Hora (hh.mm.ss): ", buf, sizeof buf)) {
            return;
        }
        if (sscanf(buf, "%2d.%2d.%2d", &hh, &mm, &ss) == 3 &&
            hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59 && ss >= 0 && ss <= 59) {
            break;
        }
        printf("Hora invalida.\n");
    }
    snprintf(r.hora, sizeof r.hora, "%02d.%02d.%02d", hh, mm, ss);

    printf("(Enter vazio = valor em falta)\n");
    r.co = ler_valor("CO (mg/m3): ");
    r.nox = ler_valor("NOx (ppb): ");
    r.temp = ler_valor("Temperatura (C): ");

    if (colecao_adicionar(c, &r) != 0) {
        printf("Erro: memoria insuficiente.\n");
        return;
    }
    printf("Leitura adicionada. Estado: %s\n", estado_nome(classificar_estado(&r)));
}

int main(void) {
    ColecaoAr colecao;
    int opcao;

    colecao_iniciar(&colecao);

    do {
        printf("\n==============================================================\n");
        printf("   ANALISE DE DADOS DE QUALIDADE DO AR (Registos: %zu / Cap: %zu)\n",
               colecao.tamanho, colecao.capacidade);
        printf("==============================================================\n");
        printf("1. Carregar dataset do ficheiro CSV\n");
        printf("2. Mostrar estatisticas gerais (Media, Mediana, Moda, Desvio Padrao)\n");
        printf("3. Detetar e listar anomalias (Outliers)\n");
        printf("4. Exportar relatorio de anomalias para um novo ficheiro\n");
        printf("5. Adicionar nova leitura de dados\n");
        printf("0. Sair\n");
        printf("--------------------------------------------------------------\n");
        opcao = ler_inteiro("Escolha uma opcao: ");

        switch (opcao) {
        case 1:
            opcao_carregar(&colecao);
            break;
        case 2:
            if (tem_dados(&colecao)) {
                imprimir_estatisticas(stdout, colecao.dados, colecao.tamanho);
            }
            break;
        case 3:
            if (tem_dados(&colecao)) {
                int s = escolher_sensor();
                if (s >= 0) {
                    listar_outliers(stdout, colecao.dados, colecao.tamanho, (Sensor)s);
                }
            }
            break;
        case 4:
            if (tem_dados(&colecao) &&
                exportar_relatorio(FICHEIRO_RELATORIO, colecao.dados, colecao.tamanho) == 0) {
                printf("Relatorio guardado em '%s'.\n", FICHEIRO_RELATORIO);
            }
            break;
        case 5:
            opcao_adicionar(&colecao);
            break;
        case 0:
            printf("A sair...\n");
            break;
        default:
            printf("Opcao invalida.\n");
        }
    } while (opcao != 0);

    colecao_libertar(&colecao);
    return 0;
}
