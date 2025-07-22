#ifndef MEMORIA_H_
#define MEMORIA_H_

extern pthread_t hilo_server;

extern t_log* LOGGER_MEMORIA;
extern t_config* CONFIG_MEMORIA;

extern char* PUERTO_ESCUCHA;
extern int TAM_MEMORIA;
extern int TAM_PAGINA;
extern int ENTRADAS_POR_TABLA;
extern int CANTIDAD_NIVELES;
extern int RETARDO_MEMORIA;
extern char* PATH_SWAPFILE;
extern int RETARDO_SWAP;
extern char* LOG_LEVEL;
extern char* DUMP_PATH;
extern char* PATH_INSTRUCCIONES;
extern char* IP_MEMORIA;

extern int socket_kernel;
extern int socket_cpu;
extern int socket_server;

extern pthread_mutex_t mutex_memoria;

extern t_list* lista_procesos;
extern t_list* lista_sus;
extern uint32_t tamanio_disponible;

extern bool memoria_terminada;

void inicializar_config(char*);
void iniciar_conexiones();
void iniciar_memoria();
void* escuchar_memoria();
int server_escuchar();
void* procesar_conexion_memoria(void*);

typedef struct {
    char* nombre;
    char* param1;
    char* param2;
} t_instruccion_memoria;

typedef struct {
    uint32_t pid;
    int tamanio;
    char* path;
    t_list* instrucciones;
    t_list* tabla_multinivel;
    int acceso_tabla;
    int inst_solicitadas;
    int bajadas_swap;
    int subidas_memoria;
    int lecturas;
    int escrituras;
} t_proceso_memoria;

typedef struct {
    uint32_t pid;
    int pc;
} t_pedido_instruccion;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    uint32_t* entradas_tablas;
    uint32_t desplazamiento;
} t_pedido_marco;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
} t_pedido_contenido;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    char* contenido;
} t_tlb_a_actualizar;

typedef struct {
    uint32_t pid;
    int marco;
    char* contenido;
} t_write_mem;

typedef struct {
    uint32_t pid;
    uint32_t nro_pagina;
    uint32_t marco_en_swap;
} t_entrada_swap;

typedef struct {
    t_list* entradas_swap;    // Lista de t_entrada_swap
    t_list* marcos_libres;    // Lista de marcos disponibles en swap
    char* path_swapfile;
    pthread_mutex_t mutex;
    uint32_t proximo_marco_libre;  // Para asignación secuencial
} t_administrador_swap;

extern t_administrador_swap* administrador_swap;

void destruir_semaforos_y_mutexs();
void limpiar_y_destruir_listas();
void terminar_memoria();
void escribir_ips(char* , char* , char* , char* );

#endif //MEMORIA_H_