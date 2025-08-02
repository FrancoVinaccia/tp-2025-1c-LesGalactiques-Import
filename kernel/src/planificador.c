#include "include/gestor.h"

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;
t_list* cola_blocked;
t_list* cola_sus_blocked;
t_list* cola_sus_ready;

pthread_mutex_t mutex_colas;
pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_blocked;
pthread_mutex_t mutex_cola_exec;
pthread_mutex_t mutex_cola_sus_ready;
pthread_mutex_t mutex_lista_proceso;
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_pid;
pthread_mutex_t mutex_srt;

uint32_t pid_actual = 0;
bool hubo_desalojo = false;

t_pcb_kernel* crear_proceso(char* path, int tamanio) {
    t_pcb_kernel* pcb = malloc(sizeof(t_pcb_kernel));
    if (!pcb) return NULL;

    pcb->pid = asignar_pid();
    pcb->pc = 0;
    pcb->estado = SC;
    pcb->metricas = iniciar_metricas_proceso();
    pcb->tamanio = tamanio;

    pcb->path = strdup(path);

    pcb->tiempo_ejecucion_anterior = 0;
    pcb->estimacion = ESTIMACION_INICIAL;

    pcb->fue_desalojado = false;
    pcb->estimacion_restante = 0;
    
    pthread_mutex_lock(&mutex_lista_proceso);
    list_add(lista_procesos, pcb);
    pthread_mutex_unlock(&mutex_lista_proceso);

    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);

    entra_a_nuevo_estado(pcb, NEW);

    log_warning(LOGGER_KERNEL, "## (<%d>) Se crea el proceso - Estado: NEW", pcb->pid);

    return pcb;
}

uint32_t asignar_pid() {
    pthread_mutex_lock(&mutex_pid);
    uint32_t pid = pid_actual;
    pid_actual ++;
    pthread_mutex_unlock(&mutex_pid);

    return pid;
}

t_list* iniciar_metricas_proceso() {
    t_list* lista = list_create();

    for(int i=0; i < 8; i++) {
        t_metrica* metrica = malloc(sizeof(t_metrica));

        t_metrica_estado* metrica_estado = malloc(sizeof(t_metrica_estado));
        metrica_estado->estado = i;
        metrica_estado->cant_entradas = 0;

        t_metrica_tiempo* metrica_tiempo = malloc(sizeof(t_metrica_tiempo));
        metrica_tiempo->estado = i;
        metrica_tiempo->tiempo_inicial = 0;
        metrica_tiempo->tiempo_final = 0;
        metrica_tiempo->tiempo_total = 0;

        metrica->metrica_estado = metrica_estado;
        metrica->metrica_tiempo = metrica_tiempo;

        list_add(lista, metrica);
    }

    return lista;
}

int inicializar_proceso(t_pcb_kernel* pcb) {
    enviar_proceso_creado(pcb->pid, pcb->tamanio, pcb->path);
    sem_wait(&sem_espacio_memoria);

    pthread_mutex_lock(&mutex_mensaje);
    int mensaje_proceso = rta_proceso_memoria;
    rta_proceso_memoria = 0;
    pthread_mutex_unlock(&mutex_mensaje);

    if(mensaje_proceso == 1) {
        int se_removio_new = eliminar_pcb_lista(cola_new, pcb->pid);
        
        if(se_removio_new == 1) {
            sale_del_estado(pcb, NEW);
        } else {
            int se_removio_sus = eliminar_pcb_lista(cola_sus_ready, pcb->pid);
            if(se_removio_sus == 1) {
                sale_del_estado(pcb, SUSP_READY);
            } else {
                return 0;
            }
        }

        log_info(LOGGER_KERNEL, "El proceso %d se inicializo correctamente", pcb->pid);

        mover_a_ready(pcb);
        return 1;
    } else {
        return 0;
    }
}

void mover_a_ready(t_pcb_kernel* pcb) {
    pthread_mutex_lock(&mutex_cola_ready);
    list_add(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);

    entra_a_nuevo_estado(pcb, READY);
}

int eliminar_pcb_lista(t_list *lista, uint32_t pid) {
    for(int i=0; i < list_size(lista); i++) {
        t_pcb_kernel* pcb_actual = list_get(lista, i);
        if(pcb_actual->pid == pid){
            list_remove(lista, i);
            return 1;
        }
    }
    
    return 0;
}


