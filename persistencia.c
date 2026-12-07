#include "persistencia.h"

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char assinatura[8];
    uint32_t versao;
    uint32_t quantidade;
    uint32_t capacidade;
    double tarifa_primeira_hora;
    double tarifa_hora_adicional;
} CabecalhoPatio;

typedef struct {
    char assinatura[8];
    uint32_t versao;
    uint32_t quantidade;
} CabecalhoSimples;

typedef struct {
    char placa[TAM_PLACA];
    char modelo[TAM_MODELO];
    char cor[TAM_COR];
    int hora_entrada;
    int tipo;
} VeiculoLegado;

typedef struct {
    VeiculoLegado veiculo;
    int hora_saida;
    int minutos_permanencia;
    double valor_pago;
} RegistroHistoricoLegado;

typedef struct {
    FILE *arquivo;
    int ok;
} ContextoEscrita;

typedef struct {
    size_t quantidade;
} ContextoContagem;

static void contar_veiculo(const Veiculo *veiculo, void *contexto)
{
    ContextoContagem *contagem = (ContextoContagem *)contexto;
    (void)veiculo;
    contagem->quantidade++;
}

static void contar_registro(const RegistroHistorico *registro, void *contexto)
{
    ContextoContagem *contagem = (ContextoContagem *)contexto;
    (void)registro;
    contagem->quantidade++;
}

static void escrever_veiculo(const Veiculo *veiculo, void *contexto)
{
    ContextoEscrita *escrita = (ContextoEscrita *)contexto;

    if (escrita->ok &&
        fwrite(veiculo, sizeof(*veiculo), 1, escrita->arquivo) != 1) {
        escrita->ok = 0;
    }
}

static void escrever_registro(const RegistroHistorico *registro,
                              void *contexto)
{
    ContextoEscrita *escrita = (ContextoEscrita *)contexto;

    if (escrita->ok &&
        fwrite(registro, sizeof(*registro), 1, escrita->arquivo) != 1) {
        escrita->ok = 0;
    }
}

static int veiculo_legado_converter(const VeiculoLegado *legado,
                                    Veiculo *veiculo)
{
    memset(veiculo, 0, sizeof(*veiculo));
    memcpy(veiculo->placa, legado->placa, sizeof(veiculo->placa));
    memcpy(veiculo->modelo, legado->modelo, sizeof(veiculo->modelo));
    memcpy(veiculo->cor, legado->cor, sizeof(veiculo->cor));
    veiculo->hora_entrada = legado->hora_entrada;
    veiculo->tipo = legado->tipo;
    return veiculo_timestamp_legado(legado->hora_entrada,
                                    &veiculo->instante_entrada) &&
           veiculo_valido(veiculo);
}

static int veiculo_registro_valido(const Veiculo *veiculo)
{
    return veiculo_valido(veiculo);
}

static int ler_fim_arquivo(FILE *arquivo)
{
    int caractere = fgetc(arquivo);
    return caractere == EOF && !ferror(arquivo);
}

static int calcular_tamanho_alocacao(uint32_t quantidade, size_t tamanho_item,
                                     size_t *tamanho)
{
    size_t itens;

    itens = (size_t)quantidade;
    *tamanho = itens * tamanho_item;
    return tamanho_item == 0 || *tamanho / tamanho_item == itens;
}

int persistencia_salvar_patio(const ListaEstacionamento *lista,
                              const Tarifas *tarifas, const char *caminho)
{
    FILE *arquivo;
    CabecalhoPatio cabecalho;
    ContextoEscrita escrita;
    int ok;

    if (lista == NULL || tarifas == NULL || caminho == NULL ||
        lista_quantidade(lista) > UINT32_MAX ||
        lista_capacidade(lista) > UINT32_MAX) {
        return 0;
    }
    arquivo = fopen(caminho, "wb");
    if (arquivo == NULL) {
        return 0;
    }
    memset(&cabecalho, 0, sizeof(cabecalho));
    memcpy(cabecalho.assinatura, "PATIO02", 7);
    cabecalho.versao = 2;
    cabecalho.quantidade = (uint32_t)lista_quantidade(lista);
    cabecalho.capacidade = (uint32_t)lista_capacidade(lista);
    cabecalho.tarifa_primeira_hora = tarifas->tarifa_primeira_hora;
    cabecalho.tarifa_hora_adicional = tarifas->tarifa_hora_adicional;
    escrita.arquivo = arquivo;
    escrita.ok = fwrite(&cabecalho, sizeof(cabecalho), 1, arquivo) == 1;
    lista_percorrer(lista, escrever_veiculo, &escrita);
    ok = escrita.ok;
    if (fclose(arquivo) != 0) {
        ok = 0;
    }
    return ok;
}

