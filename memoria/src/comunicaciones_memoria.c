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

    memcpy(&proceso->tamanio, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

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

    memcpy(&pedido->pc, stream + desplazamiento, sizeof(int));

    return pedido;
}

t_pedido_marco* recibir_pedido_marco(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_pedido_marco* pedido = deserializar_pedido_marco(paquete->buffer);
    eliminar_paquete(paquete);
    return pedido;
}

t_pedido_marco* deserializar_pedido_marco(t_buffer* buffer) {
    t_pedido_marco* pedido = malloc(sizeof(t_pedido_marco));
    if(!pedido) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al pedido");
        return NULL;
    }

    void* stream = buffer->stream;
    int desplazamiento = 0;

    memcpy(&pedido->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&pedido->nro_pag, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    uint32_t tam_entradas;
    memcpy(&tam_entradas, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    pedido->entradas_tablas = malloc(tam_entradas);
    for(int i=0; i < CANTIDAD_NIVELES; i++) {
        memcpy(&pedido->entradas_tablas[i], stream + desplazamiento, sizeof(uint32_t));
        desplazamiento += sizeof(uint32_t);
        log_info(LOGGER_MEMORIA, "Entrada tabla %d: %d", i, pedido->entradas_tablas[i]);
    }

    memcpy(&pedido->desplazamiento, stream + desplazamiento, sizeof(uint32_t));

    return pedido;
}

t_pedido_contenido* recibir_pedido_contenido(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_pedido_contenido* pedido = deserializar_pedido_contenido(paquete->buffer);
    eliminar_paquete(paquete);
    return pedido;
}

t_pedido_contenido* deserializar_pedido_contenido(t_buffer* buffer) {
    t_pedido_contenido* pedido = malloc(sizeof(t_pedido_contenido));
    if(!pedido) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al pedido");
        return NULL;
    }

    void* stream = buffer->stream;
    int desplazamiento = 0;

    memcpy(&pedido->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&pedido->nro_pag, stream + desplazamiento, sizeof(uint32_t));

    return pedido;
}

t_tlb_a_actualizar* recibir_tlb(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_tlb_a_actualizar* tlb = deserializar_tlb(paquete->buffer);
    eliminar_paquete(paquete);
    return tlb;
}

t_tlb_a_actualizar* deserializar_tlb(t_buffer* buffer) {
    t_tlb_a_actualizar* tlb = malloc(sizeof(t_tlb_a_actualizar));
    if(!tlb) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al tlb");
        return NULL;
    }

    void* stream = buffer->stream;
    int desplazamiento = 0;

    memcpy(&tlb->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&tlb->nro_pag, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    int tam_contenido;
    memcpy(&tam_contenido, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    tlb->contenido = malloc(tam_contenido);
    memcpy(tlb->contenido, stream + desplazamiento, tam_contenido);

    return tlb;
}

t_write_mem* recibir_write_mem(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_write_mem* write_mem = deserializar_write_mem(paquete->buffer);
    eliminar_paquete(paquete);
    return write_mem;
}

t_write_mem* deserializar_write_mem(t_buffer* buffer) {
    t_write_mem* write_mem = malloc(sizeof(t_write_mem));
    if(!write_mem) {
        log_error(LOGGER_MEMORIA, "Error al asignar espacio al write_mem");
        return NULL;
    }

    void* stream = buffer->stream;
    int desplazamiento = 0;

    memcpy(&write_mem->pid, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(uint32_t);

    memcpy(&write_mem->marco, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    int tam_contenido;
    memcpy(&tam_contenido, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    write_mem->contenido = malloc(tam_contenido);
    memcpy(write_mem->contenido, stream + desplazamiento, tam_contenido);

    return write_mem;
}

void enviar_handshake_memoria(int socket, op_code codigo) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);
    paquete->buffer->size = sizeof(int) * 3;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &TAM_PAGINA, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, &ENTRADAS_POR_TABLA, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, &CANTIDAD_NIVELES, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_MEMORIA, "Error al enviar el handshake de memoria");
    }
    eliminar_paquete(paquete);
}

void enviar_instruccion(int socket, t_instruccion_memoria* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);
    int tam_nom = strlen(inst->nombre) + 1;
    int tam_param1 =strlen(inst->param1) + 1;
    int tam_param2 = strlen(inst->param2)+1;

    paquete->buffer->size = sizeof(int) * 3 + tam_nom + tam_param1 + tam_param2;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &tam_nom, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(paquete->buffer->stream + desplazamiento, inst->nombre, tam_nom);
    desplazamiento += tam_nom;

    memcpy(paquete->buffer->stream + desplazamiento, &tam_param1, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(paquete->buffer->stream + desplazamiento, inst->param1, tam_param1);
    desplazamiento += tam_param1;
    
    memcpy(paquete->buffer->stream + desplazamiento, &tam_param2, sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(paquete->buffer->stream + desplazamiento, inst->param2, tam_param2);
    
    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_MEMORIA, "Error al enviar la instruccion");
    }
    eliminar_paquete(paquete);
}

void enviar_marco(int socket, uint32_t marco) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RTA_MARCO);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &marco, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_MEMORIA, "Error al enviar el marco");
    }
    eliminar_paquete(paquete);
}

void enviar_contenido(int socket, void* contenido) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RTA_CONTENIDO);

    paquete->buffer->size = sizeof(int) + TAM_PAGINA;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream, &TAM_PAGINA, sizeof(uint32_t));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, (char*) contenido, TAM_PAGINA);

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_MEMORIA, "Error al enviar el contenido");
    }
    eliminar_paquete(paquete);
}