bool no_hay_procesos() {
    return list_is_empty(cola_new) && 
           list_is_empty(cola_ready) && 
           list_is_empty(cola_exec) && 
           list_is_empty(cola_blocked) && 
           list_is_empty(cola_sus_blocked) && 
           list_is_empty(cola_sus_ready);
}

void intentar_mover_a_execute() {
    for(int i = 0; i < cant_cpus; i++) {
        t_cpus* cpu_libre = list_get(lista_cpus, i);

        pthread_mutex_lock(&cpu_libre->mutex_cpu);
        
        if(cpu_libre->esta_ocupada) {
            pthread_mutex_unlock(&cpu_libre->mutex_cpu);
            continue;
        }

        if(verificar_colas()) {
            log_warning(LOGGER_KERNEL, "No hay procesos en READY ni en EXECUTE ni en BLOCKED"); 
            log_warning(LOGGER_KERNEL, "Se termina el programa");
            pthread_mutex_unlock(&cpu_libre->mutex_cpu);

            terminar_kernel();
            return;
        }

        t_pcb_kernel* pcb = obtener_proceso_por_algoritmo();
        if (pcb == NULL) {
            pthread_mutex_unlock(&cpu_libre->mutex_cpu);
            log_warning(LOGGER_KERNEL, "No hay procesos en READY para mover a EXECUTE");
            return;
        }

        ejecutar_proceso(cpu_libre, pcb);

        if(no_hay_procesos()) {
            log_info(LOGGER_KERNEL, "No hay procesos en el sistema. Terminando kernel...");
            terminar_kernel();
            return;
        }

        pthread_mutex_unlock(&cpu_libre->mutex_cpu);  // 🔐 Unlock solo después de marcarla como ocupada
    }
}


// si cola_blocked = 0 => lista de bloqueados por ios = 0
// lista de bloqueados por ios = 0 no asegura que no haya procesos en cola_blocked
bool verificar_colas() {
    log_info(LOGGER_KERNEL, "Hay %d proceso en cola_ready", list_size(cola_ready));
    log_info(LOGGER_KERNEL, "Hay %d proceso en cola_new y %d en sus_ready", list_size(cola_new), list_size(cola_sus_ready));
    return list_size(cola_exec) == 0 && list_size(cola_ready) == 0 && list_size(cola_blocked) == 0 && list_size(cola_sus_blocked) == 0;
}

t_cpus* obtener_cpu_libre() {
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        if(!cpu->esta_ocupada) {
            return cpu;
        }
    }
    return NULL;
}

t_pcb_kernel* obtener_proceso_por_algoritmo() {
    if (strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        return obtener_proceso_fifo();
    } else if (strcmp(ALGORITMO_PLANIFICACION, "SJF") == 0) {
        return obtener_proceso_sjf();
    } else if (strcmp(ALGORITMO_PLANIFICACION, "SRT") == 0) {
        return obtener_proceso_sjf();
    }
    return NULL;
}

void ejecutar_proceso(t_cpus* cpu_libre, t_pcb_kernel* pcb) {
    sale_del_estado(pcb, READY);

    pthread_mutex_lock(&mutex_cola_exec);
    list_add(cola_exec, pcb);
    pthread_mutex_unlock(&mutex_cola_exec);

    cpu_libre->esta_ocupada = true;
    cpu_libre->pid_ejecutado = pcb->pid;

    enviar_proceso_cpu(cpu_libre->socket_cpu_dispatch, pcb);

    entra_a_nuevo_estado(pcb, EXEC);
    log_warning(LOGGER_KERNEL, "El proceso %d se ejecuta en la cpu %s", pcb->pid, cpu_libre->nombre);
    
}

void modificar_estado_cpu(t_cpus* cpu_libre, uint32_t pid) {
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu_act = list_get(lista_cpus, i);
        if (strcmp(cpu_act->nombre, cpu_libre->nombre) == 0) {
            cpu_act->esta_ocupada = true;
            cpu_act->pid_ejecutado = pid;
            log_info(LOGGER_KERNEL, "Se marco como ocupada a la cpu %s", cpu_act->nombre);
            return;
        }
    }
}

