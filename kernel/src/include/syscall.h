#ifndef SYSCALL_H_
#define SYSCALL_H_

extern int aux_io;
extern t_list* lista_terminados;

t_pcb_kernel* init_proc(char*, int);
void exit_proc(uint32_t);
void syscall_io(t_syscall_io*);
void empezar_contador_suspension(uint32_t, t_io*);
t_pcb_kernel* obtener_proceso(uint32_t);
void* ejecutar_temporizador(void*);
int manejar_fin_io(uint32_t, t_io*);
t_io* obtener_io(char*, int);
t_io* obtener_io_para_ejecutar(char*);
bool esta_blockeado(uint32_t);
void mover_a_suspend_blocked(uint32_t);
void dump_memory(t_pcb_kernel*);
void ejecutar_io_pcb_bloqueado(t_io*);
void eliminar_io(int);

#endif //SYSCALL_H_