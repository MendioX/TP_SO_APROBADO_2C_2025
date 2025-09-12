#include <master.h>

char* master_config=NULL;

int main(int argc, char* argv[]) {
    
    pthread_t hiloConexiones;
  
    identificar_modulo(argc, argv,&master_config,1);


    inicializar_master(master_config);

    pthread_create(&hiloConexiones, NULL, hilo_conexiones, "Hola desde main");

    return 0;
}
