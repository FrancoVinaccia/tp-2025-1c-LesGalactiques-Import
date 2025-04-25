#include "include/gestor.h"

// RECIBIR PAQUETES
char* recibir_nombre(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    char* nombre_io = deserializar_nombre(paquete->buffer);
    eliminar_paquete(paquete);
    return nombre_io;
}

char* deserializar_nombre(t_buffer* buffer) {
	void* stream = buffer->stream;
	int desplazamiento = 0;
    
    uint32_t tamanio_nombre;
    memcpy(&tamanio_nombre, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    char* nombre_io = malloc(tamanio_nombre);
    memcpy(nombre_io, stream + desplazamiento, tamanio_nombre);

    return nombre_io;
}

t_init_proc* recibir_init_proc(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_init_proc* init_proc = deserializar_init_proc(paquete->buffer);
    eliminar_paquete(paquete);
    return init_proc;
}

t_init_proc* deserializar_init_proc(t_buffer* buffer) {
    void* stream = buffer->stream;
	int desplazamiento = 0;
    t_init_proc* init_proc = malloc(sizeof(t_init_proc));

    memcpy(&init_proc->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&init_proc->pc, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    int tam_path;
    memcpy(&tam_path, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    init_proc->path = malloc(tam_path);
    memcpy(init_proc->path, stream + desplazamiento, tam_path);
    desplazamiento += tam_path;

    memcpy(&init_proc->tamanio, stream + desplazamiento, sizeof(int));

    return init_proc;
}

t_syscall_io* recibir_syscall_io(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_syscall_io* syscall_io = deserializar_syscall_io(paquete->buffer);
    eliminar_paquete(paquete);
    return syscall_io;
}

t_syscall_io* deserializar_syscall_io(t_buffer* buffer) {
    void* stream = buffer->stream;
    int desplazamiento = 0;
    t_syscall_io* syscall_io = malloc(sizeof(t_syscall_io));

    memcpy(&syscall_io->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&syscall_io->pc, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    int tam_nombre_io;
    memcpy(&tam_nombre_io, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    syscall_io->nombre_io = malloc(tam_nombre_io);
    memcpy(syscall_io->nombre_io, stream + desplazamiento, tam_nombre_io);
    desplazamiento += tam_nombre_io;

    memcpy(&syscall_io->milisegundos, stream + desplazamiento, sizeof(int));

    return syscall_io;
}

t_memory_dump* recibir_memory_dump(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_memory_dump* memory_dump = deserializar_memory_dump(paquete->buffer);
    eliminar_paquete(paquete);
    return memory_dump;
}

t_memory_dump* deserializar_memory_dump(t_buffer* buffer) {
    void* stream = buffer->stream;
    int desplazamiento = 0;
    t_memory_dump* memory_dump = malloc(sizeof(t_memory_dump));

    memcpy(&memory_dump->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&memory_dump->pc, stream + desplazamiento, sizeof(int));

    return memory_dump;
}

// ENVIO DE PAQUETES
void enviar_peticion_io(int socket, op_code codigo, uint32_t pid, int segundos) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pid ,sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, &segundos, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el pedido a IO");
    }
    eliminar_paquete(paquete);
}

void enviar_proceso_creado(uint32_t pid, int tamanio, char* path) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITUD_PROCESO);
    int tam_path = strlen(path) + 1;

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int) * 2 + tam_path;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &tamanio, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, &tam_path, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, path, tam_path);

    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a memoria");
    }
    eliminar_paquete(paquete);
}

void enviar_proceso_cpu(int socket, t_pcb_kernel* pcb) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(PROCESO);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &pcb->pc, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a cpu");
    }
    eliminar_paquete(paquete);
}

void enviar_proceso_finalizado(int socket, uint32_t pid) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(EXIT_PROC);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a cpu");
    }
    eliminar_paquete(paquete);
}

void enviar_dump_memory(int socket, t_pcb_kernel* pcb) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(MEMORY_DUMP);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int) * 14 + sizeof(double) * 7; 
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pcb->pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    for(int i=0; i < 7; i++) {
        t_metrica* met = list_get(pcb->metricas, i);
        
        memcpy(paquete->buffer->stream + desplazamiento, &met->metrica_estado->estado, sizeof(int));
        desplazamiento += sizeof(int);
        memcpy(paquete->buffer->stream + desplazamiento, &met->metrica_estado->cant_entradas, sizeof(int));
        desplazamiento += sizeof(int);
        memcpy(paquete->buffer->stream + desplazamiento, &met->metrica_tiempo->tiempo_final, sizeof(double));
        desplazamiento += sizeof(double);
    }


    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el dump de memoria");
    }
    eliminar_paquete(paquete);
}

void enviar_sus_blocked(int socket, uint32_t pid) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(PROCESO_SUS_BLOCKED);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a cpu");
    }
    eliminar_paquete(paquete);
}