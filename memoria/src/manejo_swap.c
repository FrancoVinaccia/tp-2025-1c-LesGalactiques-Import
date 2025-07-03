#include "include/gestor.h"

// Función para inicializar el administrador de swap
t_administrador_swap* crear_administrador_swap(char* path) {
    t_administrador_swap* swap = malloc(sizeof(t_administrador_swap));
    swap->path_swapfile = strdup(path);
    swap->entradas_swap = list_create();
    swap->marcos_libres = list_create();
    pthread_mutex_init(&swap->mutex, NULL);
    swap->proximo_marco_libre = 0;
    
    FILE* file = fopen(path, "ab");  // Abrir para append, crea si no existe
    if(file) {
        fclose(file);
    } else {
        log_error(LOGGER_MEMORIA, "No se pudo crear/abrir el archivo de swap");
    }
    
    return swap;
}

void meter_a_swap(t_proceso_memoria* proceso, uint32_t marco) {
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

    int paginas_proceso = (int) ceil((double)proceso->tamanio / (double)TAM_PAGINA);
    log_warning(LOGGER_MEMORIA, "Subiendo %d páginas del proceso %d al swap", paginas_proceso, proceso->pid);
    int paginas_subidas = 0;
    for(int nro_tabla = 0; nro_tabla < list_size(ultimo_nivel); nro_tabla++) {
        t_tabla* tabla_ultimo_nivel = list_get(ultimo_nivel, nro_tabla);

        for (int i = 0; i < list_size(tabla_ultimo_nivel->entradas); i++) {

            if(paginas_subidas == paginas_proceso + 1) break;
            
            t_entrada_tabla* entrada = list_get(tabla_ultimo_nivel->entradas, i);
            if (!entrada || entrada->en_swap) continue;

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
            fwrite(datos, TAM_PAGINA, 1, swapfile);
            free(datos);

            // 4. Registrar entrada
            t_entrada_swap* nueva = malloc(sizeof(t_entrada_swap));
            nueva->pid = proceso->pid;
            nueva->nro_pagina = i * (nro_tabla + 1);
            nueva->marco_en_swap = marco_swap;
            list_add(administrador_swap->entradas_swap, nueva);

            // 5. Actualizar estado
            entrada->en_swap = true;
            liberar_marco_memoria(marco);
            entrada->marco = UINT32_MAX; // Marco inválido

            paginas_proceso ++;
        }
    }

    fclose(swapfile);
    pthread_mutex_unlock(&administrador_swap->mutex);
}

void sacar_del_swap(uint32_t pid, uint32_t nro_pag) {
    pthread_mutex_lock(&administrador_swap->mutex);
    log_warning(LOGGER_MEMORIA, "Sacando página %d del proceso %d de swap", nro_pag, pid);

    // Buscar entrada en swap
    t_entrada_swap* entrada = NULL;
    log_warning(LOGGER_MEMORIA, "TAM ENTRADAS: %d", list_size(administrador_swap->entradas_swap));
    for (int i = 0; i < list_size(administrador_swap->entradas_swap); i++) {
        t_entrada_swap* temp = list_get(administrador_swap->entradas_swap, i);
        if (temp->pid == pid && temp->nro_pagina == nro_pag) {
            entrada = temp;
            break;
        }
    }

    if (!entrada) {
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
    void* buffer = malloc(TAM_PAGINA);
    fseek(swapfile, entrada->marco_en_swap * TAM_PAGINA, SEEK_SET);
    fread(buffer, TAM_PAGINA, 1, swapfile);
    fclose(swapfile);

    // Escribir en memoria física
    escribir_datos_memoria_fisica(marco_fisico, buffer);
    free(buffer);

    // Actualizar tabla de páginas
    t_proceso_memoria* proceso = obtener_proceso_memoria(pid);
    t_list* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    
    int nro_tabla = (int) ceil((double)nro_pag / (double)ENTRADAS_POR_TABLA);
    t_tabla* tabla_ultimo_nivel = list_get(ultimo_nivel, nro_tabla);
    log_info(LOGGER_MEMORIA, "TABLA NRO %d", nro_tabla);

    int nro_pagina_en_tabla = nro_pag % ENTRADAS_POR_TABLA;
    t_entrada_tabla* entrada_tabla = list_get(tabla_ultimo_nivel->entradas, nro_pagina_en_tabla);
    log_info(LOGGER_MEMORIA, "ENTRADA NRO %d", nro_pagina_en_tabla);
    
    entrada_tabla->marco = marco_fisico;
    entrada_tabla->en_swap = false;

    // Liberar entrada swap
    list_remove_element(administrador_swap->entradas_swap, entrada);
    list_add(administrador_swap->marcos_libres, (void*)(uintptr_t)entrada->marco_en_swap);
    free(entrada);

    pthread_mutex_unlock(&administrador_swap->mutex);
}

void* leer_datos_memoria_fisica(int inicio) {
    void* inicio_pagina = memoria_usuario + inicio;

    void* contenido = malloc(TAM_PAGINA);
    memcpy(contenido, inicio_pagina, TAM_PAGINA);
    return contenido;
}

void escribir_datos_memoria_fisica(int inicio, void* datos) {
    void* inicio_pagina = memoria_usuario + inicio;

    memcpy(inicio_pagina, datos, TAM_PAGINA);
}

void liberar_marco_memoria(uint32_t marco) {
    pthread_mutex_lock(&mutex_memoria);
    t_frame* frame = list_get(frames_memoria, marco);    
    frame->ocupado = false;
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