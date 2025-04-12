#include "include/gestor.h"

void enviar_hanshake_io(int socket, op_code codigo, char* nombre_io) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);
    uint32_t tamanio_nombre = strlen(nombre_io) + 1;

    paquete->buffer->size = sizeof(uint32_t) + tamanio_nombre;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &tamanio_nombre, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, nombre_io, tamanio_nombre);

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_IO, "Error al enviar el Handshake a Kernel");
    }
    eliminar_paquete(paquete);
}

t_pcb_io* recibir_pcb_io(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_pcb_io* pcb_io = deserializar_pcb_io(paquete->buffer);
    eliminar_paquete(paquete);
    return pcb_io;
}

t_pcb_io* deserializar_pcb_io(t_buffer* buffer) {
    t_pcb_io* pcb_io = malloc(sizeof(t_pcb_io));
    if(!pcb_io) {
        log_error(LOGGER_IO, "Error al asignar espacio al pcb_io");
        return NULL;
    }

    void* stream = buffer->stream;
	int desplazamiento = 0;

    memcpy(&pcb_io->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&pcb_io->tiempo_usleep, stream + desplazamiento, sizeof(int));

    return pcb_io;    
}

void enviar_respuesta_kernel(int socket, op_code codigo, int rta) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);

    paquete->buffer->size = sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &rta, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_IO, "Error al enviar la respuesta a Kernel");
    }

    eliminar_paquete(paquete);
}

void enviar_pcb_recien_levantado(int socket, op_code codigo, t_pcb_io* pcb_io) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pcb_io->pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_IO, "Error al enviar la respuesta de fin de IO a Kernel");
    }
    eliminar_paquete(paquete);
}