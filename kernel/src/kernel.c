#include "include/gestor.h"
/*
pthread_t hilo_server_dispatch;
pthread_t hilo_server_interrupt;
pthread_t hilo_server_io;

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
char* IP_KERNEL;

int socket_memoria;
int socket_dispatch;
int socket_interrupt;
int socket_io;
int socket_server_dispatch;
int socket_server_interrupt;
int socket_server_io;
*/
int main(int argc, char* argv[]){

    inicializar_config("kernel"); //el "kernel" es para caso de ejemplo
    log_info(LOGGER_KERNEL, "Iniciando KERNEL \n");
    
    if (!iniciar_conexiones()) {
        log_error(LOGGER_KERNEL, "No se pudieron establecer las conexiones necesarias.");
        return -1;
    }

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
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_INTERRUPT)");
    PUERTO_ESCUCHA_IO = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_PLANIFICACION");
    ALGORITMO_COLA_NEW = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_COLA_NEW");
    TIEMPO_SUSPENSION = config_get_int_value(CONFIG_KERNEL,"TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(CONFIG_KERNEL, "LOG_LEVEL");

    IP_KERNEL = config_get_string_value(CONFIG_KERNEL, "IP_KERNEL");
}

bool iniciar_conexiones() {
    // Conectar a Memoria
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if(socket_memoria < 0) {
        log_error(LOGGER_KERNEL, "No se pudo conectar con el módulo Memoria");
        return false;
    }
    enviar_handshake(socket_memoria, HANDSHAKE_KERNEL);

    // Servidor Dispatch
    socket_server_dispatch = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, LOGGER_KERNEL, IP_KERNEL, "KERNEL_DISPATCH");
    if (socket_server_dispatch == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Memoria.");
        return false;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s", PUERTO_ESCUCHA_DISPATCH);

    // Servidor Interrupt
    socket_server_interrupt = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, LOGGER_KERNEL, IP_KERNEL, "KERNEL_DISPATCH");
    if (socket_server_interrupt == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Memoria.");
        return false;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s", PUERTO_ESCUCHA_INTERRUPT);

    // Servidor Io
    socket_server_io = iniciar_servidor(PUERTO_ESCUCHA_IO, LOGGER_KERNEL, IP_KERNEL, "KERNEL_DISPATCH");
    if (socket_server_io == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Memoria.");
        return false;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s", PUERTO_ESCUCHA_IO);

    // Iniciar hilos de servidores
    pthread_create(&hilo_server_dispatch, NULL, escuchar_dispatch, NULL);
    pthread_detach(hilo_server_dispatch);

    pthread_create(&hilo_server_interrupt, NULL, escuchar_interrupt, NULL);
    pthread_detach(hilo_server_interrupt);

    pthread_create(&hilo_server_io, NULL, escuchar_io, NULL);
    pthread_detach(hilo_server_io);

    return true;
}

void* escuchar_dispatch() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_dispatch ha iniciado");
    while(server_escuchar("KERNEL_DISPATCH", socket_server_dispatch)) {
        log_info(LOGGER_KERNEL, "Conexion procesada.");
    }
    log_warning(LOGGER_KERNEL, "El servidor de kernel_dispatch termino inesperadamente.");
    return NULL;
}

void* escuchar_interrupt() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_interrupt ha iniciado");
    while(server_escuchar("KERNEL_INTERRUPT", socket_server_interrupt)) {
        log_info(LOGGER_KERNEL, "Conexion procesada.");
    }
    log_warning(LOGGER_KERNEL, "El servidor de kernel_interrupt termino inesperadamente.");
    return NULL;
}

void* escuchar_io() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_interrupt ha iniciado");
    while(server_escuchar("KERNEL_IO", socket_server_io)) {
        log_info(LOGGER_KERNEL, "Conexion procesada.");
    }
    log_warning(LOGGER_KERNEL, "El servidor de kernel_io termino inesperadamente.");
    return NULL;
}

/*----------------------------------------------------------------------------------------------------------------------------*/

// PROBABLEMENTE HAYA PASARLE EL HILO DEL SERVIDOR (DISP, INTRR O IO) A ESTA FUNCION
int server_escuchar(char *server_name, int server_socket) {
    while (1) {
        int cliente_socket = esperar_cliente(server_socket, LOGGER_KERNEL);

        if (cliente_socket == -1) {
            log_warning(LOGGER_KERNEL, "[%s] Error al aceptar conexión. Reintentando...", server_name);
            continue;
        }

        if(server_socket == socket_server_dispatch) {
            socket_dispatch = cliente_socket; 
        } else if(server_socket == socket_server_interrupt) {
            socket_interrupt = cliente_socket;
        } else if(server_socket == socket_server_io) {
            socket_io = cliente_socket;
        } else{
            log_error(LOGGER_KERNEL, "SOCKET DESCONOCIDO");
        }

        pthread_t hilo_cliente;
        t_procesar_conexion_args *args = malloc(sizeof(t_procesar_conexion_args));
        if (!args) {
            log_error(LOGGER_KERNEL, "[%s] Error al asignar memoria para las conexiones.", server_name);
            close(cliente_socket);
            continue;
        }

        args->log = LOGGER_KERNEL;
        args->fd = cliente_socket;
        args->server_name = strdup(server_name);

        if (pthread_create(&hilo_cliente, NULL, procesar_conexion_kernel, (void*)args) != 0) {
            log_error(LOGGER_KERNEL, "[%s] Error al crear hilo para cliente.", server_name);
            
            free(args);
            close(cliente_socket);
            continue;
        }

        pthread_detach(hilo_cliente);
        log_info(LOGGER_KERNEL, "[%s] Hilo creado para procesar la conexión.", server_name);
    }
    return 0; // Este punto no se alcanza debido al ciclo infinito.
}

void* procesar_conexion_kernel(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            //terminar_cpu();
            break;
        }

        switch(cod) {
            // distintos opes codes que puede recibir kernel
            default:
                log_warning(LOGGER_KERNEL, "Código de operación desconocido: %d", cod);
                break;
        }
    }
    return NULL;
}