#include "include/gestor.h"

bool hay_syscall = false;
bool hay_interrupcion = false;
bool modifico_cache = false;
int TAM_PAGINA;
int ENTRADAS_POR_TABLA;
int CANT_NIVELES;

// Ciclo de Instruccion
void ejecutar_ciclo_instruccion(t_pcb_cpu* pcb) {
    if(cpu_terminada) return;
    log_info(LOGGER_CPU, "Se va a ejecutar el ciclo de instruccion para el pid %d", pcb->pid);
    pthread_mutex_lock(&mutex_syscall);
    hay_syscall = false;
    pthread_mutex_unlock(&mutex_syscall);

    pthread_mutex_lock(&mutex_interrupcion);
    hay_interrupcion = false;
    pthread_mutex_unlock(&mutex_interrupcion);
    while(1) {

        t_instruccion* inst = fetch(pcb->pid, pcb->pc);
        if (!inst) {
            log_error(LOGGER_CPU, "Error al obtener la instrucción. Terminando ciclo.");
            free(pcb);
            return;
        }

        execute(socket_interrupt_kernel, inst, pcb);

        pthread_mutex_lock(&mutex_syscall);
        if(hay_syscall) {
            pthread_mutex_lock(&mutex_interrupcion);
            if(hay_interrupcion) {
                hay_interrupcion = false;
                enviar_respuesta(socket_interrupt_kernel, LOGGER_CPU, RTA_DESALOJO, 0);
            }
            pthread_mutex_unlock(&mutex_interrupcion);

            pthread_mutex_unlock(&mutex_syscall);
            log_warning(LOGGER_CPU, "Ocurrio una syscall");
            liberar_instruccion(inst);
            free(pcb);
            return;
        }
        pthread_mutex_unlock(&mutex_syscall);

        // Verifica si se necesita realizar un check_interrupt
        pthread_mutex_lock(&mutex_interrupcion);
        if(check_interrupt(pcb, inst)) {
            pthread_mutex_unlock(&mutex_interrupcion);
            log_warning(LOGGER_CPU, "Ocurrio una interrupcion");
            free(pcb);
            return;
        }
        pthread_mutex_unlock(&mutex_interrupcion);

        liberar_instruccion(inst);
    }
}

t_instruccion* fetch(uint32_t pid, int pc) {
    log_info(LOGGER_CPU, "## PID: <%d> - FETCH - Program Counter: <%d>", pid, pc);
    pedir_instruccion_memoria(pid, pc);

    sem_wait(&sem_instruccion);

    pthread_mutex_lock(&mutex_respuesta);
    t_instruccion* inst = inst_actual;
    inst_actual = NULL;
    pthread_mutex_unlock(&mutex_respuesta);

    return inst;
}

void execute(int socket, t_instruccion* inst, t_pcb_cpu* pcb) {
    instrucciones codigo = string_to_enum(inst->nombre);
    switch (codigo) {
        case NOOP:
            // No hace nada
            logear_y_sumar_pc(pcb, inst);
            break;
        
        case WRITE:
            write_mem(pcb, inst);
            logear_y_sumar_pc(pcb, inst);
            break;

        case READ:
            read_mem(pcb, inst);
            logear_y_sumar_pc(pcb, inst);
            break;

        case GOTO:
            logear_y_sumar_pc(pcb, inst);
            inst_goto(pcb, inst);
            break;

        // Syscalls
        case IO:
            pthread_mutex_lock(&mutex_syscall);
            hay_syscall = true;
            pthread_mutex_unlock(&mutex_syscall);

            logear_y_sumar_pc(pcb, inst);
            io(pcb, inst);
            break;

        case INIT_PROC:
            pthread_mutex_lock(&mutex_syscall);
            hay_syscall = true;
            pthread_mutex_unlock(&mutex_syscall);

            logear_y_sumar_pc(pcb, inst);
            init_proc(pcb, inst);
            break;

        case DUMP_MEMORY:
            pthread_mutex_lock(&mutex_syscall);
            hay_syscall = true;
            pthread_mutex_unlock(&mutex_syscall);

            logear_y_sumar_pc(pcb, inst);
            dump_memory(pcb, inst);
            break;

        case INST_EXIT:
            pthread_mutex_lock(&mutex_syscall);
            hay_syscall = true;
            pthread_mutex_unlock(&mutex_syscall);

            logear_y_sumar_pc(pcb, inst);
            exit_proc(pcb, inst);
            break;

        default:
            break;
    }
}

