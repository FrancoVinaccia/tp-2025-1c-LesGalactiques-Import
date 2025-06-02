#include "include/gestor.h"

t_list* tablas;

void inicializar_tablas() {
    tablas = list_create();
    for(int i=0; i < CANTIDAD_NIVELES; i++) {
        t_tabla* tabla_nivel = malloc(sizeof(t_tabla)); 
        tabla_nivel->nro_nivel = i;
        tabla_nivel->entradas = list_create();

        for(int k=0; k < ENTRADAS_POR_TABLA; k++) {
            list_add(tabla_nivel->entradas, NULL);
        }
    }
}

void asignar_espacio(t_proceso_memoria* proceso){
    tamanio_disponible -= proceso->tamanio;

    int cant_paginas = ceil(proceso->tamanio / TAM)
    
    for(int i=0; i < cant_paginas; i++) {

    }
}

// CPU RECIBE DIR LOG
// CPU HACE UN CALCULO PARA OBTENER NRO PAG, DESPLAZAMENTO Y LAS ENTRADAS EN CADA NIVEL
// CPU -> 3 | 2 | 5 | 10
// TABLA NRO 1 -> POSICION 3
// ENTRADA[3].PID = PID && ENTRADA[3].PAG = PAG
// IF(OKEY) {PASAS A LA SIGUIENTE GRACIAS AL PUNTERO DE LA ENTRADA}
// IF(NO) {PAGE FAULT -> REMPLAZAR}