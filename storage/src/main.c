#include <utils/hello.h>

#include "storage.h"

int fd_server = 0;
t_log* storage_log = NULL;

char* archivo_config = NULL;

void* hilo_server();

t_config* config_server;
t_config* superbloque;
t_bitarray* bit_map;
t_config* block_hash_index;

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
		printf("carpeta %s no encontrada, creando\n", path);
		mkdir(path, 0777);
	}
	else
	printf("carpeta %s encontrada\n", path);

}

void crear_punto_de_montaje(){
	log_info(logger, "Creando punto de montaje si no se encuentra");
	verificar_dir(config_get_string_value(config_server, "PUNTO_MONTAJE"));
	}


void inicializar_file_system(){
	log_info(logger, "Inicializando file system");

	char* fresh = config_get_string_value(config_server, "FRESH_START"); 

	log_info(logger, "El valor de fresh start es:\n%s", fresh);

	if(fresh){
		crear_punto_de_montaje();
		iniciar_super_bloque();
		crear_bitmap();
		crear_block_hash_index();
		crear_directorio_physical_blocks();
		crear_directorio_files();
	}
}

void crear_directorio_physical_blocks(void)
{
	char* block_hash_index_path = string_new();
	string_append(&block_hash_index_path, config_get_string_value(config_server, "PUNTO_MONTAJE"); 
	string_append(&block_hash_index_path, "/physical_blocks/"); 

	verificar_dir(block_hash_index_path);
}

void crear_directorio_files(void)
{
	char* files_path = string_new();
	string_append(&files_path, config_get_string_value(config_server, "PUNTO_MONTAJE"); 
	string_append(&files_path, "/files/"); 

	verificar_dir(files_path);
}


void crear_block_hash_index(void)
{
	char* block_hash_index_path = string_new();
	string_append(&block_hash_index_path, config_get_string_value(config_server, "PUNTO_MONTAJE"); 
	string_append(&block_hash_index_path, "/blocks_hash_index.config"); 

	block_hash_index = config_create(&block_hash_index_path);
}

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


void iniciar_super_bloque(void)
{
	char* superbloque_path = string_new();
	string_append(&superbloque_path, config_get_string_value(config_server, "PUNTO_MONTAJE"); 
	string_append(&superbloque_path, "/superbloque.config"); 

	superbloque = config_create(&superbloque_path);
}

t_config* iniciar_config(void)
{
	t_config* nuevo_config;

	nuevo_config = config_create("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg");

	return nuevo_config;
}

void* hilo_server(){

	log_info(logger, "LOG INICIADO - STORAGE");

	char* puerto_escucha = config_get_string_value(config_server,"PUERTO_ESCUCHA");
	
	fd_server = iniciar_servidor(puerto_escucha, logger, "Server levantado OK" );

	log_info(logger, "SERVIDOR - multi-hilo iniciado");

	//Reservar memoria para el fd
	int* fd_ptr = malloc(sizeof(int));
	*fd_ptr = fd_cliente_conectado;

	//free(fd_cliente_conectado);

	pthread_t thread_id_server;
	pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
	pthread_detach(thread_id_server);
}


void* atender_peticiones(void* fd_cliente_conectado){

char* valor = "Rock & Roll";

log_info(logger, "HILO DE ATENCION DE PETICIONES");

int fd_cliente = *((int*) fd_cliente_conectado);
free(fd_cliente_conectado);

while(true){
	int cod_op = recibir_operacion(fd_cliente);

switch (cod_op){
	CASE AAAA: /// Creación de file
		log_info(logger, "Peticion de Creación de file");
		//enviar_mensaje(valor, fd_cliente);
		break;
	CASE AAAA:  /// Truncado de archivo
		log_info(logger, "Peticion de Truncado de archivo");
		//enviar_mensaje(valor, fd_cliente);
		break;
	CASE AAAA:  /// Tag de File
		log_info(logger, "Peticion de Tag de File");
		//enviar_mensaje(valor, fd_cliente);
		break;
	CASE AAAA: /// Commit de un Tag
		log_info(logger, "Peticion de Commit de un Tag");
		//enviar_mensaje(valor, fd_cliente);
		break;
	CASE AAAA: /// Escritura de Bloque
		log_info(logger, "Peticion de Escritura de Bloque");
		//enviar_mensaje(valor, fd_cliente);
		break;
		}
	CASE AAAA: /// Lectura de Bloque
		log_info(logger, "Peticion de Lectura de Bloque");
		//enviar_mensaje(valor, fd_cliente);
		break;
		}
	CASE AAAA: /// Eliminar un Tag
		log_info(logger, "Peticion de Eliminar un Tag");
		//enviar_mensaje(valor, fd_cliente);
		break;
}


int main(int argc, char* argv[]){

	//identificar_modulo(argc, argv, &archivo_config, 1);

	config_server = iniciar_config();

	char* puerto_escucha = config_get_string_value(config_server,"PUERTO_ESCUCHA");
	
	logger = log_create("log.log", "Servidor", 1, LOG_LEVEL_DEBUG);


	log_info(logger, "el valor de puerto escucha es:\n%s", puerto_escucha);

	inicializar_file_system();

	pthread_t server;

	pthread_create(&server, NULL, hilo_server, NULL);

	pthread_detach(server);

	pthread_exit(NULL);

return 0;

}


