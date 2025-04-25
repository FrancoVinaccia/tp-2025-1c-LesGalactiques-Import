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

pthread_mutex_t mutex_mensaje;

t_cpus* cpu_actual;
int rta_proceso_memoria;
int rta_liberar_espacio;
int rta_dump_memory;
bool esperando_fin_io = false;

int main(int argc, char* argv[]){

    if(argc != 3) {
        printf("Uso: %s [archivo_pseudocodigo] [tamanio_proceso]\n", argv[0]);
        return -1;
    }

    int tamanio_proceso = atoi(argv[2]);
    
    inicializar_config("kernel"); //el "kernel" es para caso de ejemplo
    log_info(LOGGER_KERNEL, "Iniciando KERNEL \n");
    
    iniciar_conexiones();
    iniciar_kernel();

    sem_wait(&sem_cpu);

    t_pcb_kernel* pcb = crear_proceso(argv[1], tamanio_proceso);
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
    
    IP_MEMORIA = config_get_string_value(CONFIG_KERNEL, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(CONFIG_KERNEL, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(CONFIG_KERNEL, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_PLANIFICACION");
    ALGORITMO_COLA_NEW = config_get_string_value(CONFIG_KERNEL, "ALGORITMO_COLA_NEW");
    TIEMPO_SUSPENSION = config_get_int_value(CONFIG_KERNEL,"TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(CONFIG_KERNEL, "LOG_LEVEL");

    IP_KERNEL = config_get_string_value(CONFIG_KERNEL, "IP_KERNEL");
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

void iniciar_kernel() {
    sem_init(&sem_io, 0, 0);
    sem_init(&sem_cpu, 0, 0);
    sem_init(&sem_respuesta_io, 0, 0);
    sem_init(&sem_handshake_cpu, 0, 0);
    sem_init(&sem_espacio_memoria, 0, 0);
    sem_init(&sem_liberar_espacio, 0, 0);
    sem_init(&sem_dump_memory, 0, 0);

    lista_cpus = list_create();
    lista_procesos = list_create();
    lista_ios = list_create();
    cola_new = list_create();
    cola_exec = list_create();
    cola_ready = list_create();
    cola_blocked = list_create();
    cola_sus_blocked = list_create();
    cola_sus_ready = list_create();

    pthread_mutex_init(&mutex_cola_blocked, NULL);
    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_exec, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_lista_proceso, NULL);
    pthread_mutex_init(&mutex_lista_cpus, NULL);
    pthread_mutex_init(&mutex_mensaje, NULL);
    pthread_mutex_init(&mutex_pid, NULL);
    pthread_mutex_init(&mutex_cola_sus_ready, NULL);
}

void* manejar_comunicaciones_memoria() {
    manejar_comu_memoria();
    return NULL; 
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
    }
}

void* procesar_conexion_dispatch(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    char* server_name = strdup(args->server_name);
    free(args->server_name);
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

            case HANDSHAKE_DISPATCH:
                char* nombre_cpu = recibir_nombre(socket_cliente);

                t_cpus* cpu_d = malloc(sizeof(t_cpus));
                cpu_d->nombre = nombre_cpu;
                cpu_d->socket_cpu_dispatch = socket_cliente;
                cpu_d->esta_ocpuada = false;
                cpu_actual = cpu_d;

                sem_post(&sem_handshake_cpu);
                break;  
            
            // SYSCALLS
            // TODO: MARCAR CPU COMO LIBRE
            case SYSCALL_INIT_PROC:
                t_init_proc* init = recibir_init_proc(socket_cliente);
                eliminar_pcb_lista(cola_exec, init->pid);

                t_pcb_kernel* pcb = obtener_proceso(init->pid);
                pcb->pc = init->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall init_proc");

                init_proc(init->path, init->tamanio);
                free(init);

                sale_del_estado(pcb, EXEC);
                mover_a_ready(pcb);
                
                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_IO:
                t_syscall_io* io = recibir_syscall_io(socket_cliente);
                eliminar_pcb_lista(cola_exec, io->pid);

                t_pcb_kernel* pcb_io = obtener_proceso(io->pid);
                pcb_io->pc = io->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall io %s", io->nombre_io);

                syscall_io(io->nombre_io, io->milisegundos, io->pid);

                free(io->nombre_io);
                free(io);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_MEMORY_DUMP:
                t_memory_dump* memory_dump = recibir_memory_dump(socket_cliente);
                eliminar_pcb_lista(cola_exec, memory_dump->pid);

                t_pcb_kernel* pcb_dump = obtener_proceso(memory_dump->pid);
                pcb_dump->pc = memory_dump->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall memory_dump");

                dump_memory(pcb_dump);

                free(memory_dump);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_EXIT_PROC:
                uint32_t pid_exit = recibir_pid(socket_cliente);
                eliminar_pcb_lista(cola_exec, pid_exit);

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall exit_proc");

                marcar_cpu_libre(socket_cliente);
                exit_proc(pid_exit);

                break;

            default:
                log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor %s: %d", server_name, cod);
                break;
        }
    }
    return NULL;
}

void* procesar_conexion_interrupt(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    //char* server_name = strdup(args->server_name);
    free(args->server_name);
    free(args);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            //terminar_cpu();
            break;
        }

        switch (cod) {
            case HANDSHAKE_INTERRUPT:
                sem_wait(&sem_handshake_cpu);
                t_cpus* cpu_i = cpu_actual;                
                
                cpu_i->socket_cpu_interrupt = socket_cliente;
                cpu_actual = NULL;
                list_add(lista_cpus, cpu_i);

                log_warning(LOGGER_KERNEL, "Se creo la cpu %s con los sockets disp=%d y int=%d", cpu_i->nombre, cpu_i->socket_cpu_dispatch, cpu_i->socket_cpu_interrupt);

                if(list_size(lista_cpus) == 1) {
                    sem_post(&sem_cpu);
                }
                break;        

            case DEVOLVER_CONTROL_KERNEL:
                // recibir_devolucion_control

                intentar_mover_a_execute();
                marcar_cpu_libre(socket_cliente);
                break;

            default:
                // Interrupt recibe codigos rarisimos
                //log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor %s: %d", server_name, cod);
                break;
        }
    }
    return NULL;
}

