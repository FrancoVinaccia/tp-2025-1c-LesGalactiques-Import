#include "include/gestor.h"

// FIXME: VER TEMA DE PORQUE NO SE MUESTRAN BIEN LOS DATOS EN EL SWAP

// Función para inicializar el administrador de swap
t_administrador_swap* crear_administrador_swap(char* path) {
    t_administrador_swap* swap = malloc(sizeof(t_administrador_swap));
    swap->path_swapfile = strdup(path);
    swap->entradas_swap = list_create();
    swap->marcos_libres = list_create();
    pthread_mutex_init(&swap->mutex, NULL);
    swap->proximo_marco_libre = 0;
    
    // Inicializar archivo de swap vacío o verificar uno existente
    FILE* file = fopen(path, "ab");  // Abrir para append, crea si no existe
    if(file) {
        fclose(file);
    } else {
        log_error(LOGGER_MEMORIA, "No se pudo crear/abrir el archivo de swap");
    }
    
    return swap;
}

// void meter_a_swap(t_proceso_memoria* proceso) {
//     t_administrador_swap* swap = administrador_swap;
//     pthread_mutex_lock(&swap->mutex);

//     t_tabla* tabla_ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);    
//     for(int i = 0; i < list_size(tabla_ultimo_nivel->entradas); i++) {
//         t_entrada_tabla* entrada_tabla = list_get(tabla_ultimo_nivel->entradas, i);
//         if(!entrada_tabla) {
//             break;
//         }
//         t_frame* frame = list_get(frames_memoria, entrada_tabla->marco);
//         if(frame->ocupado) {
//             // Asignar un nuevo marco en SWAP (expandiendo el archivo si es necesario)
//             uint32_t marco_swap = swap->proximo_marco_libre++;
            
//             // Escribir la página en el archivo de swap
//             FILE* swapfile = fopen(swap->path_swapfile, "r+b");
//             if(!swapfile) {
//                 // Si el archivo no existe, crearlo
//                 swapfile = fopen(swap->path_swapfile, "w+b");
//                 if(!swapfile) {
//                     log_error(LOGGER_MEMORIA, "No se pudo crear/abrir el archivo de swap");
//                     continue;
//                 }
//             }
            
//             // Mover al final del archivo si necesitamos expandirlo
//             if(marco_swap > 0) {
//                 fseek(swapfile, 0, SEEK_END);
//             }
            
//             // Escribir datos (asumiendo páginas de 4KB)
//             void* datos = leer_datos_memoria_fisica(frame->inicio);
//             void* buffer_ceros = calloc(TAM_PAGINA, 1);  // Para llenar huecos si hay fragmentación
            
//             // Si estamos escribiendo en un marco más allá del actual tamaño del archivo,
//             // necesitamos asegurarnos de que todos los marcos anteriores existan
//             if(ftell(swapfile)/TAM_PAGINA < marco_swap) {
//                 // Rellenar con páginas vacías si hay un salto
//                 for(uint32_t j = ftell(swapfile)/TAM_PAGINA; j < marco_swap; j++) {
//                     fwrite(buffer_ceros, 1, TAM_PAGINA, swapfile);
//                 }
//             }
            
//             fwrite(datos, 1, TAM_PAGINA, swapfile);
//             free(datos);
//             free(buffer_ceros);
//             fclose(swapfile);
            
//             // Registrar la entrada en swap
//             t_entrada_swap* entrada = malloc(sizeof(t_entrada_swap));
//             entrada->pid = proceso->pid;
//             entrada->nro_pagina = frame->nro_pag;
//             entrada->marco_en_swap = marco_swap;
            
//             list_add(swap->entradas_swap, entrada);
            
//             liberar_marco_memoria(entrada_tabla->marco);
//         }
//     }
    
//     pthread_mutex_unlock(&swap->mutex);
// }

void meter_a_swap(t_proceso_memoria* proceso) {
    t_administrador_swap* swap = administrador_swap;
    pthread_mutex_lock(&swap->mutex);
    
    FILE* swapfile = fopen(swap->path_swapfile, "r+b");
    if (!swapfile) {
        swapfile = fopen(swap->path_swapfile, "w+b");
        if (!swapfile) {
            log_error(LOGGER_MEMORIA, "Error al crear swapfile");
            pthread_mutex_unlock(&swap->mutex);
            return;
        }
    }

    t_tabla* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    
    for (int i = 0; i < list_size(ultimo_nivel->entradas); i++) {
        t_entrada_tabla* entrada = list_get(ultimo_nivel->entradas, i);
        if (!entrada || entrada->en_swap) continue;

        // 1. Obtener marco físico
        t_frame* frame = list_get(frames_memoria, entrada->marco);
        if (!frame->ocupado) continue;

        // 2. Obtener marco swap (reutilizar o nuevo)
        uint32_t marco_swap;
        if (list_size(swap->marcos_libres) > 0) {
            marco_swap = (uint32_t)(uintptr_t)list_remove(swap->marcos_libres, 0);
        } else {
            marco_swap = swap->proximo_marco_libre++;
        }

        // 3. Escribir en swapfile
        fseek(swapfile, marco_swap * TAM_PAGINA, SEEK_SET);
        void* datos = leer_datos_memoria_fisica(frame->inicio);
        fwrite(datos, TAM_PAGINA, 1, swapfile);
        free(datos);

        // 4. Registrar entrada
        t_entrada_swap* nueva = malloc(sizeof(t_entrada_swap));
        nueva->pid = proceso->pid;
        nueva->nro_pagina = i;
        nueva->marco_en_swap = marco_swap;
        list_add(swap->entradas_swap, nueva);

        // 5. Actualizar estado
        entrada->en_swap = true;
        liberar_marco_memoria(entrada->marco);
        entrada->marco = UINT32_MAX; // Marco inválido
    }

    fclose(swapfile);
    pthread_mutex_unlock(&swap->mutex);
}

