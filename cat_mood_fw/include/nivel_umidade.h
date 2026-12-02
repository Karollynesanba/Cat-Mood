#pragma once
/*
 * Logica de umidade do Cat Mood (C++ puro, sem Arduino): da pra testar no PC.
 * Substitui o antigo nivel_umidade.S (Assembly), que deixou de ser exigido.
 */
#include <stdint.h>

/* Mesma numeracao usada em todo o projeto (display, JSON, testes) */
enum Cat_Mood_Estado { CM_SEDE = 0, CM_FELIZ = 1, CM_ENCHARCADO = 2, CM_ERRO = 3 };

/* nivel = (raw - raw_seco) * 100 / (raw_umido - raw_seco), limitado a 0..100.
   0 = leitura igual ao ponto "seco" da calibracao; 100 = ponto "umido".
   Funciona se o sensor sobe OU desce com a umidade.
   NAO e % real de agua: e uma escala relativa a calibracao.
   Retorna -1 se raw_seco == raw_umido (sensor ainda nao calibrado). */
int32_t calcular_nivel(int32_t raw, int32_t raw_seco, int32_t raw_umido);

/* Escala por 4 pontos (sensor que DESCE a tensao ao molhar): a porcentagem
   passa por 0% em raw_seco, 30% em raw_lim_sede, 70% em raw_lim_encharcado e
   100% em raw_umido, com retas entre eles (fora das pontas fica em 0 ou 100).
   Assim os limites de estado (30 e 70) caem exatamente nos mV escolhidos.
   Exige raw_seco > raw_lim_sede > raw_lim_encharcado > raw_umido;
   senao retorna -1 (calibracao invalida). */
int32_t calcular_nivel_4pontos(int32_t raw, int32_t raw_seco, int32_t raw_lim_sede,
                               int32_t raw_lim_encharcado, int32_t raw_umido);

/* Retorna CM_ERRO se nivel < 0; CM_SEDE se nivel <= limite_sede;
   CM_ENCHARCADO se nivel >= limite_encharcado; senao CM_FELIZ. */
int32_t classificar_estado(int32_t nivel, int32_t limite_sede,
                           int32_t limite_encharcado);

/* Calibracao aceitavel: os dois pontos medidos precisam ficar separados por
   pelo menos "diferenca_minima" unidades do ADC (regra do sketch da
   Integrante 4: 50). Com 0 e 0 (valores iniciais) retorna false. */
bool calibracao_valida(int32_t raw_seco, int32_t raw_umido, int32_t diferenca_minima);
