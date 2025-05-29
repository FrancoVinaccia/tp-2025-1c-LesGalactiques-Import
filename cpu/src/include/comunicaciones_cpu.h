#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

// RECIBIR PAQUETES
t_pcb_cpu* recibir_proceso(int);
t_pcb_cpu* deserializar_proceso(t_buffer*);
t_instruccion* recibir_instruccion(int);
t_instruccion* deserializar_instruccion(t_buffer*);

// ENVIO DE PAQUETES
void enviar_handshake_cpu(int, op_code);
void pedir_instruccion_memoria(uint32_t, int);
void enviar_syscall_io_kernel(int, t_pcb_cpu*, t_instruccion*);
void enviar_syscall_init_kernel(int, t_pcb_cpu*, t_instruccion*);
void enviar_syscall_dump_kernel(int, t_pcb_cpu*);
void enviar_syscall_exit_kernel(int, t_pcb_cpu*);
void devolver_control_a_kernel(t_pcb_cpu*);
void recibir_handshake_memoria(int);
void enviar_tlb_memoria(t_entrada_cache*);

#endif //COMUNICACIONES_H_