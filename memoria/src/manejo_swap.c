#include "include/gestor.h"

// Función para inicializar el administrador de swap
t_administrador_swap* crear_administrador_swap(char* path) {
    t_administrador_swap* swap = malloc(sizeof(t_administrador_swap));
    swap->path_swapfile = strdup(path);
    swap->entradas_swap = list_create();
    swap->marcos_libres = list_create();
    pthread_mutex_init(&swap->mutex, NULL);
    swap->proximo_marco_libre = 0;
    
    FILE* file = fopen(path, "wb");  // Abrir para append, crea si no existe
    if(file) {
        fclose(file);
    } else {
        log_error(LOGGER_MEMORIA, "No se pudo crear/abrir el archivo de swap");
    }
    
    return swap;
}

void meter_a_swap(t_proceso_memoria* proceso) {
    pthread_mutex_lock(&administrador_swap->mutex);
    
    FILE* swapfile = fopen(administrador_swap->path_swapfile, "r+b");
    if (!swapfile) {
        swapfile = fopen(administrador_swap->path_swapfile, "w+b");
        if (!swapfile) {
            log_error(LOGGER_MEMORIA, "Error al crear swapfile");
            pthread_mutex_unlock(&administrador_swap->mutex);
            return;
        }
    }

    t_list* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    int paginas_necesarias = (int) ceil((double)proceso->tamanio / (double)TAM_PAGINA);
    int paginas_subidas = 0;
    int total_entradas = 0;


    log_warning(LOGGER_MEMORIA, "Subiendo %d páginas del proceso %d al swap", paginas_necesarias, proceso->pid);

    for(int nro_tabla = 0; nro_tabla < list_size(ultimo_nivel); nro_tabla++) {

        t_tabla* tabla = list_get(ultimo_nivel, nro_tabla);

        for (int i = 0; i < list_size(tabla->entradas); i++) {
            if(paginas_subidas >= paginas_necesarias) break;
            
            t_entrada_tabla* entrada = list_get(tabla->entradas, i);
            if (!entrada || entrada->en_swap || entrada->marco == UINT32_MAX) break;;

            // 1. Obtener marco físico
            t_frame* frame = list_get(frames_memoria, entrada->marco);
            if (!frame->ocupado) continue;

            // 2. Obtener marco swap (reutilizar o nuevo)
            uint32_t marco_swap;
            if (list_size(administrador_swap->marcos_libres) > 0) {
                marco_swap = (uint32_t)(uintptr_t)list_remove(administrador_swap->marcos_libres, 0);
            } else {
                marco_swap = administrador_swap->proximo_marco_libre++;
            }

            // 3. Escribir en swapfile
            fseek(swapfile, marco_swap * TAM_PAGINA, SEEK_SET);
            void* datos = leer_datos_memoria_fisica(frame->inicio);
            size_t escritos = fwrite(datos, TAM_PAGINA, 1, swapfile);
            if (escritos != 1) {
                log_error(LOGGER_MEMORIA, "Error al escribir en swapfile: solo %zu bytes", escritos * TAM_PAGINA);
            }
            fflush(swapfile); // Forzar escritura inmediata
            free(datos);

            // 4. Registrar entrada
            t_entrada_swap* nueva = malloc(sizeof(t_entrada_swap));
            nueva->pid = proceso->pid;
            nueva->nro_pagina = paginas_subidas;
            nueva->marco_en_swap = marco_swap;
            list_add(administrador_swap->entradas_swap, nueva);

            // 5. Actualizar estado
            entrada->en_swap = true;
            liberar_marco_memoria(entrada->marco);
            entrada->marco = UINT32_MAX; // Marco inválido

            paginas_subidas++;
            total_entradas++;
        }
    }

    fclose(swapfile);
    pthread_mutex_unlock(&administrador_swap->mutex);
}

