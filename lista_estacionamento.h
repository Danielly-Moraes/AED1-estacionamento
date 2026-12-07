#ifndef LISTA_ESTACIONAMENTO_H
#define LISTA_ESTACIONAMENTO_H

#include <stddef.h>

#include "veiculo.h"

typedef struct ListaEstacionamento ListaEstacionamento;
typedef void (*ListaVisita)(const Veiculo *veiculo, void *contexto);

ListaEstacionamento *lista_criar(size_t capacidade);
void lista_destruir(ListaEstacionamento *lista);
size_t lista_quantidade(const ListaEstacionamento *lista);
size_t lista_capacidade(const ListaEstacionamento *lista);
int lista_definir_capacidade(ListaEstacionamento *lista, size_t capacidade);
int lista_inserir(ListaEstacionamento *lista, const Veiculo *veiculo);
int lista_buscar(const ListaEstacionamento *lista, const char *placa,
                 Veiculo *encontrado);
int lista_remover(ListaEstacionamento *lista, const char *placa,
                  Veiculo *removido);
void lista_percorrer(const ListaEstacionamento *lista, ListaVisita visita,
                     void *contexto);
void lista_limpar(ListaEstacionamento *lista);

#endif
