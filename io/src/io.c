#include "include/gestor.h"

pthread_t hilo_comu_kernel;

t_log* LOGGER_IO;
t_config* CONFIG_IO;

char* IP_KERNEL;
char* PUERTO_KERNEL;
char* LOG_LEVEL;

int socket_kernel;

char* nombre_io;
bool esta_ocupado;

bool io_terminada = false;

int main(int argc, char* argv[]) {
    if(argc != 2) {
        printf("Parametros pasados incorrectamente \n");
        return -1;
    }

    inicializar_config("io");
    log_info(LOGGER_IO, "INICIANDO IO \n");
    log_info(LOGGER_IO, "IP_KERNEL: %s", IP_KERNEL);

    nombre_io = argv[1];
    iniciar_conexiones(nombre_io);

    pthread_exit(NULL);

    return 0;
}

void inicializar_config(char* arg){
    char config_path[256];
    strcpy(config_path, "../configs/");
    strcat(config_path, arg);
    strcat(config_path, ".config");

    LOGGER_IO = iniciar_logger("io.log", "IO");
    CONFIG_IO = iniciar_config(config_path, "IO");

    t_config* CONFIG_PATH = iniciar_config(IPS_PATH, "IPS");
    
    IP_KERNEL = config_get_string_value(CONFIG_PATH, "IP_KERNEL");
    PUERTO_KERNEL = config_get_string_value(CONFIG_IO, "PUERTO_KERNEL");
    LOG_LEVEL = config_get_string_value(CONFIG_IO, "LOG_LEVEL");
}

void iniciar_conexiones(char* nombre_io) {
    // Conexion a Kernel
    socket_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);
    
    if(socket_kernel < 0) {
        log_error(LOGGER_IO, "No se pudo conectar con el módulo Kernel");
        return;
    }

    enviar_hanshake_io(socket_kernel, HANDSHAKE_IO, nombre_io);

    // Iniciar Hilos
    pthread_create(&hilo_comu_kernel, NULL, manejar_comunicaciones_kernel, NULL);
    pthread_detach(hilo_comu_kernel);
}

void* manejar_comunicaciones_kernel() {
    manejar_comu_kernel();
    return NULL;
}

void manejar_comu_kernel() {
    op_code cod;
    while (1) {
        ssize_t bytes_recibidos = recv(socket_kernel, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_error(LOGGER_IO, "CLIENTE DESCONECTADO");
            break;
        }

        switch(cod) {
            case HANDSHAKE_KERNEL:
                log_info(LOGGER_IO, "Hanshake Kernel recibido");
                break;

            case PETICION_IO:
                t_pcb_io* pcb_io = recibir_pcb_io(socket_kernel);
                se_va_a_zzz(pcb_io);
                
                break;

            case KERNEL_TERMINADO:
                log_warning(LOGGER_IO, "\nSe ha recibido la señal de que el kernel ha terminado");
                terminar_io();
                break;

            default:
                log_warning(LOGGER_IO, "Codigo de operacion desconocido (Kernel): %d", cod);
                
                break;
        }
    }
    terminar_io();
}

void terminar_io() {
    close(socket_kernel);

    config_destroy(CONFIG_IO);
    log_warning(LOGGER_IO, "Se destruyo la IO %s", nombre_io);
    log_destroy(LOGGER_IO);
    exit(EXIT_SUCCESS);
}