instrucciones string_to_enum(char* nombre) {
    if (strcmp(nombre, "NOOP") == 0) {
        return NOOP;
    } else if (strcmp(nombre, "WRITE") == 0) {
        return WRITE;
    } else if (strcmp(nombre, "READ") == 0) {
        return READ;
    } else if (strcmp(nombre, "GOTO") == 0) {
        return GOTO;
    } else if (strcmp(nombre, "IO") == 0) {
        return IO;
    } else if (strcmp(nombre, "INIT_PROC") == 0) {
        return INIT_PROC;
    } else if (strcmp(nombre, "DUMP_MEMORY") == 0) {
        return DUMP_MEMORY;
    } else if (strcmp(nombre, "EXIT") == 0) {
        return INST_EXIT;
    } else {
        return ERROR_INSTRUCCION;
    }
}

bool check_interrupt(t_pcb_cpu* pcb_actual, t_instruccion* inst_actual) {
    if(hay_interrupcion) {
        devolver_control_a_kernel(pcb_actual);
        liberar_instruccion(inst_actual);
        hay_interrupcion = false;
        return true;
    }
    return false;
}

void liberar_instruccion(t_instruccion* inst) {
    free(inst->nombre);
    free(inst->param1);
    free(inst->param2);
    free(inst);
}

void logear_y_sumar_pc(t_pcb_cpu* pcb, t_instruccion* inst) {
    if(strcmp(inst->param1, "") == 0) {
        log_warning(LOGGER_CPU, "## PID: <%d> - Ejecutando: <%s>", pcb->pid, inst->nombre);
    } else if(strcmp(inst->param2, "") == 0) {
        log_warning(LOGGER_CPU, "## PID: <%d> - Ejecutando: <%s> - <%s>", pcb->pid, inst->nombre, inst->param1);
    } else {
        log_warning(LOGGER_CPU, "## PID: <%d> - Ejecutando: <%s> - <%s> - <%s>", pcb->pid, inst->nombre, inst->param1, inst->param2);
    }
    pcb->pc++;
}

// TODO: De esta manera, al momento de acceder a una página primero se deberá verificar la caché 
// de páginas, luego la TLB y como última instancia la tabla de páginas en memoria.
// Instrucciones
// Inst -> param1 = direccion logica y param2 = datos string 
void write_mem(t_pcb_cpu* pcb, t_instruccion* inst) {
    t_direccion_logica* direccion_logica = calcular_direccion_logica(inst->param1);

    bool encontro_cache = false;
    int posicion_cache = buscar_en_cache(pcb->pid, direccion_logica->nro_pag);
    if(posicion_cache == -1) {
        if(ENTRADAS_CACHE > 0) {
            posicion_cache = agregar_a_cache(pcb->pid, direccion_logica->nro_pag, inst->param2, true);
        }
    } else {
        encontro_cache = true;
    }

    int marco = buscar_en_tlb(pcb->pid, direccion_logica->nro_pag);
    if(marco == -1) { //tlb miss
        pedir_marco(pcb->pid, direccion_logica);
        
        sem_wait(&sem_marco);
        marco = marco_recibido;

        if(ENTRADAS_TLB > 0) {
            agregar_a_tlb(pcb->pid, direccion_logica->nro_pag, marco);
        }
    }

    log_warning(LOGGER_CPU, "PID: <%d> - OBTENER MARCO - Página: <%d> - Marco: <%d>", pcb->pid, direccion_logica->nro_pag, marco);
    
    char* contenido = strdup(inst->param2);
    if(ENTRADAS_CACHE > 0) {
        t_entrada_cache* entrada_cache = list_get(cache, posicion_cache);
        if(encontro_cache) {
            entrada_cache->bit_modificado = 1;
            entrada_cache->contenido = contenido;
        }
        list_replace(cache, posicion_cache, entrada_cache);
        modifico_cache = true;

        log_warning(LOGGER_CPU, "PID: <%d> - Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>", 
                    pcb->pid, marco, entrada_cache->contenido);
    } else {
        enviar_write_mem(pcb->pid, marco, contenido);
        log_warning(LOGGER_CPU, "PID: <%d> - Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>", 
            pcb->pid, marco, contenido);
    }    
}