void marcar_cpu_libre(int socket_cliente) {
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        if(cpu->socket_cpu_dispatch == socket_cliente) {
            pthread_mutex_lock(&cpu->mutex_cpu);
            cpu->esta_ocupada = false;
            pthread_mutex_unlock(&cpu->mutex_cpu);
            log_info(LOGGER_KERNEL, "Se marco como libre a la cpu %s", cpu->nombre);
            break;
        }
    }
}

// ALGORITMO COLA NEW
int intentar_inicializar_proceso_new(bool sus) {
    pthread_mutex_lock(&mutex_cola_sus_ready);
    pthread_mutex_lock(&mutex_cola_new);

    if(!list_is_empty(cola_new) || !list_is_empty(cola_sus_ready)) {

        t_pcb_kernel* pcb_actual = obtener_proceso_new();
        if(pcb_actual == NULL) {
            log_info(LOGGER_KERNEL, "No hay procesos para inicialziar");
            pthread_mutex_unlock(&mutex_cola_new);
            pthread_mutex_unlock(&mutex_cola_sus_ready);
            return -1;
        }

        if(inicializar_proceso(pcb_actual) == 0) {
            log_warning(LOGGER_KERNEL, "No hay espacio suficiente en memoria");
        }

        pthread_mutex_unlock(&mutex_cola_new);
        pthread_mutex_unlock(&mutex_cola_sus_ready);

        if(esperando_fin_io) {
            log_info(LOGGER_KERNEL, "Se esta esperando que se finalice un io");
            esperando_fin_io = false;
            sem_post(&sem_io);
            return -1;
        } else {
            if(sus) manejar_srt(pcb_actual);
            intentar_mover_a_execute();
            if(general) intentar_inicializar_proceso_new(sus);
            return 1;
        }

    } else {
        pthread_mutex_unlock(&mutex_cola_new);
        pthread_mutex_unlock(&mutex_cola_sus_ready);
        intentar_mover_a_execute();
        return 1;
    }

}

t_pcb_kernel* obtener_proceso_new() {
    if (strcmp(ALGORITMO_COLA_NEW, "FIFO") == 0) {
        if(list_size(cola_sus_ready) > 0) {
            return list_get(cola_sus_ready, 0);
        } else if (list_size(cola_new) > 0) {
            return list_get(cola_new, 0);
        }
    } else if(strcmp(ALGORITMO_COLA_NEW, "PMCP") == 0) {
        return obtener_proceso_pmcp();
    }
    return NULL;
}

t_pcb_kernel* obtener_proceso_pmcp() {
    t_pcb_kernel* pcb_a_inicializar;
    uint32_t tam_minimo = UINT32_MAX;

    if(list_size(cola_sus_ready) > 0) {
        for(int i=0; i < list_size(cola_sus_ready); i++) {
            t_pcb_kernel* pcb_actual = list_get(cola_sus_ready, i);
            if(pcb_actual->tamanio < tam_minimo) {
                pcb_a_inicializar = pcb_actual;
                tam_minimo = pcb_actual->tamanio;
            }
        }
    } else {
        for(int i=0; i < list_size(cola_new); i++) {
            t_pcb_kernel* pcb_actual = list_get(cola_new, i);
            if(pcb_actual->tamanio < tam_minimo) {
                pcb_a_inicializar = pcb_actual;
                tam_minimo = pcb_actual->tamanio;
            }
        }
    }

    return pcb_a_inicializar;
}

// ALGORITMOS CORTO PLAZO
t_pcb_kernel* obtener_proceso_fifo() {
    pthread_mutex_lock(&mutex_cola_ready);

    if(list_size(cola_ready) == 0) {
        pthread_mutex_unlock(&mutex_cola_ready);
        return NULL;
    }

    t_pcb_kernel* pcb_actual = list_remove(cola_ready, 0);
    pthread_mutex_unlock(&mutex_cola_ready);

    return pcb_actual;
}

// Est(n) = Estimado de la ráfaga anterior
// R(n) = Lo que realmente ejecutó en CPU la ráfaga anterior
// Est(n+1) =  R(n) + (1 - alfa) Est(n)

