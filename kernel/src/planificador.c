#include "include/gestor.h"

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exit;
pthread_mutex_t mutex_cola_exec;
pthread_mutex_t mutex_lista_proceso;

t_pcb_kernel* crear_proceso() {
    t_pcb_kernel* pcb = malloc(sizeof(t_pcb_kernel));

    pcb->pid = asignar_pid();
    pcb->metricas = list_create();
    t_list* lista_metricas = iniciar_metricas_proceso();
    pcb->metricas = lista_metricas;

    pthread_mutex_lock(&mutex_lista_proceso);
    list_add(lista_procesos, pcb);
    pthread_mutex_unlock(&mutex_lista_proceso);

    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);

    return pcb;
}

int inicializar_proceso(t_pcb_kernel* pcb, char* path, int tamanio) {
    enviar_proceso_creado(pcb, path, tamanio);
    sem_wait(&sem_mensaje_memoria);

    pthread_mutex_lock(&mutex_mensaje);
    // mensaje_proceso_memorai = variable global que se asigna en RESPUESTA_PROCESO
    int mensaje_proceso = mensaje_proceso_memoria;
    mensaje_proceso_memoria = 0;
    pthread_mutex_unlock(&mutex_mensaje);

    if(mensaje_proceso == 1) {
        mover_a_ready(pcb);
        // log
        return 1;
    } else {
        // se queda en new
        // log
        return 0;
    }
}

void mover_a_ready(t_pcb_kernel* pcb) {
    pthread_mutex_lock(&mutex_cola_new);
    eliminar_pcb_lista(cola_new, pcb->pid);
    pthread_mutex_unlock(&mutex_cola_new);

    pthread_mutex_lock(&mutex_cola_ready);
    list_add(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);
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