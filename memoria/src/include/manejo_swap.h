#ifndef MANEJO_SWAP_H_
#define MANEJO_SWAP_H_

t_administrador_swap* crear_administrador_swap(char*);
void meter_a_swap(t_proceso_memoria*);
void sacar_del_swap(uint32_t, uint32_t);
void* leer_datos_memoria_fisica(int);
void escribir_datos_memoria_fisica(int, void*);
void liberar_marco_memoria(uint32_t);

bool pagina_en_swap(uint32_t, uint32_t);
void leer_pagina_swap(uint32_t, uint32_t, void*);

void liberar_administrador_swap(t_administrador_swap* );


#endif //MANEJO_SWAP_H_