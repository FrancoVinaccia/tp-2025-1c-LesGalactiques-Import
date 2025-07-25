#include "include/gestor.h"

pthread_t hilo_server;

t_log* LOGGER_MEMORIA;
t_config* CONFIG_MEMORIA;
t_config* CONFIG_PATH;

char* PUERTO_ESCUCHA;
int TAM_MEMORIA;
int TAM_PAGINA;
int ENTRADAS_POR_TABLA;
int CANTIDAD_NIVELES;
int RETARDO_MEMORIA;
char* PATH_SWAPFILE;
int RETARDO_SWAP;
char* LOG_LEVEL;
char* DUMP_PATH;
char* PATH_INSTRUCCIONES;
char* IP_MEMORIA;

int socket_kernel;
int socket_cpu;
int socket_server;

pthread_mutex_t mutex_memoria;

t_list* lista_procesos;
t_list* lista_sus;
uint32_t tamanio_disponible;

bool memoria_terminada = false;

t_administrador_swap* administrador_swap;

int main(int argc, char* argv[]) {

    if(argc < 2) return -1;
    if(strcmp(argv[1], "IPS") == 0) {
        if(argc != 6) {
            printf("Uso: %s IPS [IP_MEMORIA] [IP_KERNEL] [IP_IO] [IP_CPU]", argv[0]);
            return -1;
        }

        escribir_ips(argv[2], argv[3], argv[4], argv[5]);

        return 0;
    }

    if(argc != 2) {
        printf("Uso: %s [config] \n", argv[0]);
        return -1;
    }

    inicializar_config(argv[1]);
    
    log_info(LOGGER_MEMORIA, "INICIANDO MEMORIA \n");
    log_info(LOGGER_MEMORIA, "IP_MEMORIA: %s", IP_MEMORIA);

    iniciar_conexiones();
    iniciar_memoria();

    pthread_exit(NULL);

    return 0;
}

void inicializar_config(char* arg) {
    char config_path[256];
    strcpy(config_path, "../configs/");
    strcat(config_path, arg);
    strcat(config_path, ".config");

    LOGGER_MEMORIA = iniciar_logger("memoria.log", "MEMORIA");
    CONFIG_MEMORIA = iniciar_config(config_path, "MEMORIA");
    
    t_config* CONFIG_PATH = iniciar_config(IPS_PATH, "IPS");

    PUERTO_ESCUCHA = config_get_string_value(CONFIG_MEMORIA, "PUERTO_ESCUCHA");
    TAM_MEMORIA = config_get_int_value(CONFIG_MEMORIA, "TAM_MEMORIA");
    TAM_PAGINA = config_get_int_value(CONFIG_MEMORIA, "TAM_PAGINA");
    ENTRADAS_POR_TABLA = config_get_int_value(CONFIG_MEMORIA, "ENTRADAS_POR_TABLA");
    CANTIDAD_NIVELES = config_get_int_value(CONFIG_MEMORIA, "CANTIDAD_NIVELES");
    RETARDO_MEMORIA = config_get_int_value(CONFIG_MEMORIA, "RETARDO_MEMORIA");
    PATH_SWAPFILE = config_get_string_value(CONFIG_MEMORIA, "PATH_SWAPFILE");
    RETARDO_SWAP = config_get_int_value(CONFIG_MEMORIA, "RETARDO_SWAP");
    LOG_LEVEL = config_get_string_value(CONFIG_MEMORIA, "LOG_LEVEL");
    DUMP_PATH = config_get_string_value(CONFIG_MEMORIA, "DUMP_PATH");
    PATH_INSTRUCCIONES = config_get_string_value(CONFIG_MEMORIA, "PATH_INSTRUCCIONES");

    IP_MEMORIA = config_get_string_value(CONFIG_PATH, "IP_MEMORIA");
}

void iniciar_conexiones() {
    // Servidor Memoria
    socket_server = iniciar_servidor(PUERTO_ESCUCHA, LOGGER_MEMORIA, IP_MEMORIA, "MEMORIA");
    if (socket_server == -1) {
        log_error(LOGGER_MEMORIA, "No se pudo iniciar el servidor de Memoria.");
        return;
    }
    log_info(LOGGER_MEMORIA, "Servidor memoria iniciado y escuchando en el puerto %s", PUERTO_ESCUCHA);

    // Iniciar hilo de servidor
    pthread_create(&hilo_server, NULL, escuchar_memoria, NULL);
    pthread_detach(hilo_server);

}

