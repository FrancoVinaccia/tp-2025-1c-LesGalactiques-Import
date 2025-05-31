#ifndef SYSCALL_H_
#define SYSCALL_H_

void init_proc(char*, int);
void exit_proc(uint32_t);
void syscall_io(t_syscall_io*);
void empezar_contador_suspension(uint32_t, char*);
t_pcb_kernel* obtener_proceso(uint32_t);
void* ejecutar_temporizador(void*);
void manejar_fin_io(uint32_t, t_io*);
t_io* obtener_io(char*);
bool esta_blockeado(uint32_t);
void mover_a_suspend_blocked(uint32_t);
void dump_memory(t_pcb_kernel*);
void ejecutar_io_pcb_bloqueado(t_io*);

#endif //SYSCALL_H_