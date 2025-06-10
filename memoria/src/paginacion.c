#include "include/gestor.h"



void asignar_tablas_proceso(t_proceso_memoria* proceso) {
    proceso->tabla_multinivel = list_create();

    // Se crea una lista de listas para guardar las tablas de cada nivel
    t_list* tablas_por_nivel[CANTIDAD_NIVELES];

    // Inicializamos cada lista de nivel
    for (int i = 0; i < CANTIDAD_NIVELES; i++) {
        tablas_por_nivel[i] = list_create();
    }

    // Primero creamos todas las tablas vacías para cada nivel
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        int cantidad_tablas = pow(ENTRADAS_POR_TABLA, nivel);

        for (int nro_tabla = 0; nro_tabla < cantidad_tablas; nro_tabla++) {
            t_tabla* tabla = malloc(sizeof(t_tabla));
            tabla->nivel = nivel;
            tabla->nro_tabla = nro_tabla;
            tabla->entradas = list_create();
            list_add(tablas_por_nivel[nivel], tabla);
        }
    }

    int paginas_necesarias = (int) ceil(proceso->tamanio / TAM_PAGINA);
    // Ahora llenamos las entradas de cada tabla excepto el último nivel
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) { //recorre cada nivel
        for (int i = 0; i < list_size(tablas_por_nivel[nivel]); i++) { //recorre cada tabla de ese nivel
            t_tabla* tabla_actual = list_get(tablas_por_nivel[nivel], i);

            for (int paginas_asignadas = 0; paginas_asignadas < ENTRADAS_POR_TABLA; paginas_asignadas++) { //recorre cada entrada de cada tabla de cada nivel
                t_entrada_tabla* entrada = malloc(sizeof(t_entrada_tabla));

                if (nivel < CANTIDAD_NIVELES - 1) {
                    // Si no estamos en el último nivel, enlazamos con tabla siguiente
                    int siguiente_nro_tabla = i * ENTRADAS_POR_TABLA + paginas_asignadas;
                    entrada->sgte = list_get(tablas_por_nivel[nivel + 1], siguiente_nro_tabla);
                } else {
                    // Último nivel: no tiene siguiente
                    if(paginas_asignadas < paginas_necesarias) {
                        entrada->marco = asignar_marco(proceso->pid, paginas_asignadas);
                        entrada->nro_pag = paginas_asignadas;
                        entrada->sgte = NULL;
                    } else {
                        break;
                    }
                }

                list_add(tabla_actual->entradas, entrada);
            }
        }
    }

    // Finalmente, agregamos todas las tablas al proceso
    for (int i = 0; i < CANTIDAD_NIVELES; i++) {
        list_add_all(proceso->tabla_multinivel, tablas_por_nivel[i]);
    }
}
