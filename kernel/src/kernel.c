#include "include/gestor.h"

pthread_t hilo_com_memoria;
pthread_t hilo_server_dispatch;
pthread_t hilo_server_interrupt;
pthread_t hilo_server_io;

t_log* LOGGER_KERNEL;
t_config* CONFIG_KERNEL;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* PUERTO_ESCUCHA_DISPATCH;
char* PUERTO_ESCUCHA_INTERRUPT;
char* PUERTO_ESCUCHA_IO;
char* ALGORITMO_PLANIFICACION;
char* ALGORITMO_COLA_NEW;
int ALFA;
int ESTIMACION_INICIAL;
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

t_list* lista_cpus;
t_list* lista_procesos;
t_list* lista_ios;

sem_t sem_io;
sem_t sem_cpu;
sem_t sem_respuesta_io;
sem_t sem_handshake_cpu;
sem_t sem_espacio_memoria;
sem_t sem_liberar_espacio;
sem_t sem_dump_memory;
sem_t sem_sus_blocked;
sem_t sem_interrupcion;

pthread_mutex_t mutex_mensaje;
pthread_mutex_t mutex_lista_ios;

t_cpus* cpu_actual;
int rta_proceso_memoria;
int rta_liberar_espacio;
int rta_dump_memory;
bool esperando_fin_io = false;
int rta_interrupcion;

bool kernel_terminado = false;
bool general = false;

int cant_cpus = 0;

int main(int argc, char* argv[]){

    if(argc != 5) {
        printf("Uso: %s [config] [cpus_iniciales] [archivo_pseudocodigo] [tamanio_proceso]\n", argv[0]);
        return -1;
    }

    char* config = argv[1];
    cant_cpus = atoi(argv[2]);
    char* archivo = argv[3];
    int tamanio_proceso = atoi(argv[4]);
    
    inicializar_config(config);
    log_info(LOGGER_KERNEL, "IP KERNEL: %s, IP MEMORIA %s", IP_KERNEL, IP_MEMORIA);
    log_info(LOGGER_KERNEL, "Iniciando KERNEL \n");
    
    iniciar_conexiones();
    iniciar_kernel();

    sem_wait(&sem_cpu);

    t_pcb_kernel* pcb = crear_proceso(archivo, tamanio_proceso);
    if(inicializar_proceso(pcb) == 0) {
        log_error(LOGGER_KERNEL, "ERROR al asignar el espacio de memoria inicial");
        return -1;
    }
    intentar_mover_a_execute();

    pthread_exit(NULL);

    return 0;
}

