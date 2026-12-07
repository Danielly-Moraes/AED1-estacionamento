#ifndef VEICULO_H
#define VEICULO_H

#include <time.h>

#define TAM_PLACA 10
#define TAM_MODELO 30
#define TAM_COR 20

typedef struct {
    char placa[TAM_PLACA];
    char modelo[TAM_MODELO];
    char cor[TAM_COR];
    int hora_entrada;
    int tipo;
    time_t instante_entrada;
} Veiculo;

int veiculo_hora_atual(time_t *instante, int *minutos);
void veiculo_formatar_hora(int minutos, char *destino, int tamanho);
void veiculo_formatar_data(time_t instante, char *destino, int tamanho);
int veiculo_mesmo_dia(time_t primeiro, time_t segundo);
int veiculo_timestamp_legado(int minutos, time_t *instante);
int veiculo_calcular_permanencia(time_t entrada, time_t saida,
                                 int *minutos, int *horas);
int veiculo_placa_valida(const char *placa);
int veiculo_valido(const Veiculo *veiculo);

#endif
