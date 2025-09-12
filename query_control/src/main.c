#include <query.h>

char *archivo_config;
char *archivo_query;
int prioridad;


int main(int argc, char* argv[]) {
    
    struct parametrosQuery* pamQ= malloc(sizeof(struct parametrosQuery));

    char* aux_prio = NULL;
    identificar_modulo(argc, argv, &archivo_config,1);
    identificar_modulo(argc, argv, &archivo_query,2);
    identificar_modulo(argc, argv, &aux_prio,3);

    prioridad = atoi(aux_prio);

    pamQ->text= archivo_config;

    pamQ->prioridad=prioridad;

    inicializar_query(archivo_config, archivo_query, prioridad);

    pthread_t tquery;

    if (pthread_create(&tquery, NULL, enviarPath, pamQ) != 0) {
    perror("Error al crear hilo");
    exit(EXIT_FAILURE);
    }else{
        pthread_create(&tquery, NULL, enviarPath, pamQ);
    }

    return 0;
}
