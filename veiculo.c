#include "veiculo.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int copiar_horario_local(time_t instante, struct tm *horario)
{
    struct tm *resultado;

    if (horario == NULL) {
        return 0;
    }
    resultado = localtime(&instante);
    if (resultado == NULL) {
        return 0;
    }
    *horario = *resultado;
    return 1;
}

int veiculo_hora_atual(time_t *instante, int *minutos)
{
    time_t agora;
    struct tm horario;

    if (instante == NULL || minutos == NULL) {
        return 0;
    }

    agora = time(NULL);
    if (!copiar_horario_local(agora, &horario)) {
        return 0;
    }

    *instante = agora;
    *minutos = horario.tm_hour * 60 + horario.tm_min;
    return 1;
}

void veiculo_formatar_hora(int minutos, char *destino, int tamanho)
{
    if (destino == NULL || tamanho <= 0) {
        return;
    }
    if (minutos < 0 || minutos >= 24 * 60) {
        snprintf(destino, (size_t)tamanho, "--:--");
        return;
    }
    snprintf(destino, (size_t)tamanho, "%02d:%02d",
             minutos / 60, minutos % 60);
}

void veiculo_formatar_data(time_t instante, char *destino, int tamanho)
{
    struct tm horario;

    if (destino == NULL || tamanho <= 0) {
        return;
    }
    if (instante == (time_t)0 ||
        !copiar_horario_local(instante, &horario)) {
        snprintf(destino, (size_t)tamanho, "data desconhecida");
        return;
    }
    snprintf(destino, (size_t)tamanho, "%02d/%02d/%04d",
             horario.tm_mday, horario.tm_mon + 1, horario.tm_year + 1900);
}

int veiculo_mesmo_dia(time_t primeiro, time_t segundo)
{
    struct tm data_primeira;
    struct tm data_segunda;

    if (primeiro == (time_t)0 || segundo == (time_t)0 ||
        !copiar_horario_local(primeiro, &data_primeira) ||
        !copiar_horario_local(segundo, &data_segunda)) {
        return 0;
    }
    return data_primeira.tm_year == data_segunda.tm_year &&
           data_primeira.tm_yday == data_segunda.tm_yday;
}

int veiculo_timestamp_legado(int minutos, time_t *instante)
{
    time_t agora;
    struct tm horario;
    time_t convertido;

    if (instante == NULL || minutos < 0 || minutos >= 24 * 60) {
        return 0;
    }
    agora = time(NULL);
    if (!copiar_horario_local(agora, &horario)) {
        return 0;
    }
    horario.tm_hour = minutos / 60;
    horario.tm_min = minutos % 60;
    horario.tm_sec = 0;
    horario.tm_isdst = -1;
    convertido = mktime(&horario);
    if (convertido == (time_t)-1) {
        return 0;
    }
    if (difftime(convertido, agora) > 0.0) {
        convertido -= (time_t)(24 * 60 * 60);
    }
    *instante = convertido;
    return 1;
}

int veiculo_calcular_permanencia(time_t entrada, time_t saida,
                                 int *minutos, int *horas)
{
    double segundos;
    int total_horas;

    if (minutos == NULL || horas == NULL) {
        return 0;
    }
    segundos = difftime(saida, entrada);
    if (!isfinite(segundos) || segundos < 0.0 ||
        segundos > (double)INT_MAX * 60.0) {
        return 0;
    }
    *minutos = (int)(segundos / 60.0);
    total_horas = (int)(segundos / 3600.0);
    if (segundos - (double)total_horas * 3600.0 > 0.0) {
        total_horas++;
    }
    if (total_horas < 1) {
        total_horas = 1;
    }
    *horas = total_horas;
    return 1;
}

static int letra_placa(char caractere)
{
    return (caractere >= 'A' && caractere <= 'Z') ||
           (caractere >= 'a' && caractere <= 'z');
}

static int digito_placa(char caractere)
{
    return caractere >= '0' && caractere <= '9';
}

int veiculo_placa_valida(const char *placa)
{
    size_t tamanho;

    if (placa == NULL) {
        return 0;
    }
    tamanho = strlen(placa);
    if (tamanho != 7 && tamanho != 8) {
        return 0;
    }
    if (!letra_placa(placa[0]) || !letra_placa(placa[1]) ||
        !letra_placa(placa[2])) {
        return 0;
    }
    if (tamanho == 8) {
        if (placa[3] != '-') {
            return 0;
        }
        return digito_placa(placa[4]) &&
               digito_placa(placa[5]) &&
               digito_placa(placa[6]) &&
               digito_placa(placa[7]);
    }
    return digito_placa(placa[3]) &&
           letra_placa(placa[4]) &&
           digito_placa(placa[5]) &&
           digito_placa(placa[6]);
}

int veiculo_valido(const Veiculo *veiculo)
{
    if (veiculo == NULL ||
        memchr(veiculo->placa, '\0', sizeof(veiculo->placa)) == NULL ||
        memchr(veiculo->modelo, '\0', sizeof(veiculo->modelo)) == NULL ||
        memchr(veiculo->cor, '\0', sizeof(veiculo->cor)) == NULL ||
        !veiculo_placa_valida(veiculo->placa) ||
        veiculo->modelo[0] == '\0' ||
        veiculo->cor[0] == '\0' ||
        veiculo->hora_entrada < 0 ||
        veiculo->hora_entrada >= 24 * 60 ||
        veiculo->instante_entrada == (time_t)0 ||
        (veiculo->tipo != 1 && veiculo->tipo != 2)) {
        return 0;
    }
    return 1;
}
