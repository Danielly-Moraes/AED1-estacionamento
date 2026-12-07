#include "fila_espera.h"

#include <stdlib.h>
#include <string.h>

typedef struct NoFila {
    Veiculo veiculo;
    struct NoFila *proximo;
} NoFila;

struct FilaEspera {
    NoFila *inicio;
    NoFila *fim;
};

FilaEspera *fila_criar(void)
{
    FilaEspera *fila = (FilaEspera *)malloc(sizeof(FilaEspera));

    if (fila != NULL) {
        fila->inicio = NULL;
        fila->fim = NULL;
    }
    return fila;
}

void fila_destruir(FilaEspera *fila)
{
    if (fila != NULL) {
        fila_limpar(fila);
        free(fila);
    }
}

int fila_vazia(const FilaEspera *fila)
{
    return fila == NULL || fila->inicio == NULL;
}

int fila_enfileirar(FilaEspera *fila, const Veiculo *veiculo)
{
    NoFila *novo;

    if (fila == NULL || !veiculo_valido(veiculo)) {
        return 0;
    }
    novo = (NoFila *)malloc(sizeof(NoFila));
    if (novo == NULL) {
        return 0;
    }
    novo->veiculo = *veiculo;
    novo->proximo = NULL;
    if (fila->fim == NULL) {
        fila->inicio = novo;
    } else {
        fila->fim->proximo = novo;
    }
    fila->fim = novo;
    return 1;
}

int fila_desenfileirar(FilaEspera *fila, Veiculo *veiculo)
{
    NoFila *removido;

    if (fila == NULL || fila->inicio == NULL) {
        return 0;
    }
    removido = fila->inicio;
    if (veiculo != NULL) {
        *veiculo = removido->veiculo;
    }
    fila->inicio = removido->proximo;
    if (fila->inicio == NULL) {
        fila->fim = NULL;
    }
    free(removido);
    return 1;
}

int fila_frente(const FilaEspera *fila, Veiculo *veiculo)
{
    if (fila == NULL || fila->inicio == NULL || veiculo == NULL) {
        return 0;
    }
    *veiculo = fila->inicio->veiculo;
    return 1;
}

int fila_buscar(const FilaEspera *fila, const char *placa,
                Veiculo *encontrado)
{
    const NoFila *atual;

    if (fila == NULL || placa == NULL) {
        return 0;
    }
    for (atual = fila->inicio; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->veiculo.placa, placa) == 0) {
            if (encontrado != NULL) {
                *encontrado = atual->veiculo;
            }
            return 1;
        }
    }
    return 0;
}

void fila_percorrer(const FilaEspera *fila, FilaVisita visita,
                    void *contexto)
{
    const NoFila *atual;

    if (fila == NULL || visita == NULL) {
        return;
    }
    for (atual = fila->inicio; atual != NULL; atual = atual->proximo) {
        visita(&atual->veiculo, contexto);
    }
}

void fila_limpar(FilaEspera *fila)
{
    if (fila == NULL) {
        return;
    }
    while (fila_desenfileirar(fila, NULL)) {
    }
}