void inicializar_config(char* arg){
    char config_path[256];
    strcpy(config_path, "../configs/");
    strcat(config_path, arg);
    strcat(config_path, ".config");

    LOGGER_KERNEL = iniciar_logger("kernel.log", "KERNEL");
    CONFIG_KERNEL = iniciar_config(config_path, "KERNEL");

    t_config* CONFIG_PATH = iniciar_config(IPS_PATH, "IPS");
    
    PUERTO_MEMORIA = config_get_string_value(CONFIG_KERNEL, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_CORTO_PLAZO");
    ALGORITMO_COLA_NEW = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_INGRESO_A_READY");
    ALFA = config_get_int_value(CONFIG_KERNEL, "ALFA");
    ESTIMACION_INICIAL = config_get_int_value(CONFIG_KERNEL, "ESTIMACION_INICIAL");
    TIEMPO_SUSPENSION = config_get_int_value(CONFIG_KERNEL,"TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(CONFIG_KERNEL, "LOG_LEVEL");

    IP_MEMORIA = config_get_string_value(CONFIG_PATH, "IP_MEMORIA");
    IP_KERNEL = config_get_string_value(CONFIG_PATH, "IP_KERNEL");

    general = strcmp(arg, "general") == 0;
}

void iniciar_kernel() {
    sem_init(&sem_io, 0, 0);
    sem_init(&sem_cpu, 0, 0);
    sem_init(&sem_respuesta_io, 0, 0);
    sem_init(&sem_handshake_cpu, 0, 0);
    sem_init(&sem_espacio_memoria, 0, 0);
    sem_init(&sem_liberar_espacio, 0, 0);
    sem_init(&sem_dump_memory, 0, 0);
    sem_init(&sem_interrupcion, 0, 0);

    lista_cpus = list_create();
    lista_procesos = list_create();
    lista_ios = list_create();
    cola_new = list_create();
    cola_exec = list_create();
    cola_ready = list_create();
    cola_blocked = list_create();
    cola_sus_blocked = list_create();
    cola_sus_ready = list_create();

    pthread_mutex_init(&mutex_colas, NULL);
    pthread_mutex_init(&mutex_cola_blocked, NULL);
    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_exec, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_lista_proceso, NULL);
    pthread_mutex_init(&mutex_lista_cpus, NULL);
    pthread_mutex_init(&mutex_mensaje, NULL);
    pthread_mutex_init(&mutex_pid, NULL);
    pthread_mutex_init(&mutex_cola_sus_ready, NULL);
    pthread_mutex_init(&mutex_lista_ios, NULL);
    pthread_mutex_init(&mutex_srt, NULL);
}

void iniciar_conexiones() {
    // Conexion a Memoria
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if(socket_memoria < 0) {
        log_error(LOGGER_KERNEL, "No se pudo conectar con el módulo Memoria");
        return;
    }
    enviar_handshake(socket_memoria, HANDSHAKE_KERNEL);

    // Servidor Dispatch
    socket_server_dispatch = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, LOGGER_KERNEL, IP_KERNEL, "KERNEL_DISPATCH");
    if (socket_server_dispatch == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Kernel-Dispatch.");
        return;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s \n", PUERTO_ESCUCHA_DISPATCH);

    // Servidor Interrupt
    socket_server_interrupt = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, LOGGER_KERNEL, IP_KERNEL, "KERNEL_INTERRUPT");
    if (socket_server_interrupt == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Kernel-Interrupt.");
        return;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s \n", PUERTO_ESCUCHA_INTERRUPT);

    // Servidor Io
    socket_server_io = iniciar_servidor(PUERTO_ESCUCHA_IO, LOGGER_KERNEL, IP_KERNEL, "KERNEL_IO");
    if (socket_server_io == -1) {
        log_error(LOGGER_KERNEL, "No se pudo iniciar el servidor de Kernel-Io.");
        return;
    }
    log_info(LOGGER_KERNEL, "Servidor kernel iniciado y escuchando en el puerto %s \n", PUERTO_ESCUCHA_IO);

    // Iniciar hilos
    pthread_create(&hilo_com_memoria, NULL, manejar_comunicaciones_memoria, NULL);
    pthread_detach(hilo_com_memoria);

    pthread_create(&hilo_server_dispatch, NULL, escuchar_dispatch, NULL);
    pthread_detach(hilo_server_dispatch);

    pthread_create(&hilo_server_interrupt, NULL, escuchar_interrupt, NULL);
    pthread_detach(hilo_server_interrupt);

    pthread_create(&hilo_server_io, NULL, escuchar_io, NULL);
    pthread_detach(hilo_server_io);
}

void* manejar_comunicaciones_memoria() {
    manejar_comu_memoria();
    return NULL; 
}

void* escuchar_dispatch() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_dispatch ha iniciado");
    server_escuchar("KERNEL_DISPATCH", socket_server_dispatch);
    if(!kernel_terminado) log_warning(LOGGER_KERNEL, "El servidor de kernel_dispatch termino inesperadamente.");
    return NULL;
}

void* escuchar_interrupt() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_interrupt ha iniciado");
    server_escuchar("KERNEL_INTERRUPT", socket_server_interrupt);
    if(!kernel_terminado) log_warning(LOGGER_KERNEL, "El servidor de kernel_interrupt termino inesperadamente.");
    return NULL;
}

void* escuchar_io() {
    log_info(LOGGER_KERNEL, "El hilo de escuchar_interrupt ha iniciado");
    server_escuchar("KERNEL_IO", socket_server_io);
    if(!kernel_terminado) log_warning(LOGGER_KERNEL, "El servidor de kernel_io termino inesperadamente.");
    return NULL;
}

