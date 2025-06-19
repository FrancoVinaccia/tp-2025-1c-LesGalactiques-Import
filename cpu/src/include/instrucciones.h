#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

extern bool hay_syscall;
extern bool hay_interrupcion;
extern bool modifico_cache;

extern int TAM_PAGINA;
extern int ENTRADAS_POR_TABLA;
extern int CANT_NIVELES;

// Ciclo de Instruccion
void ejecutar_ciclo_instruccion(t_pcb_cpu*);
t_instruccion* fetch(uint32_t, int);
void execute(int socket, t_instruccion*, t_pcb_cpu*);
instrucciones string_to_enum(char*);
bool check_interrupt(t_pcb_cpu*, t_instruccion*);
void liberar_instruccion(t_instruccion*);
void logear_y_sumar_pc(t_pcb_cpu*, t_instruccion*);

// Instrucciones
void inst_goto(t_pcb_cpu*, t_instruccion*);
void write_mem(t_pcb_cpu*, t_instruccion*);
void read_mem(t_pcb_cpu*, t_instruccion*);
void io(t_pcb_cpu*, t_instruccion*);
void init_proc(t_pcb_cpu*, t_instruccion*);
void dump_memory(t_pcb_cpu*, t_instruccion*);
void exit_proc(t_pcb_cpu*, t_instruccion*);
t_direccion_logica* calcular_direccion_logica(char*);

#endif //INSTRUCCIONES_H_