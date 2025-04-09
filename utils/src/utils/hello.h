#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <stdlib.h>
#include <stdio.h>
#include <../commons/log.h>
#include <../commons/string.h>
#include <../commons/config.h>
#include <readline/readline.h>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <../commons/collections/list.h>
#include <assert.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <dirent.h>

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/

int iniciar_servidor(char*, t_log* , char* , char* );
int esperar_cliente(int, t_log*);
void iterator(char*);
t_log *iniciar_logger(char*, char*);
t_config *iniciar_config(char*, char*);

#endif
