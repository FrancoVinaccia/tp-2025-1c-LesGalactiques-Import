#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

extern bool hay_syscall;
extern bool hay_interrupcion;

t_pcb_cpu* obtener_proceso(uint32_t);

// Ciclo de Instruccion
void ejecutar_ciclo_instruccion(t_pcb_cpu*);
t_instruccion* fetch(uint32_t, int);
// TODO
void execute(int socket, t_instruccion*, t_pcb_cpu*);
instrucciones string_to_enum(char*);
bool check_interrupt(t_pcb_cpu*, t_instruccion*);
void liberar_instruccion(t_instruccion*);

// Instrucciones
// TODO

#endif //INSTRUCCIONES_H_