#include "include/gestor.h"

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;
t_list* cola_blocked;
t_list* cola_sus_blocked;
t_list* cola_sus_ready;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_blocked;
pthread_mutex_t mutex_cola_exec;
pthread_mutex_t mutex_cola_sus_ready;
pthread_mutex_t mutex_lista_proceso;
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_pid;

uint32_t pid_actual = 0;

t_pcb_kernel* crear_proceso(char* path, int tamanio) {
    t_pcb_kernel* pcb = malloc(sizeof(t_pcb_kernel));

    pcb->pid = asignar_pid();
    pcb->pc = 0;
    pcb->metricas = list_create();
    t_list* lista_metricas = iniciar_metricas_proceso();
    pcb->metricas = lista_metricas;
    pcb->tamanio = tamanio;

    pcb->path = strdup(path);
    pcb->path = path;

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

// t_list* iniciar_metricas_proceso() {
//     t_list* lista = list_create();

//     for(int i=0; i <= 5; i++) {
//         t_metrica* metrica = malloc(sizeof(t_metrica));

//         t_metrica_estado* metrica_estado = malloc(sizeof(t_metrica_estado));
//         metrica_estado->estado = i;
//         metrica_estado->cant_entradas = 0;

//         t_metrica_tiempo* metrica_tiempo = malloc(sizeof(t_metrica_tiempo));
//         metrica_tiempo->estado = i;
//         metrica_tiempo->tiempo_total = 0.0;
//         metrica_tiempo->tiempo_inicial = 0.0;
//         metrica_tiempo->tiempo_total = 0.0;

//         metrica->metrica_estado = metrica_estado;
//         metrica->metrica_tiempo = metrica_tiempo;

//         list_add(lista, metrica);
//     }

//     return lista;
// }

t_list* iniciar_metricas_proceso() {
    t_list* lista = list_create();
    if (!lista) return NULL;

    // Iteramos para cada estado del enum
    for(int i = NEW; i <= SUSP_BLOCKED; i++) {
        t_metrica* metrica = malloc(sizeof(t_metrica));
        if (!metrica) {
            list_destroy_and_destroy_elements(lista, free_metrica);
            return NULL;
        }

        t_metrica_estado* metrica_estado = malloc(sizeof(t_metrica_estado));
        t_metrica_tiempo* metrica_tiempo = malloc(sizeof(t_metrica_tiempo));
        
        if (!metrica_estado || !metrica_tiempo) {
            free(metrica_estado);
            free(metrica_tiempo);
            free(metrica);
            list_destroy_and_destroy_elements(lista, free_metrica);
            return NULL;
        }

        // Inicialización correcta de valores
        metrica_estado->estado = i;
        metrica_estado->cant_entradas = 0;

        metrica_tiempo->estado = i;
        metrica_tiempo->tiempo_total = 0.0;
        metrica_tiempo->tiempo_inicial = 0.0;
        metrica_tiempo->tiempo_final = 0.0;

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
        pthread_mutex_lock(&mutex_cola_new);
        eliminar_pcb_lista(cola_new, pcb->pid);
        pthread_mutex_unlock(&mutex_cola_new);

        sale_del_estado(pcb, NEW);

        // detener_contador(pcb, NEW)
        // !!!! EL TEMA DEL TIEMPO SE PUEDE USAR TOMANDO EL TIEMPO DE LOS LOGGERS !!!!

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

    log_info(LOGGER_KERNEL, "Proceso %d movido a READY", pcb->pid);
}

void eliminar_pcb_lista(t_list *lista, uint32_t pid) {
    for(int i=0; i < list_size(lista); i++) {
        t_pcb_kernel* pcb_actual = list_get(lista, i);
        if(pcb_actual->pid == pid){
            list_remove(lista, i);
            return;
        }
    }
}

void intentar_mover_a_execute() {
    pthread_mutex_lock(&mutex_lista_cpus);
    t_cpus* cpu_libre = obtener_cpu_libre();
    pthread_mutex_unlock(&mutex_lista_cpus);

    if(cpu_libre == NULL) {
        log_info(LOGGER_KERNEL, "CPUs ocupadas, no se puede mover un proceso a EXECUTE");
        return;
    }

    
    if(verificar_colas()) {
        log_warning(LOGGER_KERNEL, "No hay procesos en READY ni ejecutandose");
        log_warning(LOGGER_KERNEL, "Pero hay al menos uno bloqueado por IO, se esperara a que termine");
        esperando_fin_io = true;
        sem_wait(&sem_io);
    }

    t_pcb_kernel* pcb = obtener_proceso_por_algoritmo();
    if(pcb == NULL) {
        log_info(LOGGER_KERNEL, "No hay procesos en READY para mover a EXECUTE");
        log_info(LOGGER_KERNEL, "Se termina la ejecucion del programa");
        //terminar_kernel();
        return;
    }

    ejecutar_proceso(cpu_libre, pcb);
}

// si cola_blocked = 0 => lista de bloqueados por ios = 0
// lista de bloqueados por ios = 0 no asegura que no haya procesos en cola_blocked
bool verificar_colas() {
    return list_size(cola_exec) == 0 && list_size(cola_ready) == 0 && (list_size(cola_blocked) != 0 || list_size(cola_sus_blocked) != 0);
}

t_cpus* obtener_cpu_libre() {
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        if(!cpu->esta_ocpuada) {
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
        return obtener_proceso_srt();
    }
    return NULL;
}

void ejecutar_proceso(t_cpus* cpu_libre, t_pcb_kernel* pcb) {
    pthread_mutex_lock(&mutex_cola_ready);
    eliminar_pcb_lista(cola_ready, pcb->pid);
    pthread_mutex_unlock(&mutex_cola_ready);

    sale_del_estado(pcb, READY);

    pthread_mutex_lock(&mutex_cola_exec);
    list_add(cola_exec, pcb);
    pthread_mutex_unlock(&mutex_cola_exec);

    pthread_mutex_lock(&mutex_lista_cpus);
    modificar_estado_cpu(cpu_libre, pcb->pid);
    pthread_mutex_unlock(&mutex_lista_cpus);

    enviar_proceso_cpu(cpu_libre->socket_cpu_dispatch, pcb);

    entra_a_nuevo_estado(pcb, EXEC);
    log_warning(LOGGER_KERNEL, "El proceso %d se ejecuta en la cpu %s", pcb->pid, cpu_libre->nombre);
}

void modificar_estado_cpu(t_cpus* cpu_libre, uint32_t pid) {
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu_act = list_get(lista_cpus, i);
        if (strcmp(cpu_act->nombre, cpu_libre->nombre) == 0) {
            cpu_act->esta_ocpuada = true;
            cpu_act->pid_ejecutado = pid;
            log_info(LOGGER_KERNEL, "Se marco como ocupada a la cpu %s", cpu_act->nombre);
            return;
        }
    }
}

void marcar_cpu_libre(int socket_cliente) {
    pthread_mutex_lock(&mutex_lista_cpus);
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        if(cpu->socket_cpu_dispatch == socket_cliente) {
            cpu->esta_ocpuada = false;
            log_info(LOGGER_KERNEL, "Se marco como libre a la cpu %s", cpu->nombre);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);
}

// ALGORITMO COLA NEW
void intentar_inicializar_proceso_new() {
    pthread_mutex_lock(&mutex_cola_sus_ready);
    pthread_mutex_lock(&mutex_cola_new);

    if(!list_is_empty(cola_new) || !list_is_empty(cola_sus_ready)) {

        t_pcb_kernel* pcb_actual = obtener_proceso_new();
        if(pcb_actual == NULL) {
            log_info(LOGGER_KERNEL, "No hay procesos para inicialziar");
            pthread_mutex_unlock(&mutex_cola_new);
            pthread_mutex_unlock(&mutex_cola_sus_ready);
            return;
        }

        pthread_mutex_unlock(&mutex_cola_new);
        pthread_mutex_unlock(&mutex_cola_sus_ready);

        if(inicializar_proceso(pcb_actual) == 0) {
            log_warning(LOGGER_KERNEL, "No hay espacio suficiente en memoria");
        }

        if(esperando_fin_io) {
            esperando_fin_io = false;
            sem_post(&sem_io);
        } else {
            intentar_mover_a_execute();
        }

    } else {
        pthread_mutex_unlock(&mutex_cola_new);
        pthread_mutex_unlock(&mutex_cola_sus_ready);
        intentar_mover_a_execute();
    }

}

t_pcb_kernel* obtener_proceso_new() {
    if (strcmp(ALGORITMO_COLA_NEW, "FIFO") == 0) {
        if(list_size(cola_sus_ready) > 0) {
            return list_remove(cola_sus_ready, 0);
        } else if (list_size(cola_new) > 0) {
            return list_remove(cola_new, 0);
        }
    }
    return NULL;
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

t_pcb_kernel* obtener_proceso_sjf() {
    return NULL;
}

t_pcb_kernel* obtener_proceso_srt() {
    return NULL;
}

// Metricas de Tiempo
void entra_a_nuevo_estado(t_pcb_kernel* pcb, t_estado estado) {
    t_metrica* metrica = list_get(pcb->metricas, estado);

    metrica->metrica_estado->cant_entradas++;
    metrica->metrica_tiempo->tiempo_inicial = obtener_tiempo_actual();
}

void sale_del_estado(t_pcb_kernel* pcb, t_estado estado) {
    t_metrica* metrica = list_get(pcb->metricas, estado);

    metrica->metrica_tiempo->tiempo_final = obtener_tiempo_actual();
    double dif = calcular_dif_tiempos(metrica->metrica_tiempo->tiempo_inicial, metrica->metrica_tiempo->tiempo_final);
    metrica->metrica_tiempo->tiempo_total += dif;
}

double obtener_tiempo_actual() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1e6;
}

double calcular_dif_tiempos(double tiempo_inicial, double tiempo_final) {
    return tiempo_final - tiempo_inicial;
}
