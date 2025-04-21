#include "include/gestor.h"

// RECIBIR PAQUETES
t_instruccion* recibir_instruccion(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_instruccion* inst = deserializar_instruccion(paquete->buffer);
    eliminar_paquete(paquete);
    return inst;
}

t_instruccion* deserializar_instruccion(t_buffer* buffer) {
    void* stream = buffer->stream;
	int desplazamiento = 0;
    t_instruccion* inst = malloc(sizeof(t_instruccion));

    int tam_nom;
    memcpy(&tam_nom, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    inst->nombre = malloc(tam_nom);
    memcpy(inst->nombre, stream + desplazamiento, tam_nom);
    desplazamiento += tam_nom;

    int tam_par1;
    memcpy(&tam_par1, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    inst->param1 = malloc(tam_par1);
    memcpy(inst->param1, stream + desplazamiento, tam_par1);
    desplazamiento += tam_par1;

    int tam_par2;
    memcpy(&tam_par2, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    inst->param2 = malloc(tam_par2);
    memcpy(inst->param2, stream + desplazamiento, tam_par2);

    return inst;
}

// ENVIO DE PAQUETES
void pedir_instruccion_memoria(uint32_t pid, int pc) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITUD_INSTRUCCION);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream, &pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &pc, sizeof(int));

    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_CPU, "Error al enviar el pedido a memoria");
    }
    eliminar_paquete(paquete);
}

void devolver_control_a_kernel() {
    
}