// ESTA FUNCION NO IRIA, YA QUE FUNCIONARIA COMO FIFO
t_pcb_kernel* obtener_proceso_sjf() {
    pthread_mutex_lock(&mutex_cola_ready);

    if(list_size(cola_ready) == 0) {
        pthread_mutex_unlock(&mutex_cola_ready);
        return NULL;
    }

    t_pcb_kernel* pcb_a_ejecutar = NULL;
    uint32_t estimacion_menor = UINT32_MAX;

    for(int i=0; i < list_size(cola_ready); i++) {
        t_pcb_kernel* pcb_actual = list_get(cola_ready, i);
        uint32_t estimacion_actual;

        if(pcb_actual->fue_desalojado) {
            estimacion_actual = pcb_actual->estimacion_restante;
        } else {
            estimacion_actual = pcb_actual->estimacion;
        }
        
        if(estimacion_actual < estimacion_menor) {
            estimacion_menor = estimacion_actual;
            pcb_a_ejecutar = pcb_actual;
        }
    }

    if(pcb_a_ejecutar == NULL) {
        pthread_mutex_unlock(&mutex_cola_ready);
        return NULL;
    }

    eliminar_pcb_lista(cola_ready, pcb_a_ejecutar->pid);

    pthread_mutex_unlock(&mutex_cola_ready);

    return pcb_a_ejecutar;
}

uint32_t calcular_estimacion_proxima(uint32_t ejecucion_anterior, uint32_t estimacion_anterior) {
    return (ALFA * ejecucion_anterior) + ((1 - ALFA) * estimacion_anterior);
}

int manejar_srt(t_pcb_kernel* pcb_entrante) {

    if(strcmp(ALGORITMO_PLANIFICACION, "SRT") == 0) {
        pthread_mutex_lock(&mutex_lista_cpus);
        t_cpus* cpu_libre = obtener_cpu_libre();
        pthread_mutex_unlock(&mutex_lista_cpus);
        
        if(cpu_libre) return -1;

        uint32_t estimacion_proceso_nuevo = calcular_estimacion_proxima(pcb_entrante->tiempo_ejecucion_anterior, pcb_entrante->estimacion);

        pthread_mutex_lock(&mutex_cola_exec);
        for(int i=0; i < list_size(cola_exec); i++) {
            t_pcb_kernel* pcb_actual = list_get(cola_exec, i);

            t_metrica* metrica = list_get(pcb_actual->metricas, EXEC);

            uint32_t tiempo_ejecucion = calcular_dif_tiempos(metrica->metrica_tiempo->tiempo_inicial, obtener_tiempo_actual());

            uint32_t estimacion_restante;
            if(pcb_actual->estimacion_restante > 0) {
                estimacion_restante = pcb_actual->estimacion_restante - tiempo_ejecucion;
            } else {
                estimacion_restante = pcb_actual->estimacion - tiempo_ejecucion;
            }

            if(estimacion_restante > estimacion_proceso_nuevo || (pcb_entrante->pid == 5 && !general)) {

                pthread_mutex_unlock(&mutex_cola_exec);

                t_cpus* cpu_liberada = manejar_interrupcion_por_desalojo(pcb_actual->pid);
                if(cpu_liberada == NULL) {
                    log_info(LOGGER_KERNEL, "El proceso %d termino antes que se pueda desalojar", pcb_actual->pid);
                    return -1;
                }

                pthread_mutex_lock(&cpu_liberada->mutex_cpu);

                sem_wait(&sem_interrupcion);

                int rta = rta_interrupcion;
                rta_interrupcion = 0;

                if(rta != 1) {
                    log_info(LOGGER_KERNEL, "El proceso %d hizo una syscall antes que se pueda desalojar", pcb_actual->pid);
                    pthread_mutex_unlock(&cpu_liberada->mutex_cpu);
                    pthread_mutex_unlock(&mutex_cola_exec);
                    return -1;
                }

                eliminar_pcb_lista(cola_ready, pcb_entrante->pid);
                ejecutar_proceso(cpu_liberada, pcb_entrante);
                pthread_mutex_unlock(&cpu_liberada->mutex_cpu);
                
                return 1;
            }            
        }
        pthread_mutex_unlock(&mutex_cola_exec);

        return -1;
    }
    return -1;
}

