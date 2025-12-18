#include "querys.h"
 char *archivo_config = NULL;
char *archivo_query = NULL;
int prioridad  = 0;
t_log* query_log = NULL;

// ~ ./bin/query [archivo_config] [archivo_query] [prioridad]

int main(int argc, char* argv[]) {
    // saludar("query_control");
    
     inicializar_log( &query_log , "query.log", "QUERY ");

    char* aux_prio = NULL;
    identificar_modulo(argc, argv, &archivo_config,1);
    identificar_modulo(argc, argv, &archivo_query,2);
    identificar_modulo(argc, argv, &aux_prio,3);

    prioridad = atoi(aux_prio);
    iniciar_config();

    free(aux_prio);
    pthread_t t_query;

    pthread_create(&t_query, NULL, hilo_query, NULL);

    pthread_detach(t_query);	
    pthread_exit(NULL);
    limpiar_todos_recursos();
    return 0;
}