int persistencia_carregar_patio(ListaEstacionamento *lista, Tarifas *tarifas,
                                const char *caminho)
{
    FILE *arquivo;
    CabecalhoPatio cabecalho;
    uint32_t i;
    int versao_legada;

    if (lista == NULL || tarifas == NULL || caminho == NULL) {
        return -1;
    }
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return errno == ENOENT ? 0 : -1;
    }
    if (fread(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1) {
        fclose(arquivo);
        return -1;
    }
    versao_legada = cabecalho.versao == 1 &&
                    memcmp(cabecalho.assinatura, "PATIO01", 7) == 0;
    if ((!versao_legada &&
         (cabecalho.versao != 2 ||
          memcmp(cabecalho.assinatura, "PATIO02", 7) != 0)) ||
        cabecalho.capacidade == 0 ||
        cabecalho.quantidade > cabecalho.capacidade ||
        !isfinite(cabecalho.tarifa_primeira_hora) ||
        !isfinite(cabecalho.tarifa_hora_adicional) ||
        cabecalho.tarifa_primeira_hora < 0.0 ||
        cabecalho.tarifa_hora_adicional < 0.0 ||
        !lista_definir_capacidade(lista, cabecalho.capacidade)) {
        fclose(arquivo);
        return -1;
    }
    tarifas->tarifa_primeira_hora = cabecalho.tarifa_primeira_hora;
    tarifas->tarifa_hora_adicional = cabecalho.tarifa_hora_adicional;
    for (i = 0; i < cabecalho.quantidade; i++) {
        Veiculo veiculo;
        int valido;

        if (versao_legada) {
            VeiculoLegado antigo;
            valido = fread(&antigo, sizeof(antigo), 1, arquivo) == 1 &&
                     veiculo_legado_converter(&antigo, &veiculo);
        } else {
            valido = fread(&veiculo, sizeof(veiculo), 1, arquivo) == 1 &&
                     veiculo_registro_valido(&veiculo);
        }
        if (!valido || lista_inserir(lista, &veiculo) != 1) {
            lista_limpar(lista);
            fclose(arquivo);
            return -1;
        }
    }
    if (!ler_fim_arquivo(arquivo)) {
        lista_limpar(lista);
        fclose(arquivo);
        return -1;
    }
    if (fclose(arquivo) != 0) {
        lista_limpar(lista);
        return -1;
    }
    return 1;
}

int persistencia_salvar_fila(const FilaEspera *fila, const char *caminho)
{
    FILE *arquivo;
    CabecalhoSimples cabecalho;
    ContextoEscrita escrita;
    ContextoContagem contagem = {0};
    int ok;

    if (fila == NULL || caminho == NULL) {
        return 0;
    }
    fila_percorrer(fila, contar_veiculo, &contagem);
    if (contagem.quantidade > UINT32_MAX) {
        return 0;
    }
    arquivo = fopen(caminho, "wb");
    if (arquivo == NULL) {
        return 0;
    }
    memset(&cabecalho, 0, sizeof(cabecalho));
    memcpy(cabecalho.assinatura, "FILA0002", 8);
    cabecalho.versao = 2;
    cabecalho.quantidade = (uint32_t)contagem.quantidade;
    escrita.arquivo = arquivo;
    escrita.ok = fwrite(&cabecalho, sizeof(cabecalho), 1, arquivo) == 1;
    fila_percorrer(fila, escrever_veiculo, &escrita);
    ok = escrita.ok;
    if (fclose(arquivo) != 0) {
        ok = 0;
    }
    return ok;
}

int persistencia_carregar_fila(FilaEspera *fila, const char *caminho)
{
    FILE *arquivo;
    CabecalhoSimples cabecalho;
    uint32_t i;
    int versao_legada;

    if (fila == NULL || caminho == NULL) {
        return -1;
    }
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return errno == ENOENT ? 0 : -1;
    }
    if (fread(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1) {
        fclose(arquivo);
        return -1;
    }
    versao_legada = cabecalho.versao == 1 &&
                    memcmp(cabecalho.assinatura, "FILA0001", 8) == 0;
    if (!versao_legada &&
        (cabecalho.versao != 2 ||
         memcmp(cabecalho.assinatura, "FILA0002", 8) != 0)) {
        fclose(arquivo);
        return -1;
    }
    for (i = 0; i < cabecalho.quantidade; i++) {
        Veiculo veiculo;
        int valido;

        if (versao_legada) {
            VeiculoLegado antigo;
            valido = fread(&antigo, sizeof(antigo), 1, arquivo) == 1 &&
                     veiculo_legado_converter(&antigo, &veiculo);
        } else {
            valido = fread(&veiculo, sizeof(veiculo), 1, arquivo) == 1 &&
                     veiculo_registro_valido(&veiculo);
        }
        if (!valido || !fila_enfileirar(fila, &veiculo)) {
            fila_limpar(fila);
            fclose(arquivo);
            return -1;
        }
    }
    if (!ler_fim_arquivo(arquivo)) {
        fila_limpar(fila);
        fclose(arquivo);
        return -1;
    }
    if (fclose(arquivo) != 0) {
        fila_limpar(fila);
        return -1;
    }
    return 1;
}