void* procesar_conexion_io(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    char* server_name = strdup(args->server_name);
    free(args->server_name);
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
            case HANDSHAKE_IO:            
                char* nombre_io = recibir_nombre(socket_cliente);

                // TENER EN CUENTA TEMA DE QUE SE CREEN 2 IOS CON MISMO NOMBRE
                t_io* io_nueva = malloc(sizeof(t_io));
                io_nueva->nombre = malloc(strlen(nombre_io));
                io_nueva->nombre = nombre_io;
                io_nueva->esta_ocpuada = false;
                io_nueva->bloqueados = list_create();
                io_nueva->socket = socket_cliente;

                list_add(lista_ios, io_nueva);
               
                log_info(LOGGER_KERNEL, "Handshake IO %s recibido", nombre_io);

                break;

            case FIN_IO:
                uint32_t pid = recibir_pid(socket_cliente);

                log_warning(LOGGER_KERNEL, "## (<%d>) finalizó IO y pasa a READY", pid);

                manejar_fin_io(pid);

                intentar_mover_a_execute();

                break;

            default:
                log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor %s: %d", server_name, cod);
                break;
        }
    }
    return NULL;
}

void* procesar_conexion_kernel(void* void_args) {
    t_procesar_conexion_args *args = (t_procesar_conexion_args *)void_args;
    int socket_cliente = args->fd;
    char* server_name = strdup(args->server_name);
    free(args->server_name);
    free(args);
    //crear_hilo_para_respuesta(socket_cliente);

    op_code cod;
    while(1) {
        ssize_t bytes_recibidos = recv(socket_cliente, &cod, sizeof(op_code), MSG_WAITALL);
        if (bytes_recibidos != sizeof(op_code)) {
            log_warning(LOGGER_KERNEL, "CLIENTE DESCONECTADO");
            //terminar_cpu();
            break;
        }

        switch(cod) {
            case HANDSHAKE_IO:            
                char* nombre_io = recibir_nombre(socket_cliente);

                // TENER EN CUENTA TEMA DE QUE SE CREEN 2 IOS CON MISMO NOMBRE
                t_io* io_nueva = malloc(sizeof(t_io));
                io_nueva->nombre = malloc(strlen(nombre_io));
                io_nueva->nombre = nombre_io;
                io_nueva->esta_ocpuada = false;
                io_nueva->bloqueados = list_create();
                io_nueva->socket = socket_cliente;

                list_add(lista_ios, io_nueva);
               
                log_info(LOGGER_KERNEL, "Handshake IO %s recibido", nombre_io);

                break;

            case FIN_IO:
                uint32_t pid = recibir_pid(socket_cliente);

                log_warning(LOGGER_KERNEL, "## (<%d>) finalizó IO y pasa a READY", pid);

                manejar_fin_io(pid);

                break;

            case HANDSHAKE_DISPATCH:
                char* nombre_cpu = recibir_nombre(socket_cliente);

                t_cpus* cpu_d = malloc(sizeof(t_cpus));
                cpu_d->nombre = nombre_cpu;
                cpu_d->socket_cpu_dispatch = socket_cliente;
                cpu_d->esta_ocpuada = false;
                cpu_actual = cpu_d;

                sem_post(&sem_handshake_cpu);
                break;

            case HANDSHAKE_INTERRUPT:
                sem_wait(&sem_handshake_cpu);
                t_cpus* cpu_i = cpu_actual;                
                
                cpu_i->socket_cpu_interrupt = socket_cliente;
                cpu_actual = NULL;
                list_add(lista_cpus, cpu_i);

                log_warning(LOGGER_KERNEL, "Se creo la cpu %s con los sockets disp=%d y int=%d", cpu_i->nombre, cpu_i->socket_cpu_dispatch, cpu_i->socket_cpu_interrupt);

                if(list_size(lista_cpus) == 1) {
                    sem_post(&sem_cpu);
                }
                break;        

            case DEVOLVER_CONTROL_KERNEL:
                // recibir_devolucion_control

                intentar_mover_a_execute();
                marcar_cpu_libre(socket_cliente);
                break;
            
            // SYSCALLS
            // TODO: MARCAR CPU COMO LIBRE
            case SYSCALL_INIT_PROC:
                t_init_proc* init = recibir_init_proc(socket_cliente);
                eliminar_pcb_lista(cola_exec, init->pid);

                t_pcb_kernel* pcb = obtener_proceso(init->pid);
                pcb->pc = init->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall init_proc");

                init_proc(init->path, init->tamanio);
                free(init->path);
                free(init);

                sale_del_estado(pcb, EXEC);
                mover_a_ready(pcb);
                
                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_IO:
                t_syscall_io* io = recibir_syscall_io(socket_cliente);
                eliminar_pcb_lista(cola_exec, io->pid);

                t_pcb_kernel* pcb_io = obtener_proceso(io->pid);
                pcb_io->pc = io->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall io %s", io->nombre_io);

                syscall_io(io->nombre_io, io->milisegundos, io->pid);

                free(io->nombre_io);
                free(io);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_MEMORY_DUMP:
                t_memory_dump* memory_dump = recibir_memory_dump(socket_cliente);
                eliminar_pcb_lista(cola_exec, memory_dump->pid);

                t_pcb_kernel* pcb_dump = obtener_proceso(memory_dump->pid);
                pcb_dump->pc = memory_dump->pc;

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall memory_dump");

                dump_memory(pcb_dump);

                free(memory_dump);

                marcar_cpu_libre(socket_cliente);
                intentar_mover_a_execute();
                break;

            case SYSCALL_EXIT_PROC:
                uint32_t pid_exit = recibir_pid(socket_cliente);
                eliminar_pcb_lista(cola_exec, pid_exit);

                log_info(LOGGER_KERNEL, "Se ejecuta la syscall exit_proc");

                marcar_cpu_libre(socket_cliente);
                exit_proc(pid_exit);

                break;

            default:
                if(strcmp(server_name, "KERNEL_INTERRUPT") != 0) {
                    log_warning(LOGGER_KERNEL, "Codigo desconocido del Servidor %s: %d", server_name, cod);
                }
                break;
        }
    }
    return NULL;
}

