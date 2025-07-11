#ifndef MANEJO_CACHE_
#define MANEJO_CACHE_

extern bool cache_llena;
extern int posicion_clock;

void inicializar_cache();
int buscar_en_cache(uint32_t, uint32_t);
int agregar_a_cache(uint32_t, uint32_t, char*, bool);
int obtener_indice_clock();
int obtener_indice_clock_m();
void enviar_entradas_cache_modificadas(uint32_t);
void limpiar_entradas_cache_por_pid(uint32_t pid);
void limpiar_cache();

#endif //MANEJO_CACHE_