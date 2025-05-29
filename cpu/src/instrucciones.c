#include "include/gestor.h"

bool hay_syscall = false;
bool hay_interrupcion = false;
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
            /* code */
            logear_y_sumar_pc(pcb, inst);
            break;

        case READ:
            /* code */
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
        log_info(LOGGER_CPU, "## Llega interrupción al puerto Interrupt");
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

// TODO:
// Instrucciones
// Inst -> param1 = direccion logica y param2 = datos string 
void write_mem(t_pcb_cpu* pcb, t_instruccion* inst) {
    t_direccion_logica* direccion_logica = calcular_direccion_logica(inst->param1);

    int marco = buscar_en_tlb(pcb->pid, direccion_logica->nro_pag);
    if(marco == -1) { //tlb miss
        // mandar mmu que te traduzca y te devuelva la fisica (marco)
        // enviar_direccion_logica_memoria(pid, direccion_logica)
        // sem_wait()
        // marco = respuesta_de_memoria;
        // agregar_a_tlb(pcb->pid, direccion_logica->nro_pag, marco);
    }

    // posicion_cache = buscar_posicion_en_cache(pcb->pid, direccion_logica->nro_pag);
    // if (posicion_cache == -1){ MISS
    //  buscas la pagina a remplazar
    //  envias a memoria el valor si fue modificado
    //  esperas la respuesta de memoria por si salio todo bien
    //  posicion_cache = agregar_pagina_cache
    // }

    // memoria[posicion_cache] = inst->param2
}

// Inst -> param1 = direccion logica y param2 = tamanio de lo que se quiere leer
// CUIDADO CON EL SEGUNDO PARAMETRO DEL READ SI TRATA DE LEER MAS CARACTERES
// QUE LOS QUE LA PALABRA TIENE PORQUE AHI PUEDE SER QUE TENGA QUE LEER DE LA PROXIMA PAGINA
void read_mem(t_pcb_cpu* pcb, t_instruccion* inst) {
    t_direccion_logica* direccion_logica = calcular_direccion_logica(inst->param1);

    int marco = buscar_en_tlb(pcb->pid, direccion_logica->nro_pag);
    if(marco == -1) { //tlb miss
        // mandar mmu que te traduzca y te devuelva la fisica (marco)
        // enviar_direccion_logica_memoria(pid, direccion_logica)
        // sem_wait()
        // marco = respuesta_de_memoria;
        // agregar_a_tlb(pcb->pid, direccion_logica->nro_pag, marco);
    }

    // posicion_cache = buscar_posicion_en_cache(pcb->pid, direccion_logica->nro_pag);
    // if (posicion_cache == -1){ MISS
    //      preguntas a memoria por el contenido de esa pagina
    //      sem_wait()
    //      agregar_a_cache()
    // }

    // return memoria[posicion_cache]
}

t_direccion_logica* calcular_direccion_logica(char* dir_logica) {
    int direccion_logica = atoi(dir_logica);
    t_direccion_logica* dir = malloc(sizeof(t_direccion_logica));
    
    dir->nro_pag = (uint32_t) direccion_logica / TAM_PAGINA;
    dir->desplazamiento = (uint32_t) direccion_logica % TAM_PAGINA;

    dir->entradas_por_nivel = malloc(sizeof(uint32_t) * CANT_NIVELES);

    for (int i = 0; i < CANT_NIVELES; i++) {
        int divisor = ENTRADAS_POR_TABLA ^ (ENTRADAS_POR_TABLA - i);
        dir->entradas_por_nivel[i] = (dir->nro_pag / divisor) % ENTRADAS_POR_TABLA;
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