void iniciar_memoria() {
    inicializar_memoria_usuario();
    lista_procesos = list_create();
    lista_sus = list_create();

    pthread_mutex_init(&mutex_memoria, NULL);
    administrador_swap = crear_administrador_swap(PATH_SWAPFILE);

    limpiar_carpeta(DUMP_PATH);
}

void* escuchar_memoria() {
    log_info(LOGGER_MEMORIA, "El hilo de escuchar_memoria ha iniciado");
    while(server_escuchar()) {
        log_info(LOGGER_MEMORIA, "Conexion procesada.");
    }
    log_warning(LOGGER_MEMORIA, "El servidor de memoria termino inesperadamente.");
    return NULL;
}

int server_escuchar() {
    while (1) {
        int cliente_socket = esperar_cliente(socket_server, LOGGER_MEMORIA);

        if (cliente_socket == -1) {
            log_warning(LOGGER_MEMORIA, "[%s] Error al aceptar conexion. Reintentando...", "MEMORIA");
            continue;
        }

        pthread_t hilo_cliente;
        t_procesar_conexion_args *args = malloc(sizeof(t_procesar_conexion_args));
        if (!args) {
            log_error(LOGGER_MEMORIA, "[%s] Error al asignar memoria para las conexiones.", "MEMORIA");
            close(cliente_socket);
            continue;
        }

        args->log = LOGGER_MEMORIA;
        args->fd = cliente_socket;
        args->server_name = strdup("MEMORIA");

        if (pthread_create(&hilo_cliente, NULL, procesar_conexion_memoria, (void*)args) != 0) {
            log_error(LOGGER_MEMORIA, "[%s] Error al crear hilo para cliente.", "MEMORIA");
            
            free(args);
            close(cliente_socket);
            continue;
        }

        pthread_detach(hilo_cliente);
        log_info(LOGGER_MEMORIA, "[%s] Hilo creado para procesar la conexion.", "MEMORIA");
    }
    return 0; // Este punto no se alcanza debido al ciclo infinito.
}

