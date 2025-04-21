#include "include/gestor.h"

bool hay_syscall = false;
bool hay_interrupcion = false;

t_pcb_cpu* obtener_proceso(uint32_t pid) {
    if(pid > list_size(lista_procesos) - 1) {
        t_pcb_cpu* pcb = malloc(sizeof(t_pcb_cpu));
        pcb->pid = pid;
        pcb->pc = 0;
        list_add(lista_procesos, pcb);
        return pcb;
    } else {
        t_pcb_cpu* pcb = list_get(lista_procesos, pid);
        return pcb;
    }
    return NULL;
}

// Ciclo de Instruccion
void ejecutar_ciclo_instruccion(t_pcb_cpu* pcb) {
    while(1) {
        t_instruccion* inst = fetch(pcb->pid, pcb->pc);
        if (!inst) {
            log_error(LOGGER_CPU, "Error al obtener la instrucción. Terminando ciclo.");
            return;
        }

        execute(socket_interrupt_kernel, inst, pcb);

        pthread_mutex_lock(&mutex_syscall);
        if(hay_syscall) {
            pthread_mutex_unlock(&mutex_syscall);
            liberar_instruccion(inst);
            return;
        }
        pthread_mutex_unlock(&mutex_syscall);

        // Verifica si se necesita realizar un check_interrupt
        pthread_mutex_lock(&mutex_interrupcion);
        if(check_interrupt(pcb, inst)) {
            pthread_mutex_unlock(&mutex_interrupcion);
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
            /* code */
            break;
        
        case WRITE:
            /* code */
            break;

        case READ:
            /* code */
            break;

        case GOTO:
            /* code */
            break;

        // Syscalls
        case IO:
            /* code */
            break;

        case INIT_PROC:
            /* code */
            break;

        case DUMP_MEMORY:
            /* code */
            break;

        case INST_EXIT:
            /* code */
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
        devolver_control_a_kernel(pcb_actual, inst_actual);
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