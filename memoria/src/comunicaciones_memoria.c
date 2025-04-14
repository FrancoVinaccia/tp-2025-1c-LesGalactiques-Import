#include "include/gestor.h"

t_proceso_memoria* recibir_proceso(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_proceso_memoria* proceso = deserializar_proceso(paquete->buffer);
    eliminar_paquete(paquete);
    return proceso;
}

t_proceso_memoria* deserializar_proceso(t_buffer* buffer) {
    t_proceso_memoria* proceso = malloc(sizeof(t_proceso_memoria));
    if(!proceso) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al proceso");
        return NULL;
    }
    void* stream = buffer->stream;
	int desplazamiento = 0;

    memcpy(&proceso->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&proceso->tamanio, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    int tamanio_archivo;
    memcpy(&tamanio_archivo, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    proceso->path = malloc(tamanio_archivo);
    memcpy(proceso->path, stream + desplazamiento, tamanio_archivo);

    return proceso;
}

t_pedido_instruccion* recibir_pedido_instruccion(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_pedido_instruccion* pedido = deserializar_pedido_instruccion(paquete->buffer);
    eliminar_paquete(paquete);
    return pedido;
}

t_pedido_instruccion* deserializar_pedido_instruccion(t_buffer* buffer) {
    t_pedido_instruccion* pedido = malloc(sizeof(t_pedido_instruccion));
    if(!pedido) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al pedido");
        return NULL;
    }

    void* stream = buffer->stream;
	int desplazamiento = 0;

    memcpy(&pedido->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&pedido->pc, stream + desplazamiento, sizeof(uint32_t));

    return pedido;
}
