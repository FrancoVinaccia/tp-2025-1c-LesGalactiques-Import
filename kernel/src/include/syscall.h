#ifndef SYSCALL_H_
#define SYSCALL_H_

t_pcb_kernel* init_proc(char*, int);
void io(char*, int, uint32_t);
void dump_memory(uint32_t);
void empezar_contador_suspension(uint32_t, char*);
t_pcb_kernel* obtener_proceso(uint32_t);
void* ejecutar_temporizador(void*);
void manejar_fin_io(uint32_t);
t_io* obtener_io(char*);

// TODO
void dump_memory();

#endif //SYSCALL_H_