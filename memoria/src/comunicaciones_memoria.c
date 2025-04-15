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

void enviar_instruccion(int socket, t_instruccion_memoria* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);
    uint32_t tam_nom = strlen(inst->nombre) + 1;
    uint32_t tam_param1 =strlen(inst->param1) + 1;
    uint32_t tam_param2 = strlen(inst->param2)+1;

    paquete->buffer->size = sizeof(uint32_t) * 3 + tam_nom + tam_param1 + tam_param2;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &tam_nom, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, inst->nombre, tam_nom);
    desplazamiento += tam_nom;

    memcpy(paquete->buffer->stream + desplazamiento, &tam_param1, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, inst->param1, tam_param1);
    desplazamiento += tam_param1;
    
    memcpy(paquete->buffer->stream + desplazamiento, &tam_param2, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, inst->param2, tam_param2);
    
    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_MEMORIA, "Error al enviar la instruccion");
    }
    eliminar_paquete(paquete);
}

//TODO: NO EXISTE PCB IO

// void enviar_pcb_recien_levantado(int socket, op_code codigo, t_pcb_io* pcb_io) {
    // t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);

    // paquete->buffer->size = sizeof(uint32_t);
    // paquete->buffer->stream = malloc(paquete->buffer->size);

    // memcpy(paquete->buffer->stream, &pcb_io->pid, sizeof(uint32_t));

    // if (enviar_paquete(paquete, socket) == -1) {
    //     log_error(LOGGER_IO, "Error al enviar la respuesta de fin de IO a Kernel");
    // }
    // eliminar_paquete(paquete);
//}




