#include "include/gestor.h"

void* memoria_usuario;
t_list* frames_memoria;
int frames_libres;

t_proceso_memoria* obtener_proceso_memoria(uint32_t pid){
    for(int i=0; i< list_size(lista_procesos);i++){
        t_proceso_memoria*pcb =list_get(lista_procesos,i);
        if(pcb->pid == pid){
            return pcb;
        }
    }
    return NULL;
}

bool hay_espacio_libre(int tamanio) {
    int frames_necesarios = (int) ceil(tamanio / (double)TAM_PAGINA);
    int cant_max_paginas = (int) pow(ENTRADAS_POR_TABLA, CANTIDAD_NIVELES - 1) * ENTRADAS_POR_TABLA;

    log_info(LOGGER_MEMORIA, "Proceso con tamanio %d, necesita %d frames y hay %d frames disponibles", tamanio, frames_necesarios, frames_libres);
    if (frames_necesarios <= frames_libres && frames_necesarios <= cant_max_paginas) {
        return true;
    } else {
        return false;
    }
}

int asignar_marco(uint32_t pid, int nro_pag) {
    if (frames_libres <= 0) {
        log_error(LOGGER_MEMORIA, "No hay frames libres para asignar");
        return -1; // No hay espacio
    }

    for (int i = 0; i < list_size(frames_memoria); i++) {
        t_frame* frame = list_get(frames_memoria, i);
        if (!frame->ocupado) {
            frame->ocupado = true;
            frame->pid = pid;
            frame->nro_pag = nro_pag;
            frames_libres--;
            log_info(LOGGER_MEMORIA, "Asignado marco %d a PID %d, Pagina %d", i, pid, nro_pag);
            return i; // Retorna el índice del frame asignado
        }
    }
    return -1; // No se encontró un frame libre
}

int liberar_espacio_memoria(t_proceso_memoria* pcb_a_eliminar, bool termino) {

    for(int i=0; i < list_size(frames_memoria); i++) {
        t_frame* frame = list_get(frames_memoria, i);
        if(frame->pid == pcb_a_eliminar->pid) {
            if(!termino) {      
                usleep(RETARDO_SWAP * 1000);  
                meter_a_swap(pcb_a_eliminar);
                return 1;
            } else {
                frame->ocupado = false;
                frame->pid = UINT32_MAX;
                frame->nro_pag = UINT32_MAX;
                frames_libres++;
                void* inicio_pagina = memoria_usuario + frame->inicio;
                memset(inicio_pagina, 0, TAM_PAGINA);
                log_info(LOGGER_MEMORIA, "Liberado marco %d de PID %d", i, pcb_a_eliminar->pid);
            }

        }
    }

    if(termino) {
        int eliminacion = 1;
        // TODO: Implementar la lógica de eliminación del proceso de la lista de procesos
        eliminar_proceso(pcb_a_eliminar);

        if(eliminacion == 1) {
            log_info(LOGGER_MEMORIA, "Proceso eliminado correctamente");
        } else {
            log_error(LOGGER_MEMORIA, "Error al eliminar el proceso");
        }
        return eliminacion;
    }
    return 1;
}

int eliminar_proceso(t_proceso_memoria* pcb_a_eliminar) {
    if(pcb_a_eliminar == NULL) {
        log_error(LOGGER_MEMORIA, "Hubo problemas al obtener el proceso >:(");
        return 0;
    }

    log_warning(LOGGER_MEMORIA, "## PID: <%d> - Proceso Destruido - Métricas - Acc.T.Pag: <%d>; Inst.Sol.: <%d>; SWAP: <%d>; Mem.Prin.: <%d>; Lec.Mem.: <%d>; Esc.Mem.: <%d>",
                pcb_a_eliminar->pid,
                pcb_a_eliminar->acceso_tabla,
                pcb_a_eliminar->inst_solicitadas,
                pcb_a_eliminar->bajadas_swap,
                pcb_a_eliminar->subidas_memoria,
                pcb_a_eliminar->lecturas,
                pcb_a_eliminar->escrituras
    );

    int se_elimino = 0;
    for(int k = 0; k < list_size(lista_procesos); k++) {
        t_proceso_memoria* pcb = list_get(lista_procesos, k);
        if(pcb->pid == pcb_a_eliminar->pid) {
            for(int i = 0; i < list_size(pcb->instrucciones); i++) {
                t_instruccion_memoria* inst = list_get(pcb->instrucciones, i);
                free(inst->nombre);
                free(inst->param1);
                free(inst->param2);
                free(inst);
            }
            list_destroy(pcb->instrucciones);

            eliminar_tablas_multinivel(pcb->tabla_multinivel);
            list_destroy(pcb->tabla_multinivel); 

            list_remove(lista_procesos, k);
            free(pcb->path);
            free(pcb);
            se_elimino = 1;
            break;
        }
    }

    return se_elimino;
}

