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

extern sem_t sem_respuesta_io;
extern sem_t sem_handshake_cpu;
extern sem_t sem_mensaje_memoria;

extern pthread_mutex_t mutex_mensaje;

extern t_list* lista_cpus;
extern t_list* lista_procesos;

typedef struct {
    int id;
    int socket_cpu_dispatch;
    int socket_cpu_interrupt;
    bool esta_ocpuada;
    uint32_t pid_ejecutado;
} t_cpus;

extern t_cpus* cpu_actual;
extern int mensaje_proceso_memoria;
extern int cantidad_cpus;

typedef struct {
    t_estado estado;
    int cant_entradas;
    double tiempo; 
} t_metrica_estado;

typedef struct{
    uint32_t pid;
    t_list* metricas;
} t_pcb_kernel;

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


#endif /* KERNEL_H_ */