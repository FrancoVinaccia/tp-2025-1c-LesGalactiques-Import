#ifndef SYSCALL_H_
#define SYSCALL_H_

t_pcb_kernel* init_proc(char*, int);
// TODO
void io(char*, int, uint32_t);
void dump_memory(uint32_t);

#endif //SYSCALL_H_