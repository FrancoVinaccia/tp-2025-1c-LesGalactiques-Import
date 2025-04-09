#include "kernel/src/include/gestor.h"

pthread_t server_cpu;
pthread_t server_io;

t_log* LOGGER_KERNEL;
t_config* CONFIG_KERNEL;

char* IP_MEMORIA;
int PUERTO_MEMORIA;
int PUERTO_ESCUCHA_DISPATCH;
int PUERTO_ESCUCHA_INTERRUPT;
int PUERTO_ESCUCHA_IO;
char* ALGORITMO_PLANIFICACION;
char* ALGORITMO_COLA_NEW;
int TIEMPO_SUSPENSION;
char* LOG_LEVEL;

int socket_memoria;
int socket_dispatch;
int socket_interrupt;
int socket_io;
int socket_server_dispatch;
int socket_server_interrupt;
int socket_server_io;

int main(int argc, char* argv[]) {

    inicializar_config("kernel");
    log_info(LOGGER_KERNEL, "Iniciando KERNEL \n");
    
    return 0;
}

void inicializar_config(char* arg){
    char config_path[256];
    strcpy(config_path, "../configs/");
    strcat(config_path, arg);
    strcat(config_path, ".config");

    LOGGER_KERNEL = iniciar_logger("kernel.log", "KERNEL");
    CONFIG_KERNEL = iniciar_config(config_path, "KERNEL");
    
    IP_MEMORIA = config_get_string_value(CONFIG_KERNEL, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(CONFIG_KERNEL, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_int_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_int_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_INTERRUPT)");
    PUERTO_ESCUCHA_IO = config_get_int_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_PLANIFICACION");
    ALGORITMO_COLA_NEW = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_COLA_NEW");
    TIEMPO_SUSPENSION = config_get_int_value(CONFIG_KERNEL,"TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(CONFIG_KERNEL, "LOG_LEVEL");
}

void iniciar_conexiones() {

}