void sacar_del_swap(uint32_t pid, uint32_t nro_pag) {
    pthread_mutex_lock(&administrador_swap->mutex);

    // Buscar entrada en swap
    t_entrada_swap* entrada = NULL;
    bool encontrada = false;
    for (int i = 0; i < list_size(administrador_swap->entradas_swap); i++) {
        t_entrada_swap* temp = list_get(administrador_swap->entradas_swap, i);
        if (temp->pid == pid && temp->nro_pagina == nro_pag) {
            entrada = temp;
            encontrada = true;
            break;
        }
    }

    if (!encontrada) {
        log_error(LOGGER_MEMORIA, "Página %d (PID %d) no en swap", nro_pag, pid);
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    } else {
        log_info(LOGGER_MEMORIA, "Página %d (PID %d) encontrada en swap, marco %d", nro_pag, pid, entrada->marco_en_swap);
    }

    // Asignar nuevo marco físico
    int marco_fisico = asignar_marco(pid, nro_pag);
    if (marco_fisico == -1) {
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }

    // Leer de swapfile
    FILE* swapfile = fopen(administrador_swap->path_swapfile, "rb");
    if (!swapfile) {
        log_error(LOGGER_MEMORIA, "No se pudo abrir swapfile");
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }

    char buffer[TAM_PAGINA];
    fseek(swapfile, entrada->marco_en_swap * TAM_PAGINA, SEEK_SET);
    size_t leidos = fread(buffer, 1, TAM_PAGINA, swapfile);
    fclose(swapfile);

    if (leidos != TAM_PAGINA) {
        log_error(LOGGER_MEMORIA, "Error al leer página %d (PID %d)", nro_pag, pid);
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }

    // Escribir en memoria física
    escribir_datos_memoria_fisica(marco_fisico, buffer);

    // Actualizar tabla de páginas
    t_proceso_memoria* proceso = obtener_proceso_memoria(pid);
    if (!proceso) {
        log_error(LOGGER_MEMORIA, "Proceso %d no encontrado", pid);
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }

    t_list* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    int nro_tabla = nro_pag / ENTRADAS_POR_TABLA;
    int nro_entrada = nro_pag % ENTRADAS_POR_TABLA;

    if (nro_tabla >= list_size(ultimo_nivel)) {
        log_error(LOGGER_MEMORIA, "Tabla %d inválida para PID %d", nro_tabla, pid);
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }
    
    t_tabla* tabla = list_get(ultimo_nivel, nro_tabla);
    if (nro_entrada >= list_size(tabla->entradas)) {
        log_error(LOGGER_MEMORIA, "Entrada %d inválida en tabla %d", nro_entrada, nro_tabla);
        pthread_mutex_unlock(&administrador_swap->mutex);
        return;
    }
    
    t_entrada_tabla* entrada_tabla = list_get(tabla->entradas, nro_entrada);
    entrada_tabla->marco = marco_fisico;
    entrada_tabla->en_swap = false;     

    // Liberar entrada swap
    list_remove_element(administrador_swap->entradas_swap, entrada);
    list_add(administrador_swap->marcos_libres, (void*)(uintptr_t)entrada->marco_en_swap);
    free(entrada);

    proceso->bajadas_swap++;
    pthread_mutex_unlock(&administrador_swap->mutex);
}

void* leer_datos_memoria_fisica(int inicio) {
    void* buffer = malloc(TAM_PAGINA);
    memset(buffer, 0, TAM_PAGINA); // Inicializar a 0 (evita basura)
    memcpy(buffer, memoria_usuario + inicio, TAM_PAGINA); // Copiar todo el marco
    return buffer;
}

void escribir_datos_memoria_fisica(int marco, void* datos) {
    if (marco >= list_size(frames_memoria)) {
        log_error(LOGGER_MEMORIA, "Marco inválido: %d", marco);
        return;
    }

    t_frame* frame = list_get(frames_memoria, marco);
    void* inicio_pagina = memoria_usuario + (frame->inicio);
    memcpy(inicio_pagina, datos, TAM_PAGINA);

    log_info(LOGGER_MEMORIA, "Se escribio el contenido %s en el marco %d del PID %d", (char*)datos, marco, frame->pid);
}

void liberar_marco_memoria(uint32_t marco) {
    pthread_mutex_lock(&mutex_memoria);
    if (marco < list_size(frames_memoria)) {
        t_frame* frame = list_get(frames_memoria, marco);
        log_info(LOGGER_MEMORIA, "Marco %d del PID %d liberado y movido a swap", marco, frame->pid);
        frame->ocupado = false;
        frame->pid = UINT32_MAX;
        frame->nro_pag = UINT32_MAX;
        frames_libres++;
        void* inicio_pagina = memoria_usuario + frame->inicio;
        memset(inicio_pagina, 0, TAM_PAGINA);
    }
    pthread_mutex_unlock(&mutex_memoria);
}

bool pagina_en_swap(uint32_t pid, uint32_t nro_pag) {
    t_administrador_swap* swap = administrador_swap;
    for (int i = 0; i < list_size(swap->entradas_swap); i++) {
        t_entrada_swap* e = list_get(swap->entradas_swap, i);
        if (e->pid == pid && e->nro_pagina == nro_pag) return true;
    }
    return false;
}

void leer_pagina_swap(uint32_t pid, uint32_t nro_pag, void* buffer) {
    t_administrador_swap* swap = administrador_swap;
    FILE* swapfile = fopen(swap->path_swapfile, "rb");
    
    for (int i = 0; i < list_size(swap->entradas_swap); i++) {
        t_entrada_swap* e = list_get(swap->entradas_swap, i);
        if (e->pid == pid && e->nro_pagina == nro_pag) {
            fseek(swapfile, e->marco_en_swap * TAM_PAGINA, SEEK_SET);
            fread(buffer, TAM_PAGINA, 1, swapfile);
            break;
        }
    }
    fclose(swapfile);
}

void liberar_administrador_swap(t_administrador_swap* adm) {
    if (!adm) return;
    
    log_debug(LOGGER_MEMORIA, "Liberando recursos del swap");

    // 1. Liberar entradas swap
    if (adm->entradas_swap) {
        list_destroy_and_destroy_elements(adm->entradas_swap, (void(*)(void*))free);
        adm->entradas_swap = NULL;
    }
    
    // 2. Liberar marcos libres
    if (adm->marcos_libres) {
        list_destroy(adm->marcos_libres);
        adm->marcos_libres = NULL;
    }
    
    // 3. Liberar path
    if (adm->path_swapfile) {
        free(adm->path_swapfile);
        adm->path_swapfile = NULL;
    }
    
    // 4. Destruir mutex
    pthread_mutex_destroy(&adm->mutex);
    
    // 5. Liberar estructura principal
    free(adm);
}