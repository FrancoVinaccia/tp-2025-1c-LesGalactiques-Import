#include "include/gestor.h"

pthread_t hilo_com_dispatch_kernel;
pthread_t hilo_com_interrupt_kernel;
pthread_t hilo_com_memoria;

t_log* LOGGER_CPU;
t_config* CONFIG_CPU;
t_config* CONFIG_PATH;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_KERNEL_DISPATCH;
char* PUERTO_KERNEL_INTERRUPT;
int ENTRADAS_TLB;
char* REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char* REEMPLAZO_CACHE;
int RETARDO_CACHE;
char* LOG_LEVEL;

int socket_dispatch_kernel;
int socket_interrupt_kernel;
int socket_memoria;

sem_t sem_instruccion;
sem_t sem_marco;
sem_t sem_contenido;

pthread_mutex_t mutex_syscall;
pthread_mutex_t mutex_respuesta;
pthread_mutex_t mutex_interrupcion;

t_instruccion* inst_actual = NULL;

char* nombre_cpu;

bool cpu_terminada = false;

uint32_t pid_ejecutando = UINT32_MAX;

uint32_t marco_recibido;
char* contenido_recibido;

int main(int argc, char* argv[]) {

    if(argc != 3) {
        printf("Uso: %s [config] [nombre_cpu] \n", argv[0]);
        return -1;
    }

    char* config = argv[1];
    nombre_cpu = argv[2];
    
    inicializar_config(config);
    log_info(LOGGER_CPU, "INICIANDO CPU \n");
    log_info(LOGGER_CPU, "IP_KERNEL: %s", IP_KERNEL);
    log_info(LOGGER_CPU, "IP_MEMORIA: %s", IP_MEMORIA);

    iniciar_conexiones();
    iniciar_cpu();

    pthread_exit(NULL);

    return 0;
}


