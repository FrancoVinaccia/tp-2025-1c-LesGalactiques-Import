#ifndef CPU_H_
#define CPU_H_

extern pthread_t hilo_com_dispatch_kernel;
extern pthread_t hilo_com_interrupt_kernel;
extern pthread_t hilo_com_memoria;

extern t_log* LOGGER_CPU;
extern t_config* CONFIG_CPU;

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_KERNEL;
extern char* PUERTO_KERNEL_DISPATCH;
extern char* PUERTO_KERNEL_INTERRUPT;
extern int ENTRADAS_TLB;
extern char* REEMPLAZO_TLB;
extern int ENTRADAS_CACHE;
extern char* REEMPLAZO_CACHE;
extern int RETARDO_CACHE;
extern char* LOG_LEVEL;
extern char* IP_CPU;

extern int socket_dispatch_kernel;
extern int socket_interrupt_kernel;
extern int socket_memoria;

extern pthread_mutex_t mutex_syscall;
extern pthread_mutex_t mutex_respuesta;
extern pthread_mutex_t mutex_interrupcion;

extern sem_t sem_instruccion;
extern sem_t sem_marco;
extern sem_t sem_contenido;

typedef struct {
    uint32_t pid;
    int pc;
} t_pcb_cpu;

typedef struct {
    char* nombre;
    char* param1;
    char* param2;
} t_instruccion;

extern t_instruccion* inst_actual;

extern char* nombre_cpu;

extern bool cpu_terminada;

extern uint32_t pid_ejecutando;

// Manejo TLB
extern t_list* tlb;
extern uint32_t marco_recibido;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    uint32_t marco;
    time_t ultimo_acceso;
    time_t tiempo_entrada;
    // bool valida; 
} t_entrada_tlb;

typedef struct {
    uint32_t nro_pag;
    uint32_t* entradas_por_nivel;
    uint32_t desplazamiento;
} t_direccion_logica;

// Manejo Cache
extern t_list* cache;
extern char* contenido_recibido;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    char* contenido;
    int bit_modificado;
    int bit_uso;
} t_entrada_cache;

void inicializar_config(char*);
void iniciar_conexiones();
void iniciar_cpu();
void* manejar_comunicaciones_dispatch();
void* manejar_comunicaciones_interrupt();
void* manejar_comunicaciones_memoria();
void manejar_comu_interrupt();
void manejar_comu_dispatch();
void manejar_comu_memoria();

void destruir_semaforos_y_mutexs();
void terminar_cpu();

#endif //CPU_H_