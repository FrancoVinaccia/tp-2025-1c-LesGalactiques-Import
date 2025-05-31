#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

// RECIBO DE PAQUETES
char* deserializar_nombre(t_buffer*);
char* recibir_nombre(int);
t_init_proc* recibir_init_proc(int);
t_init_proc* deserializar_init_proc(t_buffer*);
t_syscall_io* recibir_syscall_io(int);
t_syscall_io* deserializar_syscall_io(t_buffer*);
t_memory_dump* recibir_memory_dump(int);
t_memory_dump* deserializar_memory_dump(t_buffer*);
t_proceso_levantado* recibir_proceso_levantado(int);
t_proceso_levantado* deserializar_proceso_levantado(t_buffer*);


// ENVIO DE PAQUETES
void enviar_peticion_io(int , op_code , uint32_t ,int);
void enviar_proceso_creado(uint32_t, int ,char*);
void enviar_proceso_cpu(int, t_pcb_kernel*);
void enviar_proceso_finalizado(int, uint32_t);
void enviar_dump_memory(int, t_pcb_kernel*);
void enviar_sus_blocked(int, uint32_t);
void enviar_desconexion(int);
void enviar_interrupcion_por_desalojo(int, uint32_t);

#endif //COMUNICACIONES_H_