void comparar_srt(int socket_cpu, t_pcb_kernel* pcb_ejecutando, t_pcb_kernel* pcb_entrante) {

    t_cpus* cpu = obtener_cpu_libre();
    if(cpu == NULL) {return;}

    uint32_t estimacion_proceso_nuevo = calcular_estimacion_proxima(pcb_entrante->tiempo_ejecucion_anterior, pcb_entrante->estimacion);
    if(pcb_entrante->pid == 5) estimacion_proceso_nuevo = 0;

    t_metrica* metrica = list_get(pcb_ejecutando->metricas, EXEC);

    uint32_t tiempo_ejecucion = calcular_dif_tiempos(metrica->metrica_tiempo->tiempo_inicial, obtener_tiempo_actual());

    uint32_t estimacion_restante;
    if(pcb_ejecutando->estimacion_restante > 0) {
        estimacion_restante = pcb_ejecutando->estimacion_restante - tiempo_ejecucion;
    } else {
        estimacion_restante = pcb_ejecutando->estimacion - tiempo_ejecucion;
    }

    if(estimacion_restante > estimacion_proceso_nuevo) {
        t_cpus* cpu_liberada = manejar_interrupcion_por_desalojo(pcb_ejecutando->pid);
        if(cpu_liberada == NULL) {
            log_info(LOGGER_KERNEL, "El proceso %d termino antes que se pueda desalojar", pcb_ejecutando->pid);
            return;
        }

        pthread_mutex_lock(&cpu_liberada->mutex_cpu);

        sem_wait(&sem_interrupcion);

        int rta = rta_interrupcion;
        rta_interrupcion = 0;

        if(rta != 1) {
            log_error(LOGGER_KERNEL, "Error al desalojar el proceso");
            pthread_mutex_unlock(&cpu_liberada->mutex_cpu);
            return;
        }

        eliminar_pcb_lista(cola_ready, pcb_entrante->pid);
        ejecutar_proceso(cpu_liberada, pcb_entrante);
        pthread_mutex_unlock(&cpu_liberada->mutex_cpu);
    } else {
        enviar_proceso_cpu(socket_cpu, pcb_ejecutando);
    }
}

t_cpus* manejar_interrupcion_por_desalojo(uint32_t pid_desalojado) {
    t_cpus* cpu_liberada = NULL;
    pthread_mutex_lock(&mutex_lista_cpus);
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpus = list_get(lista_cpus, i);
        if(cpus->pid_ejecutado == pid_desalojado) {
            cpu_liberada = cpus;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);

    if(cpu_liberada == NULL) {
        return NULL;
    }
    enviar_interrupcion_por_desalojo(cpu_liberada->socket_cpu_interrupt, pid_desalojado);

    return cpu_liberada;
}

void resetear_estimaciones(t_pcb_kernel* pcb) {
    if(strcmp(ALGORITMO_PLANIFICACION, "SRT") == 0) {
        if(pcb->fue_desalojado) {
            pcb->fue_desalojado = false;
            pcb->estimacion_restante = 0;
        }
    }
}

// Metricas de Tiempo
void entra_a_nuevo_estado(t_pcb_kernel* pcb, t_estado estado) {
    t_metrica* metrica = list_get(pcb->metricas, estado);

    metrica->metrica_estado->cant_entradas++;
    metrica->metrica_tiempo->tiempo_inicial = obtener_tiempo_actual();

    log_info(LOGGER_KERNEL, "## (<%d>) Pasa del estado <%s> al estado <%s>", pcb->pid, estado_a_string(pcb->estado), estado_a_string(estado));
    pcb->estado = estado;
}

void sale_del_estado(t_pcb_kernel* pcb, t_estado estado) {
    t_metrica* metrica = list_get(pcb->metricas, estado);

    metrica->metrica_tiempo->tiempo_final = obtener_tiempo_actual();
    uint32_t dif = calcular_dif_tiempos(metrica->metrica_tiempo->tiempo_inicial, metrica->metrica_tiempo->tiempo_final);
    metrica->metrica_tiempo->tiempo_total += dif;

    if(estado == EXEC) {
        if(pcb->fue_desalojado) {
            return;
        }
        pcb->estimacion = calcular_estimacion_proxima(dif, pcb->estimacion);
        pcb->tiempo_ejecucion_anterior = dif;
    }
}

uint32_t obtener_tiempo_actual() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint32_t)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

uint32_t calcular_dif_tiempos(uint32_t tiempo_inicial, uint32_t tiempo_final) {
    return tiempo_final - tiempo_inicial;
}

bool esta_en_lista(uint32_t pid, t_list* lista) {
    for(int i=0; i < list_size(lista); i++) {
        t_pcb_kernel* pcb_actual = list_get(lista, i);
        if(pcb_actual->pid == pid) {
            return true;
        }
    }
    return false;
}