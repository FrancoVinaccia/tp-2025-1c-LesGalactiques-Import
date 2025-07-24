#include "include/gestor.h"

int aux_io = 0;
t_list* lista_terminados;

t_pcb_kernel* init_proc(char* path, int tamanio) {
    t_pcb_kernel* nuevo_pcb = crear_proceso(path, tamanio);

    pthread_mutex_lock(&mutex_cola_sus_ready);
    pthread_mutex_lock(&mutex_cola_new);

    if(list_is_empty(cola_sus_ready) && list_size(cola_new) == 1) {
        pthread_mutex_unlock(&mutex_cola_new);
        if(inicializar_proceso(nuevo_pcb) == 0) {
            log_warning(LOGGER_KERNEL, "No hay espacio suficiente en memoria");
            pthread_mutex_unlock(&mutex_cola_sus_ready);
        } else {
            pthread_mutex_unlock(&mutex_cola_sus_ready);
            return nuevo_pcb;
        }
    } else {
        pthread_mutex_unlock(&mutex_cola_new);
        pthread_mutex_unlock(&mutex_cola_sus_ready);
    }
    return NULL;
}

void exit_proc(uint32_t pid) {
    if(list_find(lista_terminados, (void*) &pid) != NULL) {
        log_warning(LOGGER_KERNEL, "El proceso %d ya ha sido finalizado", pid);
        return;
    }

    log_error(LOGGER_KERNEL, "Se esta tratando de finalizar el proceso %d", pid);
    pthread_mutex_lock(&mutex_lista_proceso);
    t_pcb_kernel* pcb = obtener_proceso(pid);
    if(pcb == NULL) {
        pthread_mutex_unlock(&mutex_lista_proceso);
        log_error(LOGGER_KERNEL, "No existe el proceso con PID %d", pid);
        return;
    }

    entra_a_nuevo_estado(pcb, EXIT);

    t_metrica* metrica_new = list_get(pcb->metricas, NEW);
    t_metrica* metrica_ready = list_get(pcb->metricas, READY);
    t_metrica* metrica_exec = list_get(pcb->metricas, EXEC);
    t_metrica* metrica_blocked = list_get(pcb->metricas, BLOCKED);
    t_metrica* metrica_susp_ready = list_get(pcb->metricas, SUSP_READY);
    t_metrica* metrica_susp_blocked = list_get(pcb->metricas, SUSP_BLOCKED);

    log_warning(LOGGER_KERNEL, "## (<%d>) - Métricas de estado: NEW (%d) (%d), READY (%d) (%d), EXEC (%d) (%d), BLOCKED (%d) (%d), SUS_READY (%d) (%d), SUS_BLOCKED (%d) (%d)", 
                pid,
                metrica_new->metrica_estado->cant_entradas,
                metrica_new->metrica_tiempo->tiempo_total,
                metrica_ready->metrica_estado->cant_entradas,
                metrica_ready->metrica_tiempo->tiempo_total,
                metrica_exec->metrica_estado->cant_entradas,
                metrica_exec->metrica_tiempo->tiempo_total,
                metrica_blocked->metrica_estado->cant_entradas,
                metrica_blocked->metrica_tiempo->tiempo_total,
                metrica_susp_ready->metrica_estado->cant_entradas,
                metrica_susp_ready->metrica_tiempo->tiempo_total,
                metrica_susp_blocked->metrica_estado->cant_entradas,
                metrica_susp_blocked->metrica_tiempo->tiempo_total
    );

    limpiar_proceso(pcb);

    pthread_mutex_unlock(&mutex_lista_proceso);

    enviar_proceso_finalizado(socket_memoria, pid);

    sem_wait(&sem_liberar_espacio);

    pthread_mutex_lock(&mutex_mensaje); 
    if(rta_liberar_espacio == 1) {
        log_info(LOGGER_KERNEL, "## (<%d>) - Finaliza el proceso", pid);
        list_add(lista_terminados, &pid);
    } else {
        log_error(LOGGER_KERNEL, "Error al finalizar el proceso %d", pid);
    }
    rta_liberar_espacio = 0;
    pthread_mutex_unlock(&mutex_mensaje);

    intentar_inicializar_proceso_new(false);
}

