#ifndef QUERYS_H
#define QUERYS_H


#include <utils/utils.h>

// ~ ./bin/query [archivo_config] [archivo_query] [prioridad]

extern t_log* query_log ;
extern char* quiry_id ;
extern char *archivo_config ;
extern char *archivo_query ;
extern int prioridad ;


extern char* IP_MASTER;
extern char* PUERTO_MASTER;
extern char* LOG_LEVEL;


void iniciar_config();

void * hilo_query();


#endif