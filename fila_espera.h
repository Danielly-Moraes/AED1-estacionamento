#ifndef FILA_ESPERA_H
#define FILA_ESPERA_H

#include "veiculo.h"

typedef struct FilaEspera FilaEspera;
typedef void (*FilaVisita)(const Veiculo *veiculo, void *contexto);

FilaEspera *fila_criar(void);
void fila_destruir(FilaEspera *fila);
int fila_vazia(const FilaEspera *fila);
int fila_enfileirar(FilaEspera *fila, const Veiculo *veiculo);
int fila_desenfileirar(FilaEspera *fila, Veiculo *veiculo);
int fila_frente(const FilaEspera *fila, Veiculo *veiculo);
int fila_buscar(const FilaEspera *fila, const char *placa,
                Veiculo *encontrado);
void fila_percorrer(const FilaEspera *fila, FilaVisita visita,
                    void *contexto);
void fila_limpar(FilaEspera *fila);

#endif
