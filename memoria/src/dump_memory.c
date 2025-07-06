#include "include/gestor.h"

void limpiar_capeta(char* path) {
    DIR* dir = opendir(path);
    if (!dir) return;  // Si no existe la carpeta, no hacemos nada

    struct dirent* entry;
    char full_path[512];

    while ((entry = readdir(dir)) != NULL) {
        // Ignorar las entradas "." y ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        remove(full_path);  // Elimina cada archivo
    }

    closedir(dir);
}

int dump_memory_handler(uint32_t pid) {
    pthread_mutex_lock(&mutex_memoria);

    char path_dump[256];
    time_t timestamp = time(NULL);
    sprintf(path_dump, "%s/%d-%ld.dmp", DUMP_PATH, pid, timestamp);

    // TODO: CREAR CARPETAS SI NO EXISTEN
    if(access(DUMP_PATH, F_OK) != 0) {
        if (mkdir(DUMP_PATH, 0755) == -1) {
            log_error(LOGGER_MEMORIA, "Error al crear el directorio");
            return -1; // Salir si no se pudo crear el directorio
        } else {
            log_info(LOGGER_MEMORIA, "Directorio '%s' creado con éxito.\n", DUMP_PATH);
        }
    } else {
        limpiar_capeta(DUMP_PATH); 
    }

    FILE* f = fopen(path_dump, "wb");
    if (!f) {
        log_error(LOGGER_MEMORIA, "No se pudo abrir el archivo dump para PID %d", pid);
        pthread_mutex_unlock(&mutex_memoria);
        return 0;
    }

    t_proceso_memoria* proceso = obtener_proceso_memoria(pid);
    if (!proceso) {
        log_error(LOGGER_MEMORIA, "Proceso %d no encontrado para dump", pid);
        fclose(f);
        pthread_mutex_unlock(&mutex_memoria);
        return 0;
    }

    // Calcular páginas totales
    int paginas_totales = (int)ceil(proceso->tamanio / (double)TAM_PAGINA);
    void* buffer_pagina = malloc(TAM_PAGINA);
    memset(buffer_pagina, 0, TAM_PAGINA); // Página vacía

    for (int nro_pag = 0; nro_pag < paginas_totales; nro_pag++) {
        // 1. Buscar en memoria física
        uint32_t marco = obtener_marco_pagina(proceso, nro_pag);
        
        if (marco != UINT32_MAX) {
            // Página en RAM
            void* inicio = memoria_usuario + marco * TAM_PAGINA;
            fwrite(inicio, TAM_PAGINA, 1, f);
        } 
        // 2. Buscar en swap
        else if (pagina_en_swap(pid, nro_pag)) {
            leer_pagina_swap(pid, nro_pag, buffer_pagina);
            fwrite(buffer_pagina, TAM_PAGINA, 1, f);
        } 
        // 3. Página no asignada
        else {
            fwrite(buffer_pagina, TAM_PAGINA, 1, f); // Ceros
        }
    }

    fclose(f);
    log_info(LOGGER_MEMORIA, "Dump de memoria generado correctamente para PID %d", pid);
    pthread_mutex_unlock(&mutex_memoria);

    usleep(RETARDO_MEMORIA * 1000);
    return 1;
}