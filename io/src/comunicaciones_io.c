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