// Inst -> param1 = direccion logica y param2 = tamanio de lo que se quiere leer
// CUIDADO CON EL SEGUNDO PARAMETRO DEL READ SI TRATA DE LEER MAS CARACTERES
// QUE LOS QUE LA PALABRA TIENE PORQUE AHI PUEDE SER QUE TENGA QUE LEER DE LA PROXIMA PAGINA
void read_mem(t_pcb_cpu* pcb, t_instruccion* inst) {
    t_direccion_logica* direccion_logica = calcular_direccion_logica(inst->param1);

    char* contenido;
    int posicion_cache = buscar_en_cache(pcb->pid, direccion_logica->nro_pag);
    if(posicion_cache == -1) {
        pedir_contenido(pcb->pid, direccion_logica->nro_pag);

        sem_wait(&sem_contenido);
        contenido = strdup(contenido_recibido);
        free(contenido_recibido);

        if(ENTRADAS_CACHE > 0) {
            posicion_cache = agregar_a_cache(pcb->pid, direccion_logica->nro_pag, contenido, false);
        }
    }

    int marco = buscar_en_tlb(pcb->pid, direccion_logica->nro_pag);
    if(marco == -1) { //tlb miss
        pedir_marco(pcb->pid, direccion_logica);
        
        sem_wait(&sem_marco);
        uint32_t marco = marco_recibido;

        if(ENTRADAS_TLB > 0) {
            agregar_a_tlb(pcb->pid, direccion_logica->nro_pag, marco);
        }
    }

    log_warning(LOGGER_CPU, "PID: <%d> - OBTENER MARCO - Página: <%d> - Marco: <%d>", pcb->pid, direccion_logica->nro_pag, marco);

    if(ENTRADAS_CACHE > 0) {
        t_entrada_cache* entrada_cache = list_get(cache, posicion_cache);
    
        log_warning(LOGGER_CPU, "PID: <%d> - Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>", 
                    pcb->pid, marco, entrada_cache->contenido);
    } else {
        log_warning(LOGGER_CPU, "PID: <%d> - Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>", 
            pcb->pid, marco, contenido);
    }
}

t_direccion_logica* calcular_direccion_logica(char* dir_logica) {
    int direccion_logica = atoi(dir_logica);
    t_direccion_logica* dir = malloc(sizeof(t_direccion_logica));
    
    dir->nro_pag = (uint32_t) direccion_logica / TAM_PAGINA;
    dir->desplazamiento = (uint32_t) direccion_logica % TAM_PAGINA;

    dir->entradas_por_nivel = malloc(sizeof(uint32_t) * CANT_NIVELES);

    for (int i = 0; i < CANT_NIVELES; i++) {
        int divisor = (int) pow(ENTRADAS_POR_TABLA, (CANT_NIVELES - 1 - i));
        dir->entradas_por_nivel[i] = (int) floor(dir->nro_pag / divisor) % ENTRADAS_POR_TABLA;
    }

    return dir;
}


void inst_goto(t_pcb_cpu* pcb, t_instruccion* inst) {
    int nuevo_pc = atoi(inst->param1);
    if(nuevo_pc >= 0) {
        pcb->pc = nuevo_pc;
        return;
    }
    log_error(LOGGER_CPU, "Pasaste un nro negativo");
}

void io(t_pcb_cpu* pcb, t_instruccion* inst) {
    enviar_syscall_io_kernel(socket_dispatch_kernel, pcb, inst);
}

void init_proc(t_pcb_cpu* pcb, t_instruccion* inst) {
    enviar_syscall_init_kernel(socket_dispatch_kernel, pcb, inst);
}

void dump_memory(t_pcb_cpu* pcb, t_instruccion* inst) {
    enviar_syscall_dump_kernel(socket_dispatch_kernel, pcb);
}

void exit_proc(t_pcb_cpu* pcb, t_instruccion* inst) {
    enviar_syscall_exit_kernel(socket_dispatch_kernel, pcb);
}