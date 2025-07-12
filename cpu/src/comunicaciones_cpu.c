#include "include/gestor.h"

// RECIBIR PAQUETES
void recibir_handshake_memoria(int socket) {
    t_paquete* paquete = recibir_paquete(socket);

    void* stream = paquete->buffer->stream;
    int desplazamiento = 0;

    memcpy(&TAM_PAGINA, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&ENTRADAS_POR_TABLA, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&CANT_NIVELES, stream + desplazamiento, sizeof(int));

    eliminar_paquete(paquete);
}

t_pcb_cpu* recibir_proceso(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    t_pcb_cpu* pcb_cpu = deserializar_proceso(paquete->buffer);
    eliminar_paquete(paquete);
    return pcb_cpu;
}

t_pcb_cpu* deserializar_proceso(t_buffer* buffer) {
    void* stream = buffer->stream;
	int desplazamiento = 0;
    t_pcb_cpu* pcb_cpu = malloc(sizeof(t_pcb_cpu));

    memcpy(&pcb_cpu->pid, stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&pcb_cpu->pc, stream + desplazamiento, sizeof(int));

    return pcb_cpu;
}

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

uint32_t recibir_marco(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    void* stream = paquete->buffer->stream;
    uint32_t marco;

    memcpy(&marco, stream, sizeof(uint32_t));

    eliminar_paquete(paquete);
    return marco;
}

char* recibir_contenido(int socket) {
    t_paquete* paquete = recibir_paquete(socket);
    void* stream = paquete->buffer->stream;
    int desplazamiento = 0;

    int tam_contenido;
    memcpy(&tam_contenido, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    char* contenido = malloc(tam_contenido);
    memcpy(contenido, stream + desplazamiento, tam_contenido);

    eliminar_paquete(paquete);
    return contenido;
}

// ENVIO DE PAQUETES
void enviar_handshake_cpu(int socket, op_code codigo) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(codigo);
    uint32_t tamanio_nombre = strlen(nombre_cpu) + 1;

    paquete->buffer->size = sizeof(uint32_t) + tamanio_nombre;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &tamanio_nombre, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, nombre_cpu, tamanio_nombre);

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_CPU, "Error al enviar el Handshake a Kernel");
    }
    eliminar_paquete(paquete);
}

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

void enviar_syscall_io_kernel(int socket, t_pcb_cpu* pcb, t_instruccion* inst) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_IO);

    int tam_nombre = strlen(inst->param1) + 1;
    paquete->buffer->size = sizeof(uint32_t) + sizeof(int) * 3 + tam_nombre;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazaminto = 0;

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));
    desplazaminto += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazaminto, &pcb->pc, sizeof(int));
    desplazaminto += sizeof(int);

    memcpy(paquete->buffer->stream + desplazaminto, &tam_nombre, sizeof(int));
    desplazaminto += sizeof(int);

    memcpy(paquete->buffer->stream + desplazaminto, inst->param1, tam_nombre);
    desplazaminto += tam_nombre;

    int milisegundos = atoi(inst->param2);
    memcpy(paquete->buffer->stream + desplazaminto, &milisegundos, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la syscall io a kernel");
    }
    eliminar_paquete(paquete);
}

void enviar_syscall_init_kernel(int socket, t_pcb_cpu* pcb, t_instruccion* inst) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_INIT_PROC);

    int tam_path = strlen(inst->param1) + 1;
    paquete->buffer->size = sizeof(uint32_t) + sizeof(int) * 3 + tam_path;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazaminto = 0;

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));
    desplazaminto += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazaminto, &pcb->pc, sizeof(int));
    desplazaminto += sizeof(int);

    memcpy(paquete->buffer->stream + desplazaminto, &tam_path, sizeof(int));
    desplazaminto += sizeof(int);

    memcpy(paquete->buffer->stream + desplazaminto, inst->param1, tam_path);
    desplazaminto += tam_path;

    int tamanio_proc = atoi(inst->param2);
    memcpy(paquete->buffer->stream + desplazaminto, &tamanio_proc, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la syscall init a kernel");
    }
    eliminar_paquete(paquete);

    log_info(LOGGER_CPU, "SE ENVIO LA INIT A %d", socket);
}

