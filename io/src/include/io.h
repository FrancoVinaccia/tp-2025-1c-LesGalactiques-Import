#ifndef IO_H_
#define IO_H_

extern pthread_t hilo_comu_kernel;

extern t_log* LOGGER_IO;
extern t_config* CONFIG_IO;

extern char* IP_KERNEL;
extern char* PUERTO_KERNEL;
extern char* LOG_LEVEL;

extern int socket_kernel;

void inicializar_config(char*);
void iniciar_conexiones(char*);
void* manejar_comunicaciones_kernel();
void manejar_comu_kernel();

#endif //IO_H_