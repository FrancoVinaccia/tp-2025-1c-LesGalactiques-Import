#ifndef KERNEL_H_
#define KERNEL_H_

extern pthread_t hilo_com_memoria;
extern pthread_t hilo_server_dispatch;
extern pthread_t hilo_server_interrupt;
extern pthread_t hilo_server_io;

extern t_log* LOGGER_KERNEL;
extern t_config* CONFIG_KERNEL;

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;
extern char* ALGORITMO_PLANIFICACION;
extern char* ALGORITMO_COLA_NEW;
extern int ALFA;
extern int ESTIMACION_INICIAL;
extern int TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;
extern char* IP_KERNEL;

extern int socket_memoria;
extern int socket_dispatch;
extern int socket_interrupt;
extern int socket_io;
extern int socket_server_dispatch;
extern int socket_server_interrupt;
extern int socket_server_io;

extern sem_t sem_io;
extern sem_t sem_cpu;
extern sem_t sem_respuesta_io;
extern sem_t sem_handshake_cpu;
extern sem_t sem_espacio_memoria;
extern sem_t sem_liberar_espacio;
extern sem_t sem_dump_memory;
extern sem_t sem_interrupcion;

extern pthread_mutex_t mutex_mensaje;
extern pthread_mutex_t mutex_cpu_actual;
extern pthread_mutex_t mutex_lista_ios;

extern t_list* lista_cpus;
extern t_list* lista_procesos;
extern t_list* lista_ios;

extern int cant_cpus;

extern bool general;

typedef struct {
    char* nombre;
    int socket_cpu_dispatch;
    int socket_cpu_interrupt;
    bool esta_ocupada;
    uint32_t pid_ejecutado;
    pthread_mutex_t mutex_cpu;
} t_cpus;

typedef struct {
    char* nombre;
    bool esta_ocupada;
    uint32_t pid_ejecutado;
    t_list* bloqueados;
    int socket;
} t_io;

typedef struct {
    uint32_t pid;
    char* nombre_io;
    int socket;
} t_temporizador;

typedef struct {
    uint32_t pid;
    char* nombre_io;
} t_proceso_levantado;

extern t_cpus* cpu_actual;
extern int rta_proceso_memoria;
extern int rta_liberar_espacio;
extern int rta_dump_memory;
extern bool esperando_fin_io;
extern int rta_interrupcion;

extern bool kernel_terminado;
extern bool general;

typedef struct {
    t_estado estado;
    int cant_entradas;
} t_metrica_estado;

typedef struct {
    t_estado estado;
    uint32_t tiempo_total;
    uint32_t tiempo_inicial;
    uint32_t tiempo_final;
} t_metrica_tiempo;

typedef struct {
    t_metrica_estado* metrica_estado;
    t_metrica_tiempo* metrica_tiempo;
} t_metrica;

typedef struct{
    uint32_t pid;
    int pc;
    t_estado estado;
    t_list* metricas;
    int tamanio;
    char* path;
    uint32_t tiempo_ejecucion_anterior;
    uint32_t estimacion;

    bool fue_desalojado;
    uint32_t estimacion_restante;
} t_pcb_kernel;

typedef struct {
    uint32_t pid;
    int pc;
    char* path;
    int tamanio;
} t_init_proc;

typedef struct {
    uint32_t pid;
    int pc;
    char* nombre_io;
    int milisegundos;
} t_syscall_io;

typedef struct {
    uint32_t pid;
    int pc;
} t_memory_dump;

void inicializar_config(char*);
void iniciar_conexiones();
void iniciar_kernel();
void* manejar_comunicaciones_memoria();
void* escuchar_dispatch();
void* escuchar_interrupt();
void* escuchar_io();
int server_escuchar(char*, int);
void crear_hilo_para_respuesta(int);
void* procesar_mensajes_respuestas(void*);
void manejar_comu_memoria();
void* procesar_conexion_kernel(void*);
void* procesar_conexion_dispatch(void*);
void* procesar_conexion_interrupt(void*);
void* procesar_conexion_io(void*);

void enviar_desconexiones();
void limpiar_proceso(t_pcb_kernel*);
void destruir_semaforos_y_mutexs();
void limpiar_y_destruir_listas();
void limpiar_y_destruir_colas();
void terminar_kernel();

#endif /* KERNEL_H_ */