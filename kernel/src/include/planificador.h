#ifndef PLANIFICADOR_H_
#define PLANIFICADOR_H_

extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_exec;
extern t_list* cola_blocked;
extern t_list* cola_exit;
extern t_list* cola_sus_blocked;
extern t_list* cola_sus_ready;

extern pthread_mutex_t mutex_colas;
extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_blocked;
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_exec;
extern pthread_mutex_t mutex_cola_sus_ready;
extern pthread_mutex_t mutex_lista_proceso;
extern pthread_mutex_t mutex_lista_cpus;
extern pthread_mutex_t mutex_pid;

extern pthread_mutex_t mutex_srt;

extern uint32_t pid_actual;
extern bool hubo_desalojo;

int eliminar_pcb_lista(t_list *, uint32_t );
void mover_a_ready(t_pcb_kernel*);
void entra_a_nuevo_estado(t_pcb_kernel*, t_estado);
void sale_del_estado(t_pcb_kernel*, t_estado);
void aumentar_metrica(t_pcb_kernel*, t_estado);
uint32_t asignar_pid();
t_list* iniciar_metricas_proceso();
int inicializar_proceso(t_pcb_kernel*);
t_pcb_kernel* crear_proceso(char*, int);
void intentar_mover_a_execute();
bool verificar_colas();
t_cpus* obtener_cpu_libre();
t_pcb_kernel* obtener_proceso_por_algoritmo();
void ejecutar_proceso(t_cpus*, t_pcb_kernel*);
void modificar_estado_cpu(t_cpus*, uint32_t);
void marcar_cpu_libre(int);
int intentar_inicializar_proceso_new(bool);
uint32_t obtener_tiempo_actual();
uint32_t calcular_dif_tiempos();
t_cpus* manejar_interrupcion_por_desalojo(uint32_t);
void resetear_estimaciones(t_pcb_kernel*);

t_pcb_kernel* obtener_proceso_fifo();
t_pcb_kernel* obtener_proceso_new();
t_pcb_kernel* obtener_proceso_sjf();
t_pcb_kernel* obtener_proceso_pmcp();
uint32_t calcular_estimacion_proxima(uint32_t, uint32_t);
int manejar_srt(t_pcb_kernel*);
void comparar_srt(int, t_pcb_kernel*, t_pcb_kernel*);

bool esta_en_lista(uint32_t, t_list*);

#endif //PLANIFICADOR_H_