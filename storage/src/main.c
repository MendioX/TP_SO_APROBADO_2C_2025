#include <utils/hello.h>

#include "storage.h"

int fd_server;
t_log* storage_log = NULL;

char* archivo_config = NULL;

t_config* superbloque;
//t_bitarray* bit_map;
t_config* block_hash_index;


int main(int argc, char* argv[])
{
	identificar_modulo(argc, argv, &archivo_config, 1);

	iniciar_config();

	storage_log = log_create("log.log", "Servidor", 1, LOG_LEVEL_DEBUG);

	log_info(storage_log, "crea el hilo server");

	inicializar_file_system();

	pthread_t server;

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



void inicializar_file_system(){
	log_info(storage_log, "Inicializando file system");

	if(FRESH_START){
		crear_punto_de_montaje();
		iniciar_super_bloque();
		crear_directorio_physical_blocks();
		crear_directorio_files();
		crear_block_hash_index();
		//crear_bitmap();
		//crear arch_init
	

	}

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


void iniciar_super_bloque(void)
{
	char* superbloque_path = string_new();
	string_append(&superbloque_path, PUNTO_MONTAJE); 
	string_append(&superbloque_path, "/superbloque.config"); 

	superbloque = config_create(superbloque_path);

	log_info(storage_log, "Achivo superbloque iniciado");
}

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