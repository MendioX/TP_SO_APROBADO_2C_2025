#include <utils/hello.h>

#include "storage.h"

int fd_server = 0;

void * hilo_server();

int main(int argc, char* argv[]) {

    saludar("storage");

	iniciar_config();

	inicializar_log(&server_log,"storage.log","STORAGE ");	

    pthread_t server;

	pthread_create(&server, NULL, hilo_server, NULL);

    pthread_detach(server);	

    return 0;

}




void * hilo_server (){


  	log_info(server_log, "LOG INICIADO - SERVER");

  	
	
	fd_server = iniciar_servidor(PUERTO_ESCUCHA , server_log,"Server levantado OK");
	
	log_info(server_log, "SERVIDOR - multi-hilo iniciado");

			
			while (true)
            {
           
				int fd_cliente_conectado = esperar_cliente(fd_server,server_log, "Cliente Nuevo");
			
				// Reservar memoria para el fd
				int* fd_ptr = malloc(sizeof(int));  		  // Pide 4 bytes de memoria
				*fd_ptr = fd_cliente_conectado;              // Almacena el valor 5 en esa memoria
				
				// free(fd_cliente_conectado);
				pthread_t thread_id_server;
				pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
				pthread_detach(thread_id_server);				

			 }

}



