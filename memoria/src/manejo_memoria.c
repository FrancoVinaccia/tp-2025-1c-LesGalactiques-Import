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
    int eliminacion = eliminar_proceso(pcb_a_eliminar);
    if(eliminacion == 1) {
        log_info(LOGGER_MEMORIA, "Proceso eliminado correctamente");
    } else {
        log_error(LOGGER_MEMORIA, "Error al eliminar el proceso");
    }
    return eliminacion;
}

int eliminar_proceso(t_proceso_memoria* pcb_a_eliminar) {
    if(pcb_a_eliminar == NULL) {
        log_error(LOGGER_MEMORIA, "Hubo problemas al obtener el proceso >:(");
        return 0;
    }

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
            free(pcb->path);
            
            list_remove(lista_procesos, k);
            se_elimino = 1;
            break;
        }
    }

    return se_elimino;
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