/*----------------------------------------------------------------------------------------------------------------------------*/

// PROBABLEMENTE HAYA PASARLE EL HILO DEL SERVIDOR (DISP, INTRR O IO) A ESTA FUNCION
int server_escuchar(char *server_name, int server_socket) {
    while (!kernel_terminado) {
        int cliente_socket = esperar_cliente(server_socket, LOGGER_KERNEL);

        if (cliente_socket == -1) {
            log_warning(LOGGER_KERNEL, "[%s] Error al aceptar conexión. Reintentando...", server_name);
            continue;
        }

        void* funcion;
        if(server_socket == socket_server_dispatch) {
            socket_dispatch = cliente_socket;
            funcion = procesar_conexion_dispatch;
        } else if(server_socket == socket_server_interrupt) {
            socket_interrupt = cliente_socket;
            funcion = procesar_conexion_interrupt;
        } else if(server_socket == socket_server_io) {
            socket_io = cliente_socket;
            funcion = procesar_conexion_io;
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

        if (pthread_create(&hilo_cliente, NULL, funcion, (void*)args) != 0) {
            log_error(LOGGER_KERNEL, "[%s] Error al crear hilo para cliente.", server_name);
            free(args->server_name);
            free(args);
            close(cliente_socket);
            continue;
        }

        pthread_detach(hilo_cliente);
        log_info(LOGGER_KERNEL, "[%s] Hilo creado para procesar la conexión.", server_name);
    }
    return 0; // Este punto no se alcanza debido al ciclo infinito.
}

void manejar_comu_memoria() {
    op_code cod;
    while (1) {
        ssize_t bytes_recibidos = recv(socket_memoria, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            if(kernel_terminado) break;
            log_error(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            break;
        }

        switch(cod) {
            case HANDSHAKE_MEMORIA:
                log_info(LOGGER_KERNEL, "Handshake Memoria recibido");
                break;

            case RESPUESTA_PROCESO:
                int rta_p = recibir_entero(socket_memoria);

                pthread_mutex_lock(&mutex_mensaje);
                rta_proceso_memoria = rta_p;
                pthread_mutex_unlock(&mutex_mensaje);

                sem_post(&sem_espacio_memoria);

                break;

            case RESPUESTA_LIBERAR_ESPACIO:
                int rta_liberar = recibir_entero(socket_memoria);

                pthread_mutex_lock(&mutex_mensaje);
                rta_liberar_espacio = rta_liberar;
                pthread_mutex_unlock(&mutex_mensaje);

                sem_post(&sem_liberar_espacio);

                break;

            case RESPUESTA_DUMP_MEMORY:
                int rta_dump = recibir_entero(socket_memoria);

                pthread_mutex_lock(&mutex_mensaje);
                rta_dump_memory = rta_dump;
                pthread_mutex_unlock(&mutex_mensaje);

                sem_post(&sem_dump_memory);

                break;
        
            default:
                log_warning(LOGGER_KERNEL, "Codigo de operacion desconocido (Memoria): %d", cod);
                break;
        }

        if(kernel_terminado) break;
    }
}

void* procesar_conexion_dispatch(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    free(args->server_name);
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            if(kernel_terminado) break;
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            break;
        }

        switch(cod) {

            case HANDSHAKE_DISPATCH:
                char* nombre_cpu = recibir_nombre(socket_cliente);

                t_cpus* cpu_d = malloc(sizeof(t_cpus));
                cpu_d->nombre = strdup(nombre_cpu);
                cpu_d->socket_cpu_dispatch = socket_cliente;
                cpu_d->esta_ocupada = false;
                pthread_mutex_init(&cpu_d->mutex_cpu, NULL);
                
                cpu_actual = cpu_d;

                free(nombre_cpu);
                sem_post(&sem_handshake_cpu);
                break;  
            
            // SYSCALLS
            case SYSCALL_INIT_PROC:
                t_init_proc* init = recibir_init_proc(socket_cliente);
                log_warning(LOGGER_KERNEL, "## (<%d>) - Solicitó syscall: <INIT_PROC>", init->pid);

                t_pcb_kernel* pcb = obtener_proceso(init->pid);
                pcb->pc = init->pc;

                t_pcb_kernel* pcb_inicializado = init_proc(init->path, init->tamanio);
                free(init->path);
                free(init);

                if(pcb_inicializado && general) {
                    int desalojo = manejar_srt(pcb_inicializado);
                    if(desalojo == 1) {
                        if(!esta_en_lista(pcb->pid, cola_exec)) {
                            log_info(LOGGER_KERNEL, "El proceso que hizo INIT_PROC fue desalojado");
                            break;
                        }
                    }
                }

                enviar_proceso_cpu(socket_cliente, pcb);
                break;

            case SYSCALL_IO:
                t_syscall_io* io = recibir_syscall_io(socket_cliente);
                log_warning(LOGGER_KERNEL, "## (<%d>) - Solicitó syscall: <IO %s>", io->pid, io->nombre_io);

                eliminar_pcb_lista(cola_exec, io->pid);

                t_pcb_kernel* pcb_io = obtener_proceso(io->pid);
                pcb_io->pc = io->pc;

                resetear_estimaciones(pcb_io);
                sale_del_estado(pcb_io, EXEC);
                syscall_io(io);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_MEMORY_DUMP:
                t_memory_dump* memory_dump = recibir_memory_dump(socket_cliente);
                log_warning(LOGGER_KERNEL, "## (<%d>) - Solicitó syscall: <DUMP_MEMORY>", memory_dump->pid);

                eliminar_pcb_lista(cola_exec, memory_dump->pid);

                t_pcb_kernel* pcb_dump = obtener_proceso(memory_dump->pid);
                pcb_dump->pc = memory_dump->pc;

                resetear_estimaciones(pcb_dump);
                sale_del_estado(pcb_dump, EXEC);
                dump_memory(pcb_dump);

                free(memory_dump);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_EXIT_PROC:
                uint32_t pid_exit = recibir_pid(socket_cliente);
                log_warning(LOGGER_KERNEL, "## (<%d>) - Solicitó syscall: <EXIT_PROC>", pid_exit);

                eliminar_pcb_lista(cola_exec, pid_exit);

                marcar_cpu_libre(socket_cliente);
                exit_proc(pid_exit);

                break;

            default:
                log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor KERNEL_DISPATCH: %d", cod);
                break;
        }

        if(kernel_terminado) break;
    }
    return NULL;
}

