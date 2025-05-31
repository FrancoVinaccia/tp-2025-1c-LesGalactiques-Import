#ifndef IO_H_
#define IO_H_

extern pthread_t hilo_comu_kernel;

extern t_log* LOGGER_IO;
extern t_config* CONFIG_IO;

extern char* IP_KERNEL;
extern char* PUERTO_KERNEL;
extern char* LOG_LEVEL;

extern int socket_kernel;

extern char* nombre_io;
extern bool esta_ocupado;

extern bool io_terminada;
typedef struct {
    uint32_t pid;
    int tiempo_usleep;
} t_pcb_io;

void inicializar_config(char*);
void iniciar_conexiones(char*);
void* manejar_comunicaciones_kernel();
void manejar_comu_kernel();

void terminar_io();

#endif //IO_H_