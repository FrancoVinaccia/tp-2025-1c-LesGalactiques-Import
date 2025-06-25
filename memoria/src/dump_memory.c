#include "include/gestor.h"

int dump_memory_handler(uint32_t pid) {
    pthread_mutex_lock(&mutex_memoria);

    char path_dump[256];
    time_t timestamp = time(NULL);
    sprintf(path_dump, "%s/%d-%ld.dmp", DUMP_PATH, pid, timestamp);

    FILE* f = fopen(path_dump, "w");
    if (!f) {
        log_error(LOGGER_MEMORIA, "No se pudo abrir el archivo dump para PID %d", pid);
        pthread_mutex_unlock(&mutex_memoria);
        return 0;
    }

    for (int i = 0; i < list_size(frames_memoria); i++) {
        t_frame* frame = list_get(frames_memoria, i);
        if (frame->ocupado && frame->pid == pid) {
            void* inicio = memoria_usuario + i * TAM_PAGINA;
            fprintf(f, "Marco: %d - PID: %d\n", i, frame->pid);
            fwrite(inicio, TAM_PAGINA, 1, f);
            fprintf(f, "\n-----------------------\n");
        }
    }

    fclose(f);
    log_info(LOGGER_MEMORIA, "Dump de memoria generado correctamente para PID %d", pid);
    pthread_mutex_unlock(&mutex_memoria);

    usleep(RETARDO_MEMORIA * 1000);
    return 1;
}