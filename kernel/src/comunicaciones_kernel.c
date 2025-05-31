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

    // Se agrega esto porque si no ocurre un error en la lectura, no grave pero aparece si se usa valgrind
    init_proc->path = malloc(tam_path + 1);
    memcpy(init_proc->path, stream + desplazamiento, tam_path);
    init_proc->path[tam_path] = '\0';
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

    // Se agrega esto porque si no ocurre un error en la lectura, no grave pero aparece si se usa valgrind
    syscall_io->nombre_io = malloc(tam_nombre_io + 1);
    memcpy(syscall_io->nombre_io, stream + desplazamiento, tam_nombre_io);
    syscall_io->nombre_io[tam_nombre_io] = '\0';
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

t_proceso_levantado* recibir_proceso_levantado(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_proceso_levantado* pcb_levantado = deserializar_proceso_levantado(paquete->buffer);
    eliminar_paquete(paquete);
    return pcb_levantado;
}

t_proceso_levantado* deserializar_proceso_levantado(t_buffer* buffer) {
    void* stream = buffer->stream;
    int desplazamiento = 0;
    t_proceso_levantado* pcb_levantado = malloc(sizeof(t_proceso_levantado));

    memcpy(&pcb_levantado->pid, stream, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    int tam_nombre;
    memcpy(&tam_nombre, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    pcb_levantado->nombre_io = malloc(tam_nombre);
    memcpy(pcb_levantado->nombre_io, stream + desplazamiento, tam_nombre);

    return pcb_levantado;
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
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FIN_PROCESO);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a cpu");
    }
    eliminar_paquete(paquete);
}

void enviar_limpieza_proceso(int socket, uint32_t pid) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(LIMPIAR_PROCESO);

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

    paquete->buffer->size = sizeof(uint32_t); 
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));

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

void enviar_interrupcion_por_desalojo(int socket_interrupt, uint32_t pid_desalojado) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(INT_DESALOJO);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pid_desalojado, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket_interrupt) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar la interrupcion a cpu");
    }
    eliminar_paquete(paquete);
}

void enviar_desconexion(int socket) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(KERNEL_TERMINADO);
    paquete->buffer->size = 0;
    paquete->buffer->stream = NULL;

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar la desconexion");
    }
    eliminar_paquete(paquete);
}