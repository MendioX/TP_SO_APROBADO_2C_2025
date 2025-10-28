#include <utils/hello.h>

#include "storage.h"

int fd_server;

t_log* storage_log;

char* archivo_config = NULL;

t_config* superbloque;

//t_bitarray* bit_map;
t_config* block_hash_index;

 char* PUERTO_ESCUCHA;
 bool FRESH_START;
 char* PUNTO_MONTAJE;
 int RETARDO_OPERACION;
 int RETARDO_ACCESO_BLOQUE;
 char* LOG_LEVEL;

 char* FZ_SIZE = NULL;
 char* BLOCK_SIZE = NULL;
 


int main(int argc, char* argv[])
{
	identificar_modulo(argc, argv, &archivo_config, 1);

	/*Crea el log*/
	storage_log = log_create("log.log", "Servidor", 1, LOG_LEVEL_DEBUG);

	/*Lee el archivo de config*/
	iniciar_config();

	/*storage.c*/
	crear_punto_de_montaje();
	/*storage.c*/

	log_info(storage_log,"va a crear iniciar el superbloque");
	iniciar_superbloque();
		
	/*necesita crear archivos y estructuras?*/
	if(FRESH_START){
		log_info(storage_log, "entra en el verdadero del fresh");
	//	inicializar_fz_nuevo();
	}
	else
	{
		log_info(storage_log, "entra en el falso del fresh");
	}
	

	pthread_t server;

	log_info(storage_log, "crea el hilo server");

	pthread_create(&server, NULL, hilo_server, NULL);

	pthread_detach(server);

	pthread_exit(NULL);
	
	return 0;
	
}



void* hilo_server()
{
	log_info(storage_log, "LOG INICIADO - STORAGE");

	fd_server = iniciar_servidor(PUERTO_ESCUCHA, storage_log, "Server levantado OK" );

	log_info(storage_log, "SERVIDOR - multi-hilo iniciado");

	while (true)
	{
		int fd_cliente_conectado = esperar_cliente(fd_server, storage_log, "Storage");
	
	//Reservar memoria para el fd
	int* fd_ptr = malloc(sizeof(int));
	*fd_ptr = fd_cliente_conectado;

	free(fd_cliente_conectado);

	pthread_t thread_id_server;
	pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
	pthread_detach(thread_id_server);
	}

	return NULL;
}




void* atender_peticiones(void* fd_cliente_conectado)
{
	log_info(storage_log, "HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int*) fd_cliente_conectado);

	free(fd_cliente_conectado);

	while(true)
		{
			op_code cod_op = recibir_operacion(fd_cliente);

			switch (cod_op){
			
			case MENSAJE:
            log_info(storage_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
            break;
			case PAQUETE:
			log_info(storage_log,"LLEGO UN PAQUETE");
             struct MyStructureMessage* msg_recibido = recibir_struct(fd_cliente);

			 log_info(storage_log, 
			
				"%d\n%d\n%d\n%d\n%s\n", 
					msg_recibido->message_code,
					msg_recibido->modulo_name,
					msg_recibido->request,
					msg_recibido->response,
					msg_recibido->text
			);

			struct MyStructureMessage* msg;

				msg->modulo_name = STORAGE;
				msg->request = RTA_STORAGE;
				msg->response = OK;
				msg->text = "Respuesta";
	

		enviar_struct(msg, fd_cliente);
		log_info(storage_log, "## Respuesta generica a worker");

		
			break;
	

		}
		



		}
		return NULL;
}


/*
void inicializar_fz_nuevo(){
	log_info(storage_log, "Inicializando file system nuevo");

	    eliminar_bitmap_anterior();
		eliminar_bloch_hash_anterior();
		eliminar_physical_blocks_anterior();
		eliminar_files_anterior();

		crear_bitmap();
		crear_block_hash_index();
		crear_directorio_physical_blocks();
		crear_directorio_files();
		crear_init();
}
*/

void crear_directorio_physical_blocks(void)
{
	char* block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE); 
	string_append(&block_hash_index_path, "/physical_blocks/"); 

	verificar_dir(block_hash_index_path);
}

void crear_directorio_files(void)
{
	char* files_path = string_new();
	string_append(&files_path, PUNTO_MONTAJE); 
	string_append(&files_path, "/files/"); 

	verificar_dir(files_path);
}

void crear_block_hash_index(void)
{
	char* block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE); 
	string_append(&block_hash_index_path, "/blocks_hash_index.config"); 

	block_hash_index = config_create(&block_hash_index_path);
}
/*
void crear_bitmap()
{

char* fs_size_str = config_get_string_value(config_server, "FS_SIZE"); 
char* block_size_str = config_get_string_value(config_server, "BLOCK_SIZE"); 

int fs_size = atoi(fs_size_str);
int block_size = atoi(block_size_str);

int tamaño_bit_map = fs_size / block_size;

void* bits = malloc(tamaño_bit_map);

bit_map = bitarray_create_with_mode(bits, tamaño_bit_map, LSB_FIRST);

char* bitmap_path = string_new();
string_append(&bitmap_path, config_get_string_value(config_server, "PUNTO_MONTAJE"); 
string_append(&bitmap_path, "/bitmap.bin"); 

FILE* archivo_bitmap = fopen(bitmap_path, "wb");

}



*/




