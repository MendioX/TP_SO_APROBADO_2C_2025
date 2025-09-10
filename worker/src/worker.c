#include "worker.h"

char *IP_MASTER = NULL;
char *PUERTO_MASTER = NULL;
char *IP_STORAGE = NULL;
char *PUERTO_STORAGE = NULL;
int TAM_MEMORIA = NULL;
int RETARDO_MEMORIA = NULL;
char *ALGORITMO_REEMPLAZO = NULL;
char *PATH_SCRIPTS = NULL;
char *LOG_LEVEL = NULL;

void iniciar_config()
{

    t_config *worker_config = config_create(string_from_format("../configs/%s.cfg", modulo_config));

    if (worker_config == NULL)
    {
        perror("Error al cargar el config");
        exit(EXIT_FAILURE);
    }

    IP_MASTER = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    PUERTO_MASTER = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    IP_STORAGE = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    PUERTO_STORAGE = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    TAM_MEMORIA = config_get_int_value(worker_config, "PUERTO_ESCUCHA");
    RETARDO_MEMORIA = config_get_int_value(worker_config, "PUERTO_ESCUCHA");
    ALGORITMO_REEMPLAZO = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    PATH_SCRIPTS = config_get_string_value(worker_config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value(worker_config, "LOG_LEVEL");
}

void *worker_main() {

    log_info(worker_log ,"En el MAIN del WORKER - CONFIG OK");

    while (true)
    {
        /* code */
    
    }
    
}