int persistencia_salvar_historico(const PilhaHistorico *pilha,
                                  const char *caminho)
{
    FILE *arquivo;
    CabecalhoSimples cabecalho;
    ContextoEscrita escrita;
    ContextoContagem contagem = {0};
    int ok;

    if (pilha == NULL || caminho == NULL) {
        return 0;
    }
    pilha_percorrer(pilha, contar_registro, &contagem);
    if (contagem.quantidade > UINT32_MAX) {
        return 0;
    }
    arquivo = fopen(caminho, "wb");
    if (arquivo == NULL) {
        return 0;
    }
    memset(&cabecalho, 0, sizeof(cabecalho));
    memcpy(cabecalho.assinatura, "HIST0002", 8);
    cabecalho.versao = 2;
    cabecalho.quantidade = (uint32_t)contagem.quantidade;
    escrita.arquivo = arquivo;
    escrita.ok = fwrite(&cabecalho, sizeof(cabecalho), 1, arquivo) == 1;
    pilha_percorrer(pilha, escrever_registro, &escrita);
    ok = escrita.ok;
    if (fclose(arquivo) != 0) {
        ok = 0;
    }
    return ok;
}

int persistencia_carregar_historico(PilhaHistorico *pilha, const char *caminho)
{
    FILE *arquivo;
    CabecalhoSimples cabecalho;
    RegistroHistorico *registros = NULL;
    uint32_t i;
    int versao_legada;
    int fim_ok;
    int fechamento_ok;
    size_t tamanho_registros;

    if (pilha == NULL || caminho == NULL) {
        return -1;
    }
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return errno == ENOENT ? 0 : -1;
    }
    if (fread(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1) {
        fclose(arquivo);
        return -1;
    }
    versao_legada = cabecalho.versao == 1 &&
                    memcmp(cabecalho.assinatura, "HIST0001", 8) == 0;
    if (!versao_legada &&
        (cabecalho.versao != 2 ||
         memcmp(cabecalho.assinatura, "HIST0002", 8) != 0)) {
        fclose(arquivo);
        return -1;
    }
    if (!calcular_tamanho_alocacao(cabecalho.quantidade,
                                   sizeof(RegistroHistorico),
                                   &tamanho_registros)) {
        fclose(arquivo);
        return -1;
    }
    if (cabecalho.quantidade > 0) {
        registros = (RegistroHistorico *)malloc(tamanho_registros);
        if (registros == NULL) {
            fclose(arquivo);
            return -1;
        }
    }
    for (i = 0; i < cabecalho.quantidade; i++) {
        if (versao_legada) {
            RegistroHistoricoLegado antigo;
            if (fread(&antigo, sizeof(antigo), 1, arquivo) != 1 ||
                !veiculo_legado_converter(&antigo.veiculo,
                                          &registros[i].veiculo)) {
                free(registros);
                fclose(arquivo);
                return -1;
            }
            registros[i].hora_saida = antigo.hora_saida;
            registros[i].minutos_permanencia = antigo.minutos_permanencia;
            registros[i].valor_pago = antigo.valor_pago;
            registros[i].instante_saida = (time_t)0;
        } else if (fread(&registros[i], sizeof(registros[i]), 1, arquivo) != 1) {
            free(registros);
            fclose(arquivo);
            return -1;
        }
        if (!veiculo_registro_valido(&registros[i].veiculo) ||
            registros[i].hora_saida < 0 ||
            registros[i].hora_saida >= 24 * 60 ||
            registros[i].minutos_permanencia < 0 ||
            !isfinite(registros[i].valor_pago) ||
            registros[i].valor_pago < 0.0 ||
            registros[i].instante_saida < (time_t)0) {
            free(registros);
            fclose(arquivo);
            return -1;
        }
    }
    fim_ok = ler_fim_arquivo(arquivo);
    fechamento_ok = fclose(arquivo) == 0;
    if (!fim_ok || !fechamento_ok) {
        free(registros);
        return -1;
    }
    for (i = cabecalho.quantidade; i > 0; i--) {
        if (!pilha_empilhar(pilha, &registros[i - 1])) {
            free(registros);
            pilha_limpar(pilha);
            return -1;
        }
    }
    free(registros);
    return 1;
}
