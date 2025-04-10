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
extern char* IP_MEMORIA;

extern int socket_kernel;
extern int socket_cpu;
extern int socket_server;

void inicializar_config(char*);
void iniciar_conexiones();
void* escuchar_memoria();
int server_escuchar();
void* procesar_conexion_memoria(void*);

#endif //MEMORIA_H_