void* procesar_conexion_interrupt(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    free(args->server_name);
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            if(kernel_terminado) break;
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            break;
        }

        switch (cod) {
            case HANDSHAKE_INTERRUPT:
                char* nombre_cpu = recibir_nombre(socket_cliente);

                sem_wait(&sem_handshake_cpu);
                t_cpus* cpu_i = cpu_actual;                
                
                if(strcmp(cpu_i->nombre, nombre_cpu) != 0) {
                    log_error(LOGGER_KERNEL, "El nombre de la CPU no coincide con el esperado. Esperado: %s, Recibido: %s", cpu_i->nombre, nombre_cpu);
                }

                cpu_i->socket_cpu_interrupt = socket_cliente;
                cpu_actual = NULL;
                list_add(lista_cpus, cpu_i);

                log_warning(LOGGER_KERNEL, "Se creo la cpu %s con los sockets disp=%d y int=%d", cpu_i->nombre, cpu_i->socket_cpu_dispatch, cpu_i->socket_cpu_interrupt);

                free(nombre_cpu);
                
                if(list_size(lista_cpus) == cant_cpus) {
                    sem_post(&sem_cpu);
                }
                break;           

            case DEVOLVER_CONTROL_KERNEL:
                t_memory_dump* devolver_control = recibir_memory_dump(socket_cliente); //se llama t_memory_dump porque tiene la misma estructura que cuando se le manda un dump (pid y pc)
                log_warning(LOGGER_KERNEL, "## (<%d>) - Desalojado por algoritmo %s", devolver_control->pid, ALGORITMO_PLANIFICACION);

                eliminar_pcb_lista(cola_exec, devolver_control->pid);

                t_pcb_kernel* pcb_desalojado = obtener_proceso(devolver_control->pid);

                t_metrica* metrica = list_get(pcb_desalojado->metricas, EXEC);
                uint32_t tiempo_ejecucion = calcular_dif_tiempos(metrica->metrica_tiempo->tiempo_inicial, obtener_tiempo_actual());

                pcb_desalojado->pc = devolver_control->pc;
                if(pcb_desalojado->fue_desalojado) {
                    if(pcb_desalojado->estimacion_restante - tiempo_ejecucion < 0) {
                        pcb_desalojado->estimacion_restante = 0;
                    } else {
                        pcb_desalojado->estimacion_restante = pcb_desalojado->estimacion_restante - tiempo_ejecucion;
                    }
                } else {
                    if(pcb_desalojado->estimacion - tiempo_ejecucion < 0) {
                        pcb_desalojado->estimacion_restante = 0;
                    } else {
                        pcb_desalojado->estimacion_restante = pcb_desalojado->estimacion - tiempo_ejecucion;
                    }
                }
                pcb_desalojado->fue_desalojado = true;
                sale_del_estado(pcb_desalojado, EXEC);
                mover_a_ready(pcb_desalojado);

                rta_interrupcion = 1;
                sem_post(&sem_interrupcion);
     
                free(devolver_control);        
                break;

            case RTA_DESALOJO:
                int rta = recibir_entero(socket_cliente);

                rta_interrupcion = rta;

                sem_post(&sem_interrupcion);
                break;

            default:
                log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor KERNEL_INTERRUPT: %d", cod);
                break;
        }

        if(kernel_terminado) break;

    }
    return NULL;
}