void crear_hilo_para_respuesta(int cliente_socket) {
    pthread_t hilo_respuesta;

    t_procesar_conexion_args *args = malloc(sizeof(t_procesar_conexion_args));
        if (!args) {
            log_error(LOGGER_KERNEL, "Error al asignar memoria para las respuestas.");
            close(cliente_socket);
            return;
        }

        args->log = LOGGER_KERNEL;
        args->fd = cliente_socket;

        if (pthread_create(&hilo_respuesta, NULL, procesar_mensajes_respuestas, (void*)args) != 0) {
            log_error(LOGGER_KERNEL, "Error al crear hilo para cliente.");
            
            free(args);
            close(cliente_socket);
            return;
        }

        pthread_detach(hilo_respuesta);
}

void* procesar_mensajes_respuestas(void* void_args) {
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

        switch (cod) {

            case RESPUESTA_IO:
                int rta = recibir_entero(socket_cliente);

                if(rta == 1) {
                    // pasa el proceso a estado haciendo_io
                    // ejecuta el proximo
                    log_warning(LOGGER_KERNEL, "Se ejecuta el zzz");
                } else if(rta == 0){
                    // pone el proceso en blocked_por_io_ocupado
                    // ejecuta el proximo
                    log_warning(LOGGER_KERNEL, "Alguien mas esta haciendo el zzz");
                }

                sem_post(&sem_respuesta_io);

                break;
            
            default:
                log_warning(LOGGER_KERNEL, "Codigo de operacion desconocido (Respuesta): %d", cod);
                break;
            }
    }
    return NULL;
}