void enviar_syscall_dump_kernel(int socket, t_pcb_cpu* pcb) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_MEMORY_DUMP);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazaminto = 0;

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));
    desplazaminto += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazaminto, &pcb->pc, sizeof(int));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la syscall dump a kernel");
    }
    eliminar_paquete(paquete);
}

void enviar_syscall_exit_kernel(int socket, t_pcb_cpu* pcb) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_EXIT_PROC);

    paquete->buffer->size = sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la syscall exit a kernel");
    }
    eliminar_paquete(paquete);
}

void devolver_control_a_kernel(t_pcb_cpu* pcb) {
    log_info(LOGGER_CPU, "Devolviendo control al Kernel...");

    t_paquete *paquete = crear_paquete_con_codigo_de_operacion(DEVOLVER_CONTROL_KERNEL);

    paquete->buffer->size = sizeof(uint32_t) + sizeof(int);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream, &pcb->pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &pcb->pc, sizeof(int));
    log_warning(LOGGER_CPU, "PID: <%d> - PC: <%d>", pcb->pid, pcb->pc);

    if (enviar_paquete(paquete, socket_interrupt_kernel) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la devolucion de control a kernel");
    }
    eliminar_paquete(paquete);
}

void pedir_marco(uint32_t pid, t_direccion_logica* dire) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITUD_MARCO);

    uint32_t tam_entradas = sizeof(uint32_t) * CANT_NIVELES; 

    paquete->buffer->size = sizeof(uint32_t) * 4 + tam_entradas;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &dire->nro_pag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &tam_entradas, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    for(int i = 0; i < CANT_NIVELES; i++) {
        memcpy(paquete->buffer->stream + desplazamiento, &dire->entradas_por_nivel[i], sizeof(uint32_t));
        desplazamiento += sizeof(uint32_t);
        log_info(LOGGER_CPU, "Entrada tabla %d: %d", i, dire->entradas_por_nivel[i]);
    }

    memcpy(paquete->buffer->stream + desplazamiento, &dire->desplazamiento, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_CPU, "Error al enviar el pedido de marco a memoria");
    }
    eliminar_paquete(paquete);
}

void pedir_contenido(uint32_t pid, uint32_t pagina) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITUD_CONTENIDO);

    paquete->buffer->size = sizeof(uint32_t) * 2;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &pagina, sizeof(uint32_t));

    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_CPU, "Error al enviar el pedido de contenido a memoria");
    }
    eliminar_paquete(paquete);
}

void enviar_tlb_memoria(t_entrada_cache* entrada_cache) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(TLB_A_ACTUALIZAR);
    
    int tam_contenido = strlen(entrada_cache->contenido) + 1;
    paquete->buffer->size = sizeof(uint32_t) * 2 + sizeof(int) + tam_contenido;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &entrada_cache->pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &entrada_cache->nro_pag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &tam_contenido, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, entrada_cache->contenido, tam_contenido);
    
    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la entrada de TLB a memoria");
    }
    eliminar_paquete(paquete);
}

void enviar_write_mem(uint32_t pid, int marco, char* contenido) {
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(WRITE_MEM);

    int tam_contenido = strlen(contenido) + 1;
    paquete->buffer->size = sizeof(int) * 2 + tam_contenido + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    int desplazamiento = 0;

    memcpy(paquete->buffer->stream + desplazamiento, &pid, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + desplazamiento, &marco, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, &tam_contenido, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(paquete->buffer->stream + desplazamiento, contenido, tam_contenido);

    if (enviar_paquete(paquete, socket_memoria) == -1) {
        log_error(LOGGER_CPU, "Error al enviar la entrada de TLB a memoria");
    }
    eliminar_paquete(paquete);
}