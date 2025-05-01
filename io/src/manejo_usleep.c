#include "include/gestor.h"

void se_va_a_zzz(t_pcb_io* pcb_io) {
    pthread_t hilo_temporizador;

    if(pthread_create(&hilo_temporizador, NULL, ejecutar_temporizador_io, (void*)pcb_io) != 0) {
        log_error(LOGGER_IO, "Error al hacer el IO");
        return;
    }

    pthread_detach(hilo_temporizador);
}

void* ejecutar_temporizador_io(void* args) {
    t_pcb_io* pcb_io = (t_pcb_io*)args;

    log_warning(LOGGER_IO, "## PID: <%d> - Inicio de IO - Tiempo: <%d>", pcb_io->pid, pcb_io->tiempo_usleep);

    usleep(pcb_io->tiempo_usleep * 1000);

    log_warning(LOGGER_IO, "## PID: <%d> - Fin de IO", pcb_io->pid);

    esta_ocupado = false;

    enviar_pcb_recien_levantado(socket_kernel, FIN_IO, pcb_io);

    free(pcb_io);
    
    return NULL;
}