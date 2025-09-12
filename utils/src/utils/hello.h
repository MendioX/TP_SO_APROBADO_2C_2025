#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <stdlib.h>
#include <stdio.h>
#include <utils/hello.h>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>

typedef struct{
    char* path; //Path del query
    uint32_t pathlength; //Longitud del path (Necesario para hacer la serializacion)
    char* prio; //Prio del query
    uint32_t priolength;
} t_paqueteQuery;

typedef struct{
    uint32_t size; //Size del payload
    uint32_t offset; //Desplazamiento del payload
    void *stream;
} t_buffer;

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
void saludar(char* quien);

#endif