void syscall_io(t_syscall_io* pcb_io) {
    t_io* io = obtener_io_para_ejecutar(pcb_io->nombre_io);

    if(io == NULL) {
        log_warning(LOGGER_KERNEL, "NO existe una IO con ese nombre");
        exit_proc(pcb_io->pid);
        return;
    }

    t_pcb_kernel* pcb = obtener_proceso(pcb_io->pid);

    if(io->esta_ocupada) {
        list_add(io->bloqueados, pcb_io);
        
        pthread_mutex_lock(&mutex_cola_blocked);
        list_add(cola_blocked, pcb);
        pthread_mutex_unlock(&mutex_cola_blocked);

        empezar_contador_suspension(pcb_io->pid, io);
        entra_a_nuevo_estado(pcb, BLOCKED);
        log_info(LOGGER_KERNEL, "IO %s ocupada, se queda bloqueado", pcb_io->nombre_io);
    } else {
        pthread_mutex_lock(&mutex_cola_blocked);
        list_add(cola_blocked, pcb);
        pthread_mutex_unlock(&mutex_cola_blocked);

        empezar_contador_suspension(pcb_io->pid, io);
        entra_a_nuevo_estado(pcb, BLOCKED);

        io->esta_ocupada = true;
        io->pid_ejecutado = pcb_io->pid;
        enviar_peticion_io(io->socket, PETICION_IO, pcb_io->pid, pcb_io->milisegundos);


        log_warning(LOGGER_KERNEL, "## (<%d>) - Bloqueado por IO: <%s>", pcb_io->pid, io->nombre);
        
        free(pcb_io->nombre_io);
        free(pcb_io);
    }
}
 
t_io* obtener_io(char* nombre, int socket) {
    for(int i=0; i < list_size(lista_ios); i++) {
        t_io* io_act = list_get(lista_ios, i);
        if(strcmp(io_act->nombre, nombre) == 0 && io_act->socket == socket) {
            return io_act;
        }
    }
    return NULL;
}

t_io* obtener_io_para_ejecutar(char* nombre) {
    t_list* ios_mismo_nombre = list_create();

    // Filtramos todas las IOs que tengan el nombre buscado
    for(int i = 0; i < list_size(lista_ios); i++) {
        t_io* io = list_get(lista_ios, i);
        if(strcmp(io->nombre, nombre) == 0) {
            list_add(ios_mismo_nombre, io);
        }
    }

    if(list_is_empty(ios_mismo_nombre)) {
        list_destroy(ios_mismo_nombre);
        return NULL;
    }

    if(aux_io + 1 >= list_size(ios_mismo_nombre)) {
        aux_io = 0;
    } else {
        aux_io ++;
    }

    t_io* io_retornar = list_get(ios_mismo_nombre, aux_io);
    list_destroy(ios_mismo_nombre);
    return io_retornar;
}

t_pcb_kernel* obtener_proceso(uint32_t pid) {
    t_pcb_kernel* pcb = NULL;
    int c = 0;
    for(int i=0; i < list_size(lista_procesos); i++) {
        t_pcb_kernel* pcb_act = list_get(lista_procesos, i);        
        if(pcb_act->pid == pid) {
            pcb = pcb_act;
            c++;
        }
    }
    return pcb;
}

void empezar_contador_suspension(uint32_t pid, t_io* io) {
    pthread_t hilo_temporizador;
    t_temporizador* temp = malloc(sizeof(t_temporizador));
    temp->pid = pid;
    temp->nombre_io = strdup(io->nombre);
    temp->socket = io->socket;

    if(pthread_create(&hilo_temporizador, NULL, ejecutar_temporizador, (void*)temp) != 0) {
        log_error(LOGGER_KERNEL, "Error al hacer el hilo temporizador");
        return;
    }

    pthread_detach(hilo_temporizador);
}

void* ejecutar_temporizador(void* args) {
    t_temporizador* temp = (t_temporizador*) args;
    usleep(TIEMPO_SUSPENSION * 1000);

    if(esta_blockeado(temp->pid)) {
        mover_a_suspend_blocked(temp->pid);
    }

    free(temp->nombre_io);
    free(temp);
    return NULL;
}

bool esta_blockeado(uint32_t pid) {
    for(int i=0; i < list_size(cola_blocked); i++){
        t_pcb_kernel* pcb = list_get(cola_blocked, i);
        if(pcb->pid == pid) {
            return true;
        }
    }
    return false;
}

void mover_a_suspend_blocked(uint32_t pid){
    for(int i=0; i < list_size(cola_blocked) ; i++){
        t_pcb_kernel* pcb = list_get(cola_blocked, i);
        if(pcb->pid == pid) {
            list_remove(cola_blocked, i);

            sale_del_estado(pcb, BLOCKED);

            list_add(cola_sus_blocked, pcb);
            
            entra_a_nuevo_estado(pcb, SUSP_BLOCKED);

            log_info(LOGGER_KERNEL, "El proceso %d entro a SUSP_BLOCKED", pid);
                
            enviar_sus_blocked(socket_memoria, pid);

            sem_wait(&sem_liberar_espacio);
            pthread_mutex_lock(&mutex_mensaje);
            if(rta_liberar_espacio == 0){
                log_error(LOGGER_KERNEL, "Error al liberar el espacio");
                pthread_mutex_unlock(&mutex_mensaje);
                return;
            }
            
            rta_liberar_espacio = 0;
            pthread_mutex_unlock(&mutex_mensaje);

            log_info(LOGGER_KERNEL, "Se esta tratando de inicializar");
            intentar_inicializar_proceso_new(false);
        }
    }
}