void* procesar_conexion_io(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    free(args->server_name);
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            if(kernel_terminado) break;
            eliminar_io(socket_cliente);
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            break;
        }

        switch(cod) {
            case HANDSHAKE_IO:            
                char* nombre_io = recibir_nombre(socket_cliente);

                // TENER EN CUENTA TEMA DE QUE SE CREEN 2 IOS CON MISMO NOMBRE
                t_io* io_nueva = malloc(sizeof(t_io));
                io_nueva->nombre = strdup(nombre_io);
                io_nueva->esta_ocupada = false;
                io_nueva->bloqueados = list_create();
                io_nueva->socket = socket_cliente;

                list_add(lista_ios, io_nueva);
               
                log_info(LOGGER_KERNEL, "Handshake IO '%s' recibido", nombre_io);
                free(nombre_io);
                break;

            case FIN_IO:
                t_proceso_levantado* pcb_levantado = recibir_proceso_levantado(socket_cliente);

                t_io* io = obtener_io(pcb_levantado->nombre_io, socket_cliente);

                manejar_fin_io(pcb_levantado->pid, io);

                free(pcb_levantado->nombre_io);
                free(pcb_levantado);

                //if(se_llamo_mover_excecute == -1) intentar_mover_a_execute();

                break;

            default:
                log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor KERNEL_IO: %d", cod);
                break;
        }

        if(kernel_terminado) break;

    }
    return NULL;
}

void limpiar_proceso(t_pcb_kernel* pcb) {
    eliminar_pcb_lista(lista_procesos, pcb->pid);
    eliminar_pcb_lista(cola_new, pcb->pid);
    eliminar_pcb_lista(cola_ready, pcb->pid);
    eliminar_pcb_lista(cola_exec, pcb->pid);
    eliminar_pcb_lista(cola_blocked, pcb->pid);
    eliminar_pcb_lista(cola_sus_blocked, pcb->pid);
    eliminar_pcb_lista(cola_sus_ready, pcb->pid);
    
    if(pcb->path) {
        free(pcb->path);
        pcb->path = NULL;
    }
    
    if(pcb->metricas) {
        for(int i=0; i < list_size(pcb->metricas); i++) {
            t_metrica* met = list_get(pcb->metricas, i);
            if(met) {
                if(met->metrica_estado) free(met->metrica_estado);
                if(met->metrica_tiempo) free(met->metrica_tiempo);
                free(met);
            }
        }
        list_destroy(pcb->metricas);
        pcb->metricas = NULL;
    }

    free(pcb);
}

