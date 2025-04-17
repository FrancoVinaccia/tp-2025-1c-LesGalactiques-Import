#include "include/gestor.h"

t_pcb_kernel* init_proc(char* path, int tamanio) {
    t_pcb_kernel* pcb = crear_proceso(path, tamanio);
    return pcb;
}

void io() {

}

void dump_memory() {

}