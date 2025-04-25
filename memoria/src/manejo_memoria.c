#include "include/gestor.h"

void* memoria_usuario;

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
    if (tamanio_disponible >= tamanio) {
        asignar_espacio(tamanio);
        return true;
    } else {
        return false;
    }
}

void asignar_espacio(int tamanio){
    tamanio_disponible -= tamanio;
}

int liberar_espacio_memoria(t_proceso_memoria* pcb_a_eliminar){
    tamanio_disponible += pcb_a_eliminar->tamanio;
    eliminar_proceso(pcb_a_eliminar);
    return 1;
}
/*
void eliminar_proceso(t_proceso_memoria* pcb_a_eliminar) {
    for(int i=0; i < list_size(lista_procesos); i++) {
        t_proceso_memoria* pcb = list_get(lista_procesos, i);
        if(pcb->pid == pcb_a_eliminar->pid) {
            free(pcb->path);
            for(int k=0; k < list_size(pcb->instrucciones); k++) {
                t_instruccion_memoria* inst = list_get(pcb->instrucciones, k);
                free(inst->nombre);
                free(inst->param1);
                free(inst->param2);
                free(inst);
            }
            list_destroy(pcb->instrucciones);
            free(pcb);
            return;
        }
    }
}
*/


void eliminar_proceso(t_proceso_memoria* pcb_a_eliminar) {
    for(int i = 0; i < list_size(lista_procesos); i++) {
        t_proceso_memoria* pcb = list_get(lista_procesos, i);
        if(pcb->pid == pcb_a_eliminar->pid) {
            free(pcb->path);
            for(int k = 0; k < list_size(pcb->instrucciones); k++) {
                t_instruccion_memoria* inst = list_get(pcb->instrucciones, k);
                free(inst->nombre);
                free(inst->param1);
                free(inst->param2);
                free(inst);
            }
            list_destroy(pcb->instrucciones); // Asume que list_destroy no libera los elementos.
            list_remove(lista_procesos, i);   // Eliminar el proceso de la lista.
            free(pcb);
            i--; // Ajustar el índice después de eliminar.
            return;
        }
    }
}









// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario() {
    memoria_usuario = malloc(TAM_MEMORIA);
    if(memoria_usuario == NULL) {
        log_error(LOGGER_MEMORIA, "Error al inicializar la memoria de usuario");
        exit(EXIT_FAILURE);
    }
    memset(memoria_usuario, 0, TAM_MEMORIA);
    log_info(LOGGER_MEMORIA, "Memoria de Usuario inicializada con tamanio: %d", TAM_MEMORIA);
}

