#include "include/gestor.h"

char* recibir_nombre_io(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    char* nombre_io = deserializar_nombre_io(paquete->buffer);
    eliminar_paquete(paquete);
    return nombre_io;
}

char* deserializar_nombre_io(t_buffer* buffer) {
	void* stream = buffer->stream;
	int desplazamiento = 0;
    
    uint32_t tamanio_nombre;
    memcpy(&tamanio_nombre, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    char* nombre_io = malloc(tamanio_nombre);
    memcpy(nombre_io, stream + desplazamiento, tamanio_nombre);

    return nombre_io;
}

void enviar_peticion_io(int socket, op_code codigo, t_pcb_kernel* pcb_kernel, int segundos) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pcb_kernel->pid ,sizeof(uint32_t));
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

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_KERNEL, "Error al enviar el proceso a cpu");
    }
    eliminar_paquete(paquete);
}