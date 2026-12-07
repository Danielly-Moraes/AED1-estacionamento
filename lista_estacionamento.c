#include "lista_estacionamento.h"

#include <stdlib.h>
#include <string.h>

typedef struct NoEstacionamento {
    Veiculo veiculo;
    struct NoEstacionamento *proximo;
} NoEstacionamento;

struct ListaEstacionamento {
    NoEstacionamento *inicio;
    NoEstacionamento *fim;
    size_t qtde;
    size_t capacidade_maxima;
};

ListaEstacionamento *lista_criar(size_t capacidade)
{
    ListaEstacionamento *lista;

    if (capacidade == 0) {
        return NULL;
    }
    lista = (ListaEstacionamento *)malloc(sizeof(ListaEstacionamento));
    if (lista == NULL) {
        return NULL;
    }
    lista->inicio = NULL;
    lista->fim = NULL;
    lista->qtde = 0;
    lista->capacidade_maxima = capacidade;
    return lista;
}

void lista_destruir(ListaEstacionamento *lista)
{
    if (lista != NULL) {
        lista_limpar(lista);
        free(lista);
    }
}

size_t lista_quantidade(const ListaEstacionamento *lista)
{
    return lista == NULL ? 0 : lista->qtde;
}

size_t lista_capacidade(const ListaEstacionamento *lista)
{
    return lista == NULL ? 0 : lista->capacidade_maxima;
}

int lista_definir_capacidade(ListaEstacionamento *lista, size_t capacidade)
{
    if (lista == NULL || capacidade == 0 || capacidade < lista->qtde) {
        return 0;
    }
    lista->capacidade_maxima = capacidade;
    return 1;
}

static int lista_contem(const ListaEstacionamento *lista, const char *placa)
{
    const NoEstacionamento *atual;

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->veiculo.placa, placa) == 0) {
            return 1;
        }
    }
    return 0;
}

int lista_inserir(ListaEstacionamento *lista, const Veiculo *veiculo)
{
    NoEstacionamento *novo;

    if (lista == NULL || !veiculo_valido(veiculo)) {
        return -1;
    }
    if (lista->qtde >= lista->capacidade_maxima) {
        return 0;
    }
    if (lista_contem(lista, veiculo->placa)) {
        return -1;
    }

    novo = (NoEstacionamento *)malloc(sizeof(NoEstacionamento));
    if (novo == NULL) {
        return -1;
    }
    novo->veiculo = *veiculo;
    novo->proximo = NULL;
    if (lista->fim == NULL) {
        lista->inicio = novo;
    } else {
        lista->fim->proximo = novo;
    }
    lista->fim = novo;
    lista->qtde++;
    return 1;
}

int lista_buscar(const ListaEstacionamento *lista, const char *placa,
                 Veiculo *encontrado)
{
    const NoEstacionamento *atual;

    if (lista == NULL || placa == NULL) {
        return 0;
    }
    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->veiculo.placa, placa) == 0) {
            if (encontrado != NULL) {
                *encontrado = atual->veiculo;
            }
            return 1;
        }
    }
    return 0;
}

int lista_remover(ListaEstacionamento *lista, const char *placa,
                  Veiculo *removido)
{
    NoEstacionamento *atual;
    NoEstacionamento *anterior = NULL;

    if (lista == NULL || placa == NULL) {
        return 0;
    }
    atual = lista->inicio;
    while (atual != NULL && strcmp(atual->veiculo.placa, placa) != 0) {
        anterior = atual;
        atual = atual->proximo;
    }
    if (atual == NULL) {
        return 0;
    }
    if (removido != NULL) {
        *removido = atual->veiculo;
    }
    if (anterior == NULL) {
        lista->inicio = atual->proximo;
    } else {
        anterior->proximo = atual->proximo;
    }
    if (lista->fim == atual) {
        lista->fim = anterior;
    }
    free(atual);
    lista->qtde--;
    return 1;
}

void lista_percorrer(const ListaEstacionamento *lista, ListaVisita visita,
                     void *contexto)
{
    const NoEstacionamento *atual;

    if (lista == NULL || visita == NULL) {
        return;
    }
    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        visita(&atual->veiculo, contexto);
    }
}

void lista_limpar(ListaEstacionamento *lista)
{
    NoEstacionamento *atual;

    if (lista == NULL) {
        return;
    }
    atual = lista->inicio;
    while (atual != NULL) {
        NoEstacionamento *proximo = atual->proximo;
        free(atual);
        atual = proximo;
    }
    lista->inicio = NULL;
    lista->fim = NULL;
    lista->qtde = 0;
}
