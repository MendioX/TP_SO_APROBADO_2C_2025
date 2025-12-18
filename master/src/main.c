#include "master.h"

t_log* master_log = NULL;
char* archivo_config = NULL;
int fd_sv_master;

sem_t sem_master_ready;

int main(int argc, char* argv[]) {

    sem_init(&sem_master_ready, 0, 0);
    
    inicializar_log( &master_log , "master.log", "MASTER ");

    identificar_modulo(argc, argv, &archivo_config,1);

    iniciar_config();

    fd_sv_master = iniciar_servidor(PUERTO_ESCUCHA,master_log,"Server levantado OK");

    pthread_t t_master_conexiones, t_master_plani ,t_monitor;

    pthread_create(&t_master_conexiones, NULL, hilo_conexiones, NULL);
    pthread_create(&t_monitor, NULL, hilo_monitor_conexiones, NULL);

    sem_wait(&sem_master_ready); // libera cuando tengamos al menos un worker conectado

    pthread_create(&t_master_plani, NULL, hilo_planificacion, NULL);
    // pthread_create(&t_monitor, NULL, hilo_monitor_conexiones, NULL);


    pthread_detach(t_master_conexiones);
    pthread_detach(t_master_plani);
    pthread_detach(t_monitor);
    pthread_exit(NULL); // evita que muera el main mientras ejecutan los hilos
    limpiar_todos_recursos();
    return 0;
}
