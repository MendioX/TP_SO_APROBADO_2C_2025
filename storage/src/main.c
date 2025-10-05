#include <utils/hello.h>

#include "storage.h"

int fd_server = 0;
t_log* storage_log = NULL;

char* archivo_config = NULL;
void * hilo_server();

int main(int argc, char* argv[]) {

    // saludar("storage");

	identificar_modulo(argc, argv, &archivo_config,1);

	iniciar_config();

	inicializar_log(&storage_log,"storage.log","STORAGE ");	

	inicializar_file_system(); //Depende de Fresh_Start

    pthread_t server;

	pthread_create(&server, NULL, hilo_server, NULL);

    pthread_detach(server);	
	pthread_exit(NULL); 

    return 0;

}




void * hilo_server (){


  	log_info(storage_log, "LOG INICIADO - SOTRAGE");
	
	fd_server = iniciar_servidor(PUERTO_ESCUCHA , storage_log,"Server levantado OK");
	
	log_info(storage_log, "SERVIDOR - multi-hilo iniciado");

			
			while (true)
            {
           
				int fd_cliente_conectado = esperar_cliente(fd_server,storage_log, "Cliente Nuevo");
			
				// Reservar memoria para el fd
				int* fd_ptr = malloc(sizeof(int));  		  // Pide 4 bytes de memoria
				*fd_ptr = fd_cliente_conectado;              // Almacena el valor 5 en esa memoria
				
				// free(fd_cliente_conectado);
				pthread_t thread_id_server;
				pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
				pthread_detach(thread_id_server);				

			 }

}


void  inicializar_file_system(){

	log_info(storage_log, "inicializando file system");
	crear_paths();



	/*


	if(FRESH_START){
  	log_info(storage_log, "SE INICIALIZAN ESTRUCTURAS - STORAGE");

	crear_superbloque();
	crear_bitmap();
	crear_blocks_hash_index();
	crear_physical_blocks();
	crear_files();
*/
}


void  crear_paths(){

	log_info(storage_log, "creando paths");

	if(FRESH_START){

	verificar_dir(PUNTO_MONTAJE);

	}

}

void verificar_dir(char* path){

	if(!existe_dir(path))
	{
		printf("carpeta %s no encontrada, creando\n", path);
		mkdir(path, 0777); //el 0777 significa control completo para crearlo

	}
	else
	printf("carpeta %s encontrada\n", path);
}

bool existe_dir(const char* path){
	struct stat st;
	if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
		return true;
	else
		return false;
}


