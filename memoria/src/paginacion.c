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

    int paginas_necesarias = (int) ceil((double)proceso->tamanio / (double)TAM_PAGINA);
    int pagina_global = 0;  // Contador global de páginas

    // Ahora llenamos las entradas de cada tabla
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        for (int i = 0; i < list_size(tablas_por_nivel[nivel]); i++) {
            t_tabla* tabla_actual = list_get(tablas_por_nivel[nivel], i);

            for (int j = 0; j < ENTRADAS_POR_TABLA; j++) {
                t_entrada_tabla* entrada = malloc(sizeof(t_entrada_tabla));
                
                // Inicializar valores por defecto
                entrada->marco = UINT32_MAX;
                entrada->nro_pag = UINT32_MAX;
                entrada->sgte = NULL;
                entrada->en_swap = false;

                if (nivel < CANTIDAD_NIVELES - 1) {
                    // Enlazar con tabla del siguiente nivel
                    int siguiente_nro_tabla = i * ENTRADAS_POR_TABLA + j;
                    entrada->sgte = list_get(tablas_por_nivel[nivel + 1], siguiente_nro_tabla);
                } else {
                    // Último nivel: asignar marco solo si es necesario
                    if (pagina_global < paginas_necesarias) {
                        entrada->marco = asignar_marco(proceso->pid, pagina_global);
                        entrada->nro_pag = pagina_global;
                        pagina_global++;
                    }
                    // Si no es necesario, se mantienen los valores por defecto (inválidos)
                }

                list_add(tabla_actual->entradas, entrada);
            }
        }
    }

    // Finalmente, agregamos todas las tablas al proceso
    for (int i = 0; i < CANTIDAD_NIVELES; i++) {
        t_list* tablas_nivel_actual = tablas_por_nivel[i];
        list_add(proceso->tabla_multinivel, tablas_nivel_actual);
        log_warning(LOGGER_MEMORIA, "SE ASIGNARON %d TABLAS AL NIVEL %d", list_size(tablas_nivel_actual), i);
    }
}
