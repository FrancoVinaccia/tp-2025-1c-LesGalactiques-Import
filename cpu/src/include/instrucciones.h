#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

extern bool hay_syscall;
extern bool hay_interrupcion;

// Ciclo de Instruccion
void ejecutar_ciclo_instruccion(t_pcb_cpu*);
t_instruccion* fetch(uint32_t, int);
// TODO
void execute(int socket, t_instruccion*, t_pcb_cpu*);
instrucciones string_to_enum(char*);
bool check_interrupt(t_pcb_cpu*, t_instruccion*);
void liberar_instruccion(t_instruccion*);
void loguear_y_sumar_pc(t_pcb_cpu*, t_instruccion*);

// Instrucciones
void inst_goto(t_pcb_cpu*, t_instruccion*);
void write_mem(t_pcb_cpu*, t_instruccion*);
void read_mem(t_pcb_cpu*, t_instruccion*);
void io(t_pcb_cpu*, t_instruccion*);
void init_proc(t_pcb_cpu*, t_instruccion*);
void dump_memory(t_pcb_cpu*, t_instruccion*);
void exit_proc(t_pcb_cpu*, t_instruccion*);

// TODO

#endif //INSTRUCCIONES_H_