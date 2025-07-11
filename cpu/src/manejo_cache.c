#include "include/gestor.h"

t_list* cache;
bool cache_llena = false;
int posicion_clock = 0;

void inicializar_cache() {
    cache = list_create();
    for(int i = 0; i < ENTRADAS_CACHE; i++) {
        t_entrada_cache* entrada = malloc(sizeof(t_entrada_cache));
        entrada->pid = UINT32_MAX; // Indica que no hay proceso asignado
        entrada->nro_pag = UINT32_MAX; // Indica que no hay pagina asign
        entrada->contenido = NULL;
        list_add(cache, entrada);
    }
}

int buscar_en_cache(uint32_t pid, uint32_t pagina) {

    for (int i = 0; i < ENTRADAS_CACHE; i++) {
        t_entrada_cache* entrada = list_get(cache , i);
        if (entrada->pid == pid && entrada->nro_pag == pagina) {
            log_warning(LOGGER_CPU, "PID: <%d> - CACHE HIT - Pagina: <%d>", pid, pagina);
            entrada->bit_uso = 1;
            return i;
        }
    }
    
    log_warning(LOGGER_CPU, "PID: <%d> - CACHE MISS - Pagina: <%d>", pid, pagina);
    return -1;
}

int agregar_a_cache(uint32_t pid, uint32_t pagina, char* contenido, bool escritura) {
    log_info(LOGGER_CPU, "Agregando a cache: PID: %d, Pagina: %d, Contenido: %s", pid, pagina, contenido);
    if(!cache_llena) {
        log_info(LOGGER_CPU, "La cache no se encuentra llena");
        
        for (int i = 0; i < ENTRADAS_CACHE; i++) {
            t_entrada_cache* entrada = list_get(cache, i);
            if (entrada->pid == UINT32_MAX) { 
                t_entrada_cache* nueva = malloc(sizeof(t_entrada_cache));
                nueva->pid = pid;
                nueva->nro_pag = pagina;
                nueva->contenido = strdup(contenido);
                nueva->bit_modificado = 0; // Inicialmente no modificado
                nueva->bit_uso = 1; // Inicialmente en 1
                list_replace_and_destroy_element(cache, i, nueva, free);
                log_warning(LOGGER_CPU, "PID: <%d> - Cache Add - Pagina: <%d>", pid, pagina);
                return i;
            }
        }
        cache_llena = true;
    }

    int victima;
    if (strcmp(REEMPLAZO_CACHE, "CLOCK") == 0) {
        victima = obtener_indice_clock();
    } else if (strcmp(REEMPLAZO_CACHE, "CLOCK-M") == 0) {
        victima = obtener_indice_clock_m();
    } else {
        log_error(LOGGER_CPU, "Tipo de reemplazo de PAGINA CACHE no soportado: %s", REEMPLAZO_CACHE);
        return -1;
    }

    t_entrada_cache* nueva = malloc(sizeof(t_entrada_cache));
    nueva->pid = pid;
    nueva->nro_pag = pagina;
    nueva->contenido = strdup(contenido);
    if(escritura) {
        nueva->bit_modificado = 1; // Si es escritura, marcar como modificado
    } else {
        nueva->bit_modificado = 0; // Si es lectura, no modificado
    }
    nueva->bit_uso = 1; // Inicialmente en 1

    t_entrada_cache* vieja = list_get(cache, victima);
    enviar_tlb_memoria(vieja);
    free(vieja->contenido); 

    list_replace_and_destroy_element(cache, victima, nueva, free);

    log_warning(LOGGER_CPU, "PID: <%d> - Cache Add - Pagina: <%d>", pid, pagina);

    return victima;
}

int obtener_indice_clock(){
    while(true) {
        if(posicion_clock == ENTRADAS_CACHE) {
            posicion_clock = 0; // Reiniciar el puntero
        }
        t_entrada_cache* entrada = list_get(cache, posicion_clock);
        
        if (entrada->bit_uso == 0) {
            log_info(LOGGER_CPU, "Reemplazando entrada en cache en posicion: %d", posicion_clock);
            return posicion_clock;
        } else {
            entrada->bit_uso = 0; // Resetear bit de uso
        }
        
        posicion_clock += 1; 
    }
}

int obtener_indice_clock_m(){
    int nro_vuelta = 1;
    int posicion_inical = posicion_clock;
    while(true) {
        if(posicion_clock == ENTRADAS_CACHE) {
            posicion_clock = 0;
        }

        t_entrada_cache* entrada = list_get(cache, posicion_clock);
        if(nro_vuelta == 1) {
            if (entrada->bit_uso == 0 && entrada->bit_modificado == 0) {
                log_info(LOGGER_CPU, "Reemplazando entrada en cache en posicion: %d", posicion_clock);
                return posicion_clock;
            }
        } else {
            if (entrada->bit_uso == 0 && entrada->bit_modificado == 1) {
                log_info(LOGGER_CPU, "Reemplazando entrada en cache en posicion: %d", posicion_clock);
                return posicion_clock;
            } else {
                entrada->bit_uso = 0;
            }

        }
        
        posicion_clock += 1;

        if(posicion_clock == posicion_inical) {
            if(nro_vuelta == 1) {
                nro_vuelta += 1;
            } else if(nro_vuelta == 2) {
                nro_vuelta = 1;
            }
        }
    }
}

void enviar_entradas_cache_modificadas(uint32_t pid) {
    for(int i=0; i < list_size(cache); i++) {
        t_entrada_cache* ent = list_get(cache, i);
        if(ent->pid == pid && ent->bit_modificado == 1) {
            enviar_tlb_memoria(ent);
            log_warning(LOGGER_CPU, "PID: <%d> - Memory Update - Página: <%d> - Frame: <%d>", pid, ent->nro_pag, i);
        }
    }
}

void limpiar_entradas_cache_por_pid(uint32_t pid) {
    
    int contador = 0;
    for(int i=0; i < list_size(cache); i++) {
        t_entrada_cache* ent = list_get(cache, i);
        if(ent->pid == pid) {
            enviar_tlb_memoria(ent);
            free(ent->contenido);
            list_replace_and_destroy_element(cache, i, NULL, free);
            contador ++;
            if(cache_llena) cache_llena = false;
        }
    }

    log_info(LOGGER_CPU, "Se limpiaron %d entradas", contador);
}

void limpiar_cache(){
    for(int i=0; i < list_size(cache); i++) {
        t_entrada_cache* ent = list_get(cache, i);
        free(ent->contenido);
        free(ent);
    }
    list_destroy(cache);
}