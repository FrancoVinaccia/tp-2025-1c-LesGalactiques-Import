#ifndef MANEJO_TLB_
#define MANEJO_TLB_

extern bool tlb_llena;

void inicializar_tlb();
int buscar_en_tlb(uint32_t, uint32_t);
void agregar_a_tlb(uint32_t, uint32_t, uint32_t);
int obtener_indice_fifo();
int obtener_indice_lru();
void limpiar_entradas_tlb_por_pid(uint32_t);
void limpiar_tlb();

#endif //MANEJO_TLB_