void* procesar_conexion_memoria(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_error(LOGGER_MEMORIA, "CLIENTE DESCONECTADO");
            break;
        }

        usleep(RETARDO_MEMORIA * 1000);

        switch(cod) {
            case HANDSHAKE_KERNEL:
                log_info(LOGGER_MEMORIA, "## Kernel Conectado - FD del socket: <%d>", socket_cliente);
                enviar_handshake(socket_cliente, HANDSHAKE_MEMORIA);
                break;

            case HANDSHAKE_CPU:
                log_info(LOGGER_MEMORIA, "Hanshake Cpu recibido");
                enviar_handshake_memoria(socket_cliente, HANDSHAKE_MEMORIA);
                break;

            // COMUNICACION KERNEL
            case SOLICITUD_PROCESO:
                t_proceso_memoria* proceso = recibir_proceso(socket_cliente);
                bool esta_sus = false;
                int posicion_lista_sus = -1;
                for(int i= 0; i < list_size(lista_sus); i++) {
                    t_proceso_memoria* sus = list_get(lista_sus, i);
                    if(sus->pid == proceso->pid) {
                        esta_sus = true;
                        posicion_lista_sus = i;
                        break;
                    }
                }
                
                pthread_mutex_lock(&mutex_memoria);
                if(hay_espacio_libre(proceso->tamanio)) {
                    if(!esta_sus) {
                        if(no_esta_en_lista(lista_procesos, proceso->pid)) {
                            asignar_tablas_proceso(proceso);
                            pthread_mutex_unlock(&mutex_memoria);
        
                            proceso->instrucciones = list_create();
                            proceso->instrucciones = asignar_instrucciones(proceso);
                            proceso->acceso_tabla = 0;
                            proceso->inst_solicitadas = 0;
                            proceso->bajadas_swap = 0;
                            proceso->subidas_memoria = 1;
                            proceso->lecturas = 0;
                            proceso->escrituras = 0;

                            list_add(lista_procesos, proceso);
                            log_warning(LOGGER_MEMORIA, "## PID: <%d> - Proceso Creado - Tamaño: <%d>", proceso->pid, proceso->tamanio);
                        } else {
                            free(proceso->path);
                            free(proceso);
                        }
                        
                    } else {
                        log_info(LOGGER_MEMORIA, "Se recibio un proceso que estaba en estado SUS: PID %d", proceso->pid);
                        t_proceso_memoria* proceso_existente = list_remove(lista_sus, posicion_lista_sus);
                        proceso_existente->subidas_memoria++;
                        
                        int paginas_totales = (int)ceil((double)proceso_existente->tamanio / TAM_PAGINA);

                        usleep(RETARDO_SWAP * 1000);

                        for(int nro_pag = 0; nro_pag < paginas_totales; nro_pag++) {
                            sacar_del_swap(proceso_existente->pid, nro_pag);
                            proceso->bajadas_swap++;
                        }

                        free(proceso->path);
                        free(proceso);
                    }
                    
                    pthread_mutex_unlock(&mutex_memoria);
                    enviar_respuesta(socket_cliente, LOGGER_MEMORIA, RESPUESTA_PROCESO, 1);
                } else {
                    log_info(LOGGER_MEMORIA, "No hay espacio suficiente para el proceso PID %d", proceso->pid);
                    pthread_mutex_unlock(&mutex_memoria);
                    enviar_respuesta(socket_cliente, LOGGER_MEMORIA, RESPUESTA_PROCESO, 0);
                }

                break;

            case FIN_PROCESO:
                uint32_t pid_fin = recibir_pid(socket_cliente);
                
                t_proceso_memoria* pcb_eliminar = obtener_proceso_memoria(pid_fin);
                
                int rta_fin = liberar_espacio_memoria(pcb_eliminar, true);

                enviar_respuesta(socket_cliente, LOGGER_MEMORIA, RESPUESTA_LIBERAR_ESPACIO, rta_fin);

                break;

            case PROCESO_SUS_BLOCKED:
                uint32_t pid_sus = recibir_pid(socket_cliente);

                t_proceso_memoria* pcb_sus = obtener_proceso_memoria(pid_sus);
                int rta_sus = liberar_espacio_memoria(pcb_sus, false);

                if(rta_sus == 1) list_add(lista_sus, pcb_sus);

                enviar_respuesta(socket_cliente, LOGGER_MEMORIA, RESPUESTA_LIBERAR_ESPACIO, rta_sus);
                break;

            case MEMORY_DUMP:
                uint32_t pid_dump = recibir_pid(socket_cliente);

                log_warning(LOGGER_MEMORIA, "## PID: <%d> - Memory Dump solicitado", pid_dump);

                int rta = dump_memory_handler(pid_dump);

                enviar_respuesta(socket_cliente, LOGGER_MEMORIA, RESPUESTA_DUMP_MEMORY, rta);
                break;
                
                
            // COMUNICACION CPU
            case SOLICITUD_INSTRUCCION:
                t_pedido_instruccion* pedido = recibir_pedido_instruccion(socket_cliente);

                t_instruccion_memoria* instruccion = buscar_instruccion(pedido);
                if(instruccion == NULL) {
                    log_warning(LOGGER_MEMORIA, "No se encontro la instruccion");
                }

                enviar_instruccion(socket_cliente, instruccion, INSTRUCCION);

                if(strcmp(instruccion->param1, "") == 0) {
                    log_info(LOGGER_MEMORIA, "## PID: <%d> - Obtener instrucción: <%d> - Instrucción: <%s>", pedido->pid, pedido->pc, instruccion->nombre);
                } else if(strcmp(instruccion->param2, "") == 0) {
                    log_info(LOGGER_MEMORIA, "## PID: <%d> - Obtener instrucción: <%d> - Instrucción: <%s> - <%s>", pedido->pid, pedido->pc, instruccion->nombre, instruccion->param1);
                } else {
                    log_info(LOGGER_MEMORIA, "## PID: <%d> - Obtener instrucción: <%d> - Instrucción: <%s> - <%s> - <%s>", pedido->pid, pedido->pc, instruccion->nombre, instruccion->param1, instruccion->param2);
                }

                t_proceso_memoria* proceso_memoria = obtener_proceso_memoria(pedido->pid);
                proceso_memoria->inst_solicitadas++;

                free(pedido);

                break;

            case SOLICITUD_MARCO:
                t_pedido_marco* pedido_marco = recibir_pedido_marco(socket_cliente);
                log_info(LOGGER_MEMORIA, "Solicitud de marco recibida para PID: %d, Pagina: %d", pedido_marco->pid, pedido_marco->nro_pag);

                pthread_mutex_lock(&mutex_memoria);
                uint32_t marco = obtener_marco_por_direccion(pedido_marco);
                pthread_mutex_unlock(&mutex_memoria);
                
                enviar_marco(socket_cliente, marco);

                free(pedido_marco->entradas_tablas);
                free(pedido_marco);
                break;

            case SOLICITUD_CONTENIDO:
                t_pedido_contenido* pedido_contenido = recibir_pedido_contenido(socket_cliente);

                t_proceso_memoria* proceso_contenido = obtener_proceso_memoria(pedido_contenido->pid);

                pthread_mutex_lock(&mutex_memoria);
                void* contenido = obtener_contenido_pagina(proceso_contenido, pedido_contenido->nro_pag);
                pthread_mutex_unlock(&mutex_memoria);

                enviar_contenido(socket_cliente, contenido);

                proceso_contenido->lecturas ++;

                free(pedido_contenido);
                free(contenido);
                break;

            case TLB_A_ACTUALIZAR:
                t_tlb_a_actualizar* tlb = recibir_tlb(socket_cliente);

                log_info(LOGGER_MEMORIA, "Se recibio la TLB del PID %d PAG %d con %s", tlb->pid, tlb->nro_pag, tlb->contenido);

                pthread_mutex_lock(&mutex_memoria);
                actualizar_contenido_pagina(tlb);
                pthread_mutex_unlock(&mutex_memoria);

                free(tlb->contenido);
                free(tlb);
                break;

            case WRITE_MEM:
                t_write_mem* write_mem = recibir_write_mem(socket_cliente);
                log_info(LOGGER_MEMORIA, "Se recibio un WRITE_MEM para el marco %d", write_mem->marco);

                pthread_mutex_lock(&mutex_memoria);

                t_frame* frame = list_get(frames_memoria, marco);
                if (!frame) {
                    log_error(LOGGER_MEMORIA, "No se encontró el frame asociado al marco %d", marco);
                    break;
                }

                void* inicio_pagina = memoria_usuario + frame->inicio;

                memcpy(inicio_pagina, write_mem->contenido, TAM_PAGINA);
                pthread_mutex_unlock(&mutex_memoria);

                t_proceso_memoria* pcb = obtener_proceso_memoria(write_mem->pid);
                pcb->escrituras++;

                free(write_mem->contenido);
                free(write_mem);
                break;
                
            default:
                log_warning(LOGGER_MEMORIA, "Codigo de operacion desconocido (Servidor): %d", cod);
                break;
        }

    }
    terminar_memoria();
    return NULL;
}

