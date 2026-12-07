#include "pilha_historico.h"

#include <math.h>
#include <stdlib.h>

typedef struct NoHistorico {
    RegistroHistorico registro;
    struct NoHistorico *proximo;
} NoHistorico;

struct PilhaHistorico {
    NoHistorico *topo;
};

PilhaHistorico *pilha_criar(void)
{
    PilhaHistorico *pilha = (PilhaHistorico *)malloc(sizeof(PilhaHistorico));

    if (pilha != NULL) {
        pilha->topo = NULL;
    }
    return pilha;
}

void pilha_destruir(PilhaHistorico *pilha)
{
    if (pilha != NULL) {
        pilha_limpar(pilha);
        free(pilha);
    }
}

int pilha_vazia(const PilhaHistorico *pilha)
{
    return pilha == NULL || pilha->topo == NULL;
}

int pilha_empilhar(PilhaHistorico *pilha,
                   const RegistroHistorico *registro)
{
    NoHistorico *novo;

    if (pilha == NULL || registro == NULL ||
        !veiculo_valido(&registro->veiculo) ||
        registro->hora_saida < 0 || registro->hora_saida >= 24 * 60 ||
        registro->minutos_permanencia < 0 ||
        registro->instante_saida < (time_t)0 ||
        !isfinite(registro->valor_pago) || registro->valor_pago < 0.0) {
        return 0;
    }
    novo = (NoHistorico *)malloc(sizeof(NoHistorico));
    if (novo == NULL) {
        return 0;
    }
    novo->registro = *registro;
    novo->proximo = pilha->topo;
    pilha->topo = novo;
    return 1;
}

void pilha_percorrer(const PilhaHistorico *pilha, PilhaVisita visita,
                     void *contexto)
{
    const NoHistorico *atual;

    if (pilha == NULL || visita == NULL) {
        return;
    }
    for (atual = pilha->topo; atual != NULL; atual = atual->proximo) {
        visita(&atual->registro, contexto);
    }
}

void pilha_limpar(PilhaHistorico *pilha)
{
    NoHistorico *atual;

    if (pilha == NULL) {
        return;
    }
    atual = pilha->topo;
    while (atual != NULL) {
        NoHistorico *proximo = atual->proximo;
        free(atual);
        atual = proximo;
    }
    pilha->topo = NULL;
}
