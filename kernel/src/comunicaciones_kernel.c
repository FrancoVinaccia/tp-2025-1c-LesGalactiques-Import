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