void iniciar_config(){

	t_config* storage_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));
	
	
	if(storage_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}


	PUERTO_ESCUCHA = config_get_string_value(storage_config,"PUERTO_ESCUCHA");
	FRESH_START= (strcmp(config_get_string_value(storage_config,"FRESH_START"), "TRUE") == 0) ? true : false;
	RETARDO_OPERACION= config_get_int_value(storage_config,"RETARDO_OPERACION");
	RETARDO_ACCESO_BLOQUE=config_get_int_value(storage_config,"RETARDO_ACCESO_BLOQUE");
	PUNTO_MONTAJE=config_get_string_value(storage_config,"PUNTO_MONTAJE");
	LOG_LEVEL=config_get_string_value(storage_config,"LOG_LEVEL");

	log_info(storage_log,"el valor de PUERTO_ESUCHA es:%s", PUERTO_ESCUCHA);

	printf("archivo de config levantado\n");
}


void crear_punto_de_montaje(){
	log_info(storage_log, "Creando punto de montaje si no se encuentra");
	verificar_dir(PUNTO_MONTAJE);
	}

bool existe_dir(const char* path){
	struct stat st;
	if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
		return true;
	else
		return false;
}

void verificar_dir(char* path){
	if(!existe_dir(path))
	{
		log_info(storage_log, "carpeta %s no encontrada, creando\n", path);
		mkdir(path, 0777);
	}
	else
	log_info(storage_log, "carpeta %s encontrada\n", path);
}

void iniciar_superbloque(void)
{
	char* superbloque_path = string_new();
	string_append(&superbloque_path, PUNTO_MONTAJE); 
	string_append(&superbloque_path, "/superblock.config"); 

	superbloque = config_create(superbloque_path);

	log_info(storage_log, "va a buscar los valores al archivo de super bloque");

	FZ_SIZE = config_get_string_value(superbloque,"FZ_SIZE");
	BLOCK_SIZE = config_get_string_value(superbloque,"BLOCK_SIZE");

	log_info(storage_log, "el valor de fz_size es:%s", FZ_SIZE);
	log_info(storage_log, "el valor de block_size es:%s", BLOCK_SIZE);
	
	log_info(storage_log, "Achivo superbloque iniciado");
}



/**/
/*
void* atender_peticiones(void* fd_cliente_conectado){

	log_info(storage_log,"HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int*)fd_cliente_conectado);  // convertís el puntero
    
	free(fd_cliente_conectado); 
	
	while (true)
	{
	
	
		int cod_op = recibir_operacion(fd_cliente);

    switch (cod_op) {
        case MENSAJE:
            log_info(storage_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
            break;
        case PAQUETE:

		    log_info(storage_log,"LLEGO UN PAQUETE");
             struct MyStructureMessage* msg_recibido = recibir_struct(fd_cliente);

			 log_info(storage_log, 
			
				"%d\n%d\n%d\n%d\n%s\n%d\n%s\n%s", 
					msg_recibido->message_code,
					msg_recibido->modulo_name,
					msg_recibido->request,
					msg_recibido->response,
					msg_recibido->text,
					msg_recibido->INFOWorkerStorage.instruccion, //En el ejemplo lcomo solo hacer un recv (creo) le llega solo CREATE (con enum = 0) y la info de ese create (dos strings)
					msg_recibido->query_name, //Lo estoy usando para el nombre del file
					msg_recibido->INFOWorkerStorage.tag
			);

			if (msg_recibido->request == END_QUERY)
			{
				
				close(fd_cliente);
				log_info(storage_log, "FINALIZANDO CONSULTA - MATO HILO");
				return NULL;
			}
		
			break;
	

		}
	}
	
	

}
*/