void inicializar_config(char* arg) {
    char config_path[256];
    strcpy(config_path, "../configs/");
    strcat(config_path, arg);
    strcat(config_path, ".config");

    LOGGER_CPU = iniciar_logger("cpu.log", "CPU");
    CONFIG_CPU = iniciar_config(config_path, "CPU");

    t_config* CONFIG_PATH = iniciar_config(IPS_PATH, "IPS");

    IP_MEMORIA = config_get_string_value(CONFIG_PATH, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(CONFIG_CPU, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(CONFIG_PATH, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_string_value(CONFIG_CPU, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_string_value(CONFIG_CPU, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB = config_get_int_value(CONFIG_CPU, "ENTRADAS_TLB");
    REEMPLAZO_TLB = config_get_string_value(CONFIG_CPU, "REEMPLAZO_TLB");
    ENTRADAS_CACHE = config_get_int_value(CONFIG_CPU, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE = config_get_string_value(CONFIG_CPU, "REEMPLAZO_CACHE");
    RETARDO_CACHE= config_get_int_value(CONFIG_CPU, "RETARDO_CACHE");
    LOG_LEVEL = config_get_string_value(CONFIG_CPU, "LOG_LEVEL");

}

void iniciar_cpu() {
    sem_init(&sem_instruccion, 0, 0);
    sem_init(&sem_marco, 0, 0);
    sem_init(&sem_contenido, 0, 0);

    pthread_mutex_init(&mutex_syscall, NULL);
    pthread_mutex_init(&mutex_respuesta, NULL);
    pthread_mutex_init(&mutex_interrupcion, NULL);

    inicializar_tlb();
    log_info(LOGGER_CPU, "Se inicializo la TLB con %d entradas", list_size(tlb));

    inicializar_cache();
    log_info(LOGGER_CPU, "Se inicializo la cache con %d entradas", list_size(cache));
}

void iniciar_conexiones() {
    // Conexion de dispatch a kernel
    socket_dispatch_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    if(socket_dispatch_kernel < 0) {
        log_error(LOGGER_CPU, "Error al conectar con el kernel en el puerto de dispatch");
        return;
    }
    enviar_handshake_cpu(socket_dispatch_kernel, HANDSHAKE_DISPATCH);

    // Conexion de interrupt a kernel
    socket_interrupt_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    if(socket_interrupt_kernel < 0) {
        log_error(LOGGER_CPU, "Error al conectar con el kernel en el puerto de interrupt");
        return;
    }
    enviar_handshake_cpu(socket_interrupt_kernel, HANDSHAKE_INTERRUPT);

    // Conexion de memoria
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if(socket_memoria < 0) {
        log_error(LOGGER_CPU, "Error al conectar con la memoria");
        return;
    }
    enviar_handshake(socket_memoria, HANDSHAKE_CPU);

    // Iniciar Hilos
    pthread_create(&hilo_com_dispatch_kernel, NULL,manejar_comunicaciones_dispatch , NULL);
    pthread_detach(hilo_com_dispatch_kernel);

    pthread_create(&hilo_com_interrupt_kernel, NULL, manejar_comunicaciones_interrupt, NULL);
    pthread_detach(hilo_com_interrupt_kernel);

    pthread_create(&hilo_com_memoria, NULL, manejar_comunicaciones_memoria, NULL);
    pthread_detach(hilo_com_memoria);
}

void* manejar_comunicaciones_dispatch() {
    manejar_comu_dispatch();
    return NULL;
}

void* manejar_comunicaciones_interrupt() {
    manejar_comu_interrupt();
    return NULL;
}

void* manejar_comunicaciones_memoria() {
    manejar_comu_memoria();
    return NULL;
}

void manejar_comu_dispatch() {
    op_code cod;
    while (1) {
        ssize_t bytes_recibidos = recv(socket_dispatch_kernel, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_error(LOGGER_CPU, "CLIENTE DESCONECTADO DE DISPATCH");
            break;
        }

        switch(cod) {
            case HANDSHAKE_KERNEL:
                log_info(LOGGER_CPU, "Hanshake Kernel recibido");
                break;

            case PROCESO:
                t_pcb_cpu* pcb = recibir_proceso(socket_dispatch_kernel);
                log_info(LOGGER_CPU, "Proceso recibido: %d", pcb->pid);
                pid_ejecutando = pcb->pid;
                ejecutar_ciclo_instruccion(pcb);
                log_info(LOGGER_CPU, "Se termino el ciclo ");
                if(modifico_cache) {
                    enviar_entradas_cache_modificadas(pcb->pid);
                    modifico_cache = false;
                }
                pid_ejecutando = UINT32_MAX;         
                break;

            case LIMPIAR_PROCESO:
                uint32_t pid = recibir_pid(socket_dispatch_kernel);

                limpiar_entradas_tlb_por_pid(pid);
                limpiar_entradas_cache_por_pid(pid);
                
                log_info(LOGGER_CPU, "Proceso %d finalizado", pid);
                break;

            default:
                log_warning(LOGGER_CPU, "Codigo de operacion desconocido (Dispatch): %d", cod);
                break;
        }
    }
    terminar_cpu();
}

void manejar_comu_interrupt() {
    op_code cod;
    while (1) {
        ssize_t bytes_recibidos = recv(socket_interrupt_kernel, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_error(LOGGER_CPU, "CLIENTE DESCONECTADO DE INTERRUPT");
            break;
        }

        switch(cod) {
            case HANDSHAKE_KERNEL:
                log_info(LOGGER_CPU, "Hanshake Kernel recibido");
                break;

            case INT_DESALOJO:
                uint32_t pid_desalojado = recibir_pid(socket_interrupt_kernel);
                log_warning(LOGGER_CPU, "## Llega interrupción al puerto Interrupt para el pid %d", pid_desalojado);

                if(pid_desalojado != pid_ejecutando) {
                    enviar_respuesta(socket_interrupt_kernel, LOGGER_CPU, RTA_DESALOJO, 0);
                } else {
                    pthread_mutex_lock(&mutex_interrupcion);
                    hay_interrupcion = true;
                    pthread_mutex_unlock(&mutex_interrupcion);
                    enviar_respuesta(socket_interrupt_kernel, LOGGER_CPU, RTA_DESALOJO, 1);
                }
                break;

            default:
                log_warning(LOGGER_CPU, "Codigo de operacion desconocido (Interrupt): %d", cod);
                break;
        }
    }
}

void manejar_comu_memoria() {
    op_code cod;
    while (1) {
        ssize_t bytes_recibidos = recv(socket_memoria, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            if(cpu_terminada) break;
            log_error(LOGGER_CPU, "MEMORIA DESCONECTADO");
            break;
        }

        switch(cod) {
            case HANDSHAKE_MEMORIA:
                recibir_handshake_memoria(socket_memoria);
                log_info(LOGGER_CPU, "Hanshake Memoria recibido");
                log_info(LOGGER_CPU, "TAM_PAGINA : %d, ENTRADAS_POR_TABLA : %d, CANT_NIVELES : %d", TAM_PAGINA, ENTRADAS_POR_TABLA, CANT_NIVELES);
                break;

            case INSTRUCCION:
                t_instruccion* inst = recibir_instruccion(socket_memoria);

                pthread_mutex_lock(&mutex_respuesta);
                inst_actual = inst;
                pthread_mutex_unlock(&mutex_respuesta);

                sem_post(&sem_instruccion);

                break;

            case RTA_MARCO:
                uint32_t marco = recibir_marco(socket_memoria);
                marco_recibido = marco;
                log_info(LOGGER_CPU, "Marco recibido: %d", marco_recibido);
                sem_post(&sem_marco);
                break;

            case RTA_CONTENIDO:
                char* contenido = recibir_contenido(socket_memoria);
                contenido_recibido = strdup(contenido); ;
                log_info(LOGGER_CPU, "Contenido recibido: %s", contenido);
                sem_post(&sem_contenido);
                free(contenido);
                break;

            default:
                log_warning(LOGGER_CPU, "Codigo de operacion desconocido (Memoria): %d", cod);
                break;
        }
    }
}

void destruir_semaforos_y_mutexs() {
    sem_destroy(&sem_instruccion);
    pthread_mutex_destroy(&mutex_syscall);
    pthread_mutex_destroy(&mutex_respuesta);
    pthread_mutex_destroy(&mutex_interrupcion);

    log_info(LOGGER_CPU, "Se destruyeron los semaforos y mutexs");
}

void terminar_cpu() {
    limpiar_tlb();
    log_info(LOGGER_CPU, "Se limpio la tlb");

    limpiar_cache();
    log_info(LOGGER_CPU, "Se limpio el cache");
    
    close(socket_dispatch_kernel);
    close(socket_interrupt_kernel);
    close(socket_memoria);

    destruir_semaforos_y_mutexs();
    config_destroy(CONFIG_CPU);

    log_warning(LOGGER_CPU, "Se destruyo la CPU");
    log_destroy(LOGGER_CPU);
    exit(EXIT_SUCCESS);
}