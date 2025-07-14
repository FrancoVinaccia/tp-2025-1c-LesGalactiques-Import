#include "include/gestor.h"

t_list* tlb;
bool tlb_llena = false;

void inicializar_tlb() {
    tlb = list_create();
    for(int i=0; i < ENTRADAS_TLB; i++) {
        t_entrada_tlb* entrada = malloc(sizeof(t_entrada_tlb));
        entrada->pid = UINT32_MAX; // Indica que no hay proceso asignado
        entrada->nro_pag = UINT32_MAX; // Indica que no hay pagina asignada
        list_add(tlb, entrada);
    }
}

int buscar_en_tlb(uint32_t pid, uint32_t pagina) {
    for (int i = 0; i < ENTRADAS_TLB; i++) {
        t_entrada_tlb* entrada = list_get(tlb, i); 
        if (entrada->pid == pid && entrada->nro_pag == pagina) {
            log_warning(LOGGER_CPU, "PID: <%d> - TLB HIT  - Pagina: <%d>", pid, pagina);
            entrada->ultimo_acceso = time(NULL); // Revisar
            return entrada->marco;
        }
    }

    log_warning(LOGGER_CPU, "PID: <%d> - TLB MISS - Pagina: <%d>", pid, pagina);
    return -1;
}

void agregar_a_tlb(uint32_t pid, uint32_t pagina, uint32_t marco) {
    // Hay lugar vacío
    if(!tlb_llena) {
        for (int i = 0; i < ENTRADAS_TLB; i++) {
            t_entrada_tlb* entrada = list_get(tlb, i);
            if (entrada->pid == UINT32_MAX) {
                t_entrada_tlb* nueva = malloc(sizeof(t_entrada_tlb));
                nueva->pid = pid;
                nueva->nro_pag = pagina;
                nueva->marco = marco;
                nueva->tiempo_entrada = time(NULL);
                nueva->ultimo_acceso = time(NULL);
                list_replace_and_destroy_element(tlb, i, nueva, free);
                return;
            }
        }
        tlb_llena = true;
    }

    // TLB llena: aplicar FIFO o LRU
    int victima;
    if (strcmp(REEMPLAZO_TLB, "FIFO") == 0) {
        victima = obtener_indice_fifo();
    } else if (strcmp(REEMPLAZO_TLB, "LRU") == 0) {
        victima = obtener_indice_lru();
    } else {
        log_error(LOGGER_CPU, "Tipo de reemplazo de TLB no soportado: %s", REEMPLAZO_TLB);
        return;
    }

    t_entrada_tlb* nueva_entrada = malloc(sizeof(t_entrada_tlb));
    nueva_entrada->pid = pid;
    nueva_entrada->nro_pag = pagina;
    nueva_entrada->marco = marco;
    nueva_entrada->tiempo_entrada = time(NULL);
    nueva_entrada->ultimo_acceso = time(NULL);
    list_replace_and_destroy_element(tlb, victima, nueva_entrada, free);
}

int obtener_indice_fifo() {
    // Mas viejo = time_t mas chico
    t_entrada_tlb* entrada_cero = list_get(tlb, 0);
    time_t tiempo_mas_viejo = entrada_cero->tiempo_entrada;
    int victima = 0;
    for(int i=1; i < ENTRADAS_TLB; i++) {
        t_entrada_tlb* entrada = list_get(tlb, i);
        if(tiempo_mas_viejo > entrada->tiempo_entrada){
            tiempo_mas_viejo = entrada->tiempo_entrada;
            victima = i;        
        }
    }
    return victima;
}

int obtener_indice_lru() {
    // Actualizado hace mas tiempo = time_t mas chico
    t_entrada_tlb* entrada_cero = list_get(tlb, 0);
    time_t tiempo_mas_viejo = entrada_cero->ultimo_acceso;
    int victima = 0;
    for(int i=1; i < ENTRADAS_TLB; i++) {
        t_entrada_tlb* entrada = list_get(tlb, i);
        if(tiempo_mas_viejo > entrada->ultimo_acceso) {
            tiempo_mas_viejo = entrada->ultimo_acceso;
            victima = i;
        }
    }
    return victima;
}

void limpiar_entradas_tlb_por_pid(uint32_t pid) {
    int contador = 0;
    for(int i=0; i < list_size(tlb); i++){
        t_entrada_tlb* entrada = list_get(tlb,i);
        if(entrada !=NULL && entrada->pid == pid) {
            list_replace_and_destroy_element(tlb, i, NULL, free);
            contador ++;
            if (tlb_llena) tlb_llena = false;
        }
    }

    log_info(LOGGER_CPU, "Se limpiaron %d entradas", contador);
}



void limpiar_tlb() {
    list_destroy_and_destroy_elements(tlb, free);
}
