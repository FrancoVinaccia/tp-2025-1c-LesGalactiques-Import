#ifndef PLANIFICADOR_H_
#define PLANIFICADOR_H_

extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_exec;
extern t_list* cola_exit;

extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_exit;
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_exec;
extern pthread_mutex_t mutex_lista_proceso;

void eliminar_pcb_lista(t_list *, uint32_t );
void mover_a_ready(t_pcb_kernel*);
// TODO
uint32_t asignar_pid();
// TODO
t_list* iniciar_metricas_proceso();
int inicializar_proceso(t_pcb_kernel* , char* , int );
t_pcb_kernel* crear_proceso();

#endif //PLANIFICADOR_H_