// void sacar_del_swap(uint32_t pid, uint32_t nro_pagina) {
//     t_administrador_swap* swap = administrador_swap;
//     pthread_mutex_lock(&swap->mutex);
    
//     // Buscar la entrada en swap
//     t_entrada_swap* entrada = NULL;
//     bool encontrado = false;
//     for(int i = 0; i < list_size(swap->entradas_swap); i++) {
//         t_entrada_swap* temp = list_get(swap->entradas_swap, i);
//         if(temp->pid == pid && temp->nro_pagina == nro_pagina) {
//             entrada = temp;
//             encontrado = true;
//             break;
//         }
//     }
    
//     if(!encontrado) {
//         log_error(LOGGER_MEMORIA, "Página %d del proceso %d no encontrada en swap", nro_pagina, pid);
//         pthread_mutex_unlock(&swap->mutex);
//         return;
//     }
    
//     // Asignar un marco en memoria física
//     int marco = asignar_marco(pid, nro_pagina);
//     if(marco == -1) {
//         log_error(LOGGER_MEMORIA,"No hay marcos libres en memoria física");
//         pthread_mutex_unlock(&swap->mutex);
//         return;
//     }
    
//     // Leer datos del archivo de swap
//     FILE* swapfile = fopen(swap->path_swapfile, "rb");
//     if(!swapfile) {
//         log_error(LOGGER_MEMORIA,"No se pudo abrir el archivo de swap");
//         pthread_mutex_unlock(&swap->mutex);
//         return;
//     }
    
//     // Calcular posición en bytes
//     uint32_t posicion = entrada->marco_en_swap * TAM_PAGINA;
//     fseek(swapfile, posicion, SEEK_SET);
    
//     // Verificar que estamos dentro del archivo
//     if(ftell(swapfile) == -1) {
//         log_error(LOGGER_MEMORIA, "Posición inválida en el archivo de swap");
//         fclose(swapfile);
//         pthread_mutex_unlock(&swap->mutex);
//         return;
//     }
    
//     // Leer datos del swapfile
//     void* buffer = malloc(TAM_PAGINA);
//     size_t leidos = fread(buffer, 1, TAM_PAGINA, swapfile);
//     fclose(swapfile);
    
//     if(leidos != TAM_PAGINA) {
//         log_error(LOGGER_MEMORIA, "Error al leer del archivo de swap");
//         free(buffer);
//         pthread_mutex_unlock(&swap->mutex);
//         return;
//     }
    
//     // Escribir datos en memoria física
//     escribir_datos_memoria_fisica(marco, buffer);
//     free(buffer);
    
//     // Marcar el marco en swap como libre (opcional en este enfoque)
//     // En este diseño dinámico, podríamos simplemente reutilizar los marcos
//     // o implementar una estrategia de limpieza periódica
    
//     // Eliminar la entrada de swap
//     list_remove_element(swap->entradas_swap, entrada);
//     free(entrada);
    
//     pthread_mutex_unlock(&swap->mutex);
// }

void sacar_del_swap(uint32_t pid, uint32_t nro_pag) {
    t_administrador_swap* swap = administrador_swap;
    pthread_mutex_lock(&swap->mutex);

    // Buscar entrada en swap
    t_entrada_swap* entrada = NULL;
    for (int i = 0; i < list_size(swap->entradas_swap); i++) {
        t_entrada_swap* temp = list_get(swap->entradas_swap, i);
        if (temp->pid == pid && temp->nro_pagina == nro_pag) {
            entrada = temp;
            break;
        }
    }

    if (!entrada) {
        log_error(LOGGER_MEMORIA, "Página %d (PID %d) no en swap", nro_pag, pid);
        pthread_mutex_unlock(&swap->mutex);
        return;
    }

    // Asignar nuevo marco físico
    int marco_fisico = asignar_marco(pid, nro_pag);
    if (marco_fisico == -1) {
        pthread_mutex_unlock(&swap->mutex);
        return;
    }

    // Leer de swapfile
    FILE* swapfile = fopen(swap->path_swapfile, "rb");
    void* buffer = malloc(TAM_PAGINA);
    fseek(swapfile, entrada->marco_en_swap * TAM_PAGINA, SEEK_SET);
    fread(buffer, TAM_PAGINA, 1, swapfile);
    fclose(swapfile);

    // Escribir en memoria física
    escribir_datos_memoria_fisica(marco_fisico, buffer);
    free(buffer);

    // Actualizar tabla de páginas
    t_proceso_memoria* proceso = obtener_proceso_memoria(pid);
    t_tabla* ultimo_nivel = list_get(proceso->tabla_multinivel, CANTIDAD_NIVELES - 1);
    t_entrada_tabla* entrada_tabla = list_get(ultimo_nivel->entradas, nro_pag);
    
    entrada_tabla->marco = marco_fisico;
    entrada_tabla->en_swap = false;

    // Liberar entrada swap
    list_remove_element(swap->entradas_swap, entrada);
    list_add(swap->marcos_libres, (void*)(uintptr_t)entrada->marco_en_swap);
    free(entrada);

    pthread_mutex_unlock(&swap->mutex);
}

// Funciones ficticias que deberías implementar según tu sistema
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