void destruir_semaforos_y_mutexs() {

}

void limpiar_y_destruir_listas() {
    for(int i=0; i < list_size(lista_procesos); i++) {
        eliminar_proceso(list_get(lista_procesos, i));
        i--;
    }
    list_destroy(lista_procesos);

    log_info(LOGGER_MEMORIA, "Se destruyeron las listas");
}


void terminar_memoria() {
    if(memoria_terminada) return;
    memoria_terminada = true;
    log_info(LOGGER_MEMORIA, "Iniciando terminación de memoria");

    // 1. Liberar memoria principal
    if (memoria_usuario) {
        free(memoria_usuario);
        memoria_usuario = NULL;
    }
    
    // 2. Liberar frames
    if (frames_memoria) {
        list_destroy_and_destroy_elements(frames_memoria, free);
        frames_memoria = NULL;
    }
    
    // 3. Liberar swap
    if (administrador_swap) {
        liberar_administrador_swap(administrador_swap);
        administrador_swap = NULL;
    }
    
    // 4. Cerrar conexiones
    close(socket_server);
    close(socket_kernel);
    close(socket_cpu);

    // 5. Destruir estructuras
    limpiar_y_destruir_listas();
    config_destroy(CONFIG_MEMORIA);
    
    log_warning(LOGGER_MEMORIA, "Memoria terminada exitosamente");
    log_destroy(LOGGER_MEMORIA);
    exit(EXIT_SUCCESS);
}

void escribir_ips(char* ip_memoria, char* ip_kernel, char* ip_io, char* ip_cpu) {
    FILE* archivo = fopen("../../utils/ips.config", "w");
    if (archivo == NULL) {
        perror("Error al abrir el archivo de configuración");
        exit(EXIT_FAILURE);
    }

    fprintf(archivo, "IP_KERNEL=%s\n", ip_kernel);
    fprintf(archivo, "IP_MEMORIA=%s\n", ip_memoria);
    fprintf(archivo, "IP_IO=%s\n", ip_io);
    fprintf(archivo, "IP_CPU=%s\n", ip_cpu);

    fclose(archivo);
}