void enviar_desconexiones() {
    enviar_desconexion(socket_memoria);

    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        enviar_desconexion(cpu->socket_cpu_dispatch);
    }

    for(int i=0; i < list_size(lista_ios); i++) {
        t_io* io = list_get(lista_ios, i);
        enviar_desconexion(io->socket);
    }

    log_info(LOGGER_KERNEL, "Se enviaron las desconexiones a los modulos");
}

void destruir_semaforos_y_mutexs() {
    sem_destroy(&sem_io);
    sem_destroy(&sem_cpu);
    sem_destroy(&sem_respuesta_io);
    sem_destroy(&sem_handshake_cpu);
    sem_destroy(&sem_espacio_memoria);
    sem_destroy(&sem_liberar_espacio);
    sem_destroy(&sem_dump_memory);

    pthread_mutex_destroy(&mutex_cola_blocked);
    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_exec);
    pthread_mutex_destroy(&mutex_cola_ready);
    pthread_mutex_destroy(&mutex_lista_proceso);
    pthread_mutex_destroy(&mutex_lista_cpus);
    pthread_mutex_destroy(&mutex_mensaje);
    pthread_mutex_destroy(&mutex_pid);
    pthread_mutex_destroy(&mutex_cola_sus_ready);
    pthread_mutex_destroy(&mutex_lista_ios);
    pthread_mutex_destroy(&mutex_srt);

    log_info(LOGGER_KERNEL, "Se destruyeron los mutex y semaforos");
}

void limpiar_y_destruir_listas() {
    for(int i=0; i < list_size(lista_cpus); i++) {
        t_cpus* cpu = list_get(lista_cpus, i);
        if(cpu->nombre) {
            free(cpu->nombre);
        }
        close(cpu->socket_cpu_dispatch);
        close(cpu->socket_cpu_interrupt);
        free(cpu);
    }
    list_destroy(lista_cpus);

    for(int i=0; i < list_size(lista_procesos); i++) {
        t_pcb_kernel* pcb = list_get(lista_procesos, i);
        limpiar_proceso(pcb);
        i--;
    }
    list_destroy(lista_procesos);

    for(int i=0; i < list_size(lista_ios); i++) {
        t_io* io = list_get(lista_ios, i);
        if(io->nombre) {
            free(io->nombre);
        }
        if(io->bloqueados) {
            list_destroy(io->bloqueados);
        }
        close(io->socket);
        free(io);
    }
    list_destroy(lista_ios);

    log_info(LOGGER_KERNEL, "Se destruyeron las listas");
}

void limpiar_y_destruir_colas() {
    list_destroy(cola_new);
    list_destroy(cola_ready);
    list_destroy(cola_exec);
    list_destroy(cola_blocked);
    list_destroy(cola_sus_blocked);
    list_destroy(cola_sus_ready);

    log_info(LOGGER_KERNEL, "Se destruyeron las colas");
}


void terminar_kernel() {
    kernel_terminado = true;
    log_info(LOGGER_KERNEL, "Iniciando terminación del kernel");

    // 1. Enviar señal de terminación a todos los módulos
    enviar_desconexiones();

    // 2. Esperar a que los hilos terminen
    pthread_join(hilo_com_memoria, NULL);
    pthread_join(hilo_server_dispatch, NULL);
    pthread_join(hilo_server_interrupt, NULL);
    pthread_join(hilo_server_io, NULL);

    // 3. Cerrar sockets
    close(socket_server_dispatch);
    close(socket_server_interrupt);
    close(socket_server_io);
    close(socket_memoria);

    // 4. Destruir estructuras
    destruir_semaforos_y_mutexs();
    limpiar_y_destruir_listas();
    limpiar_y_destruir_colas();

    // 5. Liberar recursos finales
    config_destroy(CONFIG_KERNEL);
    
    log_warning(LOGGER_KERNEL, "Kernel terminado exitosamente");
    log_destroy(LOGGER_KERNEL);
    exit(EXIT_SUCCESS);
}