int manejar_fin_io(uint32_t pid, t_io* io) {
    for(int i=0; i < list_size(cola_sus_blocked); i++){

        t_pcb_kernel* pcb = list_get(cola_sus_blocked, i);
        if(pcb->pid == pid) {
            
            list_remove(cola_sus_blocked, i);

            sale_del_estado(pcb, SUSP_BLOCKED);

            list_add(cola_sus_ready, pcb);

            entra_a_nuevo_estado(pcb, SUSP_READY);

            ejecutar_io_pcb_bloqueado(io);

            return intentar_inicializar_proceso_new(true);
        }
    }
    
    for(int i=0; i < list_size(cola_blocked); i++){

        t_pcb_kernel* pcb = list_get(cola_blocked, i);
        if(pcb->pid == pid) {
            list_remove(cola_blocked, i);

            sale_del_estado(pcb, BLOCKED);
    
            list_add(cola_ready, pcb);
    
            entra_a_nuevo_estado(pcb, READY);

            log_warning(LOGGER_KERNEL, "## (<%d>) finalizó IO y pasa a READY", pid);

            manejar_srt(pcb);

            ejecutar_io_pcb_bloqueado(io);

            // if(esperando_fin_io) {
            //     esperando_fin_io = false;
            //     sem_post(&sem_io);
            // }
        
            return -1;
        }
    }

    return -1;
}

// VER SI FINALIZA UNA IO NO SE TIENE QUE EJCUTAR AUTOMATICAMENTE EL BLOQUEADO
void ejecutar_io_pcb_bloqueado(t_io* io) {
    if(list_size(io->bloqueados) > 0) {
        t_syscall_io* pcb_bloqueado = list_remove(io->bloqueados, 0);

        log_info(LOGGER_KERNEL, "El proceso %d pasa a ejecutar la IO %s", pcb_bloqueado->pid, io->nombre);
        io->pid_ejecutado = pcb_bloqueado->pid;
        enviar_peticion_io(io->socket, PETICION_IO, pcb_bloqueado->pid, pcb_bloqueado->milisegundos);

        empezar_contador_suspension(pcb_bloqueado->pid, io);
        log_info(LOGGER_KERNEL, "Se va a mimir");
    } else{
        io->esta_ocupada = false;
        io->pid_ejecutado = UINT32_MAX;
        log_info(LOGGER_KERNEL, "La IO %s se libera", io->nombre);
    }
}

void dump_memory(t_pcb_kernel* pcb) {
    enviar_dump_memory(socket_memoria, pcb);

    sem_wait(&sem_dump_memory);
    pthread_mutex_lock(&mutex_mensaje);
    if(rta_dump_memory == 1) {
        rta_dump_memory = 0;
        pthread_mutex_unlock(&mutex_mensaje);

        log_info(LOGGER_KERNEL, "Dump de memoria realizado correctamente");
        mover_a_ready(pcb);
    } else {
        rta_dump_memory = 0;
        pthread_mutex_unlock(&mutex_mensaje);

        log_error(LOGGER_KERNEL, "Error al realizar el dump de memoria");
        exit_proc(pcb->pid);
    }
}

void eliminar_io(int socket) {
    pthread_mutex_lock(&mutex_lista_ios);
    log_info(LOGGER_KERNEL, "Eliminando IO con socket %d", socket);
    for(int i = 0; i < list_size(lista_ios); i++) {
        t_io* io = list_get(lista_ios, i);

        if(io->pid_ejecutado != UINT32_MAX) {
            log_info(LOGGER_KERNEL, "El proceso %d se elimina por desconexión de IO", io->pid_ejecutado);
            exit_proc(io->pid_ejecutado);
        }

        if(io->socket == socket) {
            log_info(LOGGER_KERNEL, "Se elimina la IO %s", io->nombre);
            if(list_size(io->bloqueados) > 0) {
                log_warning(LOGGER_KERNEL, "La IO %s tiene procesos bloqueados, se eliminarán", io->nombre);
                for(int j = 0; j < list_size(io->bloqueados); j++) {
                    t_pcb_kernel* pcb_bloqueado = list_get(io->bloqueados, j);
                    log_info(LOGGER_KERNEL, "El proceso %d se elimina por desconexión de IO", pcb_bloqueado->pid);
                    exit_proc(pcb_bloqueado->pid);
                }
            }

            list_remove(lista_ios, i);
            free(io->nombre);
            free(io);
            pthread_mutex_unlock(&mutex_lista_ios);
            return;
        }
    }
    pthread_mutex_unlock(&mutex_lista_ios);
}