void eliminar_tablas_multinivel(t_list* tabla_multinivel) {
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        t_list* tablas_nivel = list_get(tabla_multinivel, nivel);
        
        for (int i = 0; i < list_size(tablas_nivel); i++) {
            t_tabla* tabla = list_get(tablas_nivel, i);

            for (int j = 0; j < list_size(tabla->entradas); j++) {
                t_entrada_tabla* entrada = list_get(tabla->entradas, j);
                free(entrada);  // Solo liberás la entrada, no la sgte (es otra tabla)
            }

            list_destroy(tabla->entradas);  // Lista de entradas
            free(tabla);                    // La tabla en sí
        }

        list_destroy(tablas_nivel);  // Lista de tablas de este nivel
    }
}
// Pedidos de cpu
uint32_t obtener_marco_por_direccion(t_pedido_marco* pedido) {
    t_proceso_memoria* proceso = obtener_proceso_memoria(pedido->pid);

    // Obtenes la lista de tablas del nivel 0, la tabla en ese nivel y la entrada
    int nivel = 0;
    proceso->acceso_tabla++;
    t_list* nivel_actual = list_get(proceso->tabla_multinivel, 0);
    t_tabla* tabla_actual = list_get(nivel_actual, 0);
    t_entrada_tabla* entrada_actual = list_get(tabla_actual->entradas, pedido->entradas_tablas[0]);

    while(entrada_actual->sgte != NULL) {
        nivel++;
        proceso->acceso_tabla++;
        tabla_actual = entrada_actual->sgte;
        entrada_actual = list_get(tabla_actual->entradas, pedido->entradas_tablas[nivel]);
    }

    // for(int nivel = 0; nivel < CANTIDAD_NIVELES - 1; nivel++) {
    //     nivel_actual = list_get(proceso->tabla_multinivel, nivel);

    //     tabla_actual = list_get(nivel_actual, pedido->entradas_tablas[nivel]);
    //     t_entrada_tabla* entrada = list_get(tabla_actual->entradas, pedido->entradas_tablas[nivel]);

    //     tabla_actual = entrada->sgte;
    //     log_info(LOGGER_MEMORIA, "Nivel actual : %d", tabla_actual->nivel);
    // }

    // t_entrada_tabla* entrada_final = list_get(tabla_actual->entradas, pedido->entradas_tablas[CANTIDAD_NIVELES - 1]);

    return entrada_actual->marco;
}

uint32_t obtener_marco_pagina(t_proceso_memoria* proceso, uint32_t nro_pag){
    t_list* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    int nro_tabla = (int) floor(nro_pag / ENTRADAS_POR_TABLA);
    int nro_entrada = nro_pag % ENTRADAS_POR_TABLA;

    proceso->acceso_tabla += CANTIDAD_NIVELES - 1;
    t_tabla* tabla_ultimo_nivel = list_get(ultimo_nivel, nro_tabla);
    t_entrada_tabla* entrada = list_get(tabla_ultimo_nivel->entradas, nro_entrada);
    if(entrada->nro_pag == nro_pag) {
        proceso->acceso_tabla += CANTIDAD_NIVELES;
        return entrada->marco;
    }

    return UINT32_MAX;
}

void* obtener_contenido_pagina(t_proceso_memoria* proceso, uint32_t nro_pag) {
    uint32_t marco = obtener_marco_pagina(proceso, nro_pag);
    if(marco == UINT32_MAX) return NULL;
    
    t_frame* frame = list_get(frames_memoria, marco);
    void* inicio_pagina = memoria_usuario + frame->inicio;

    void* contenido = malloc(TAM_PAGINA);
    memcpy(contenido, inicio_pagina, TAM_PAGINA);

    log_warning(LOGGER_MEMORIA, "## PID: <%d> - <Lectura> - Dir. Física: <%d> - Tamaño: <%d>", proceso->pid, marco, TAM_PAGINA);
    proceso->lecturas++;

    return contenido;
}

// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario() {
    memoria_usuario = malloc(TAM_MEMORIA);
    if(memoria_usuario == NULL) {
        log_error(LOGGER_MEMORIA, "Error al inicializar la memoria de usuario");
        exit(EXIT_FAILURE);
    }
    memset(memoria_usuario, 0, TAM_MEMORIA);
    int cant_frames = (int) floor(TAM_MEMORIA / TAM_PAGINA);
    frames_memoria = list_create();
    for(int i=0; i < cant_frames; i++) {
        t_frame* frame = malloc(sizeof(t_frame));
        frame->inicio = i * TAM_PAGINA;
        frame->fin = frame->inicio + TAM_PAGINA - 1;
        frame->ocupado = false;
        frame->pid = UINT32_MAX;
        frame->nro_pag = UINT32_MAX;
        list_add(frames_memoria, frame);
    }
    frames_libres = cant_frames;
    log_info(LOGGER_MEMORIA, "Memoria de Usuario inicializada con tamanio: %d y %d frames", TAM_MEMORIA, cant_frames);
}

void actualizar_contenido_pagina(t_tlb_a_actualizar* tlb) {
    t_proceso_memoria* proceso = obtener_proceso_memoria(tlb->pid);
    uint32_t marco = obtener_marco_pagina(proceso, tlb->nro_pag);

    if (marco == UINT32_MAX) {
        return;
    }

    t_frame* frame = list_get(frames_memoria, marco);
    if (!frame) {
        log_error(LOGGER_MEMORIA, "No se encontró el frame asociado al marco %d", marco);
        return;
    }

    void* inicio_pagina = memoria_usuario + frame->inicio;

    memcpy(inicio_pagina, tlb->contenido, TAM_PAGINA);

    log_info(LOGGER_MEMORIA, "## PID: <%d> - <Escritura> - Dir. Física: <%d> - Tamaño: <%d>", tlb->pid, marco, TAM_PAGINA);
    proceso->escrituras++;
}

bool no_esta_en_lista(t_list* lista, uint32_t pid) {
    for(int i = 0; i < list_size(lista); i++) {
        t_proceso_memoria* proceso = list_get(lista, i);
        if(proceso->pid == pid) {
            return false;
        }
    }
    return true;
}