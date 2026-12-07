#ifndef PILHA_HISTORICO_H
#define PILHA_HISTORICO_H

#include "veiculo.h"

#include <time.h>

typedef struct {
    Veiculo veiculo;
    int hora_saida;
    int minutos_permanencia;
    double valor_pago;
    time_t instante_saida;
} RegistroHistorico;

typedef struct PilhaHistorico PilhaHistorico;
typedef void (*PilhaVisita)(const RegistroHistorico *registro,
                            void *contexto);

PilhaHistorico *pilha_criar(void);
void pilha_destruir(PilhaHistorico *pilha);
int pilha_vazia(const PilhaHistorico *pilha);
int pilha_empilhar(PilhaHistorico *pilha,
                   const RegistroHistorico *registro);
void pilha_percorrer(const PilhaHistorico *pilha, PilhaVisita visita,
                     void *contexto);
void pilha_limpar(PilhaHistorico *pilha);

#endif
