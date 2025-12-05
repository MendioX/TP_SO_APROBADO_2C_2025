#include <utils/hello.h>

#include "storage.h"

int fd_server;

t_log *storage_log;

char *archivo_config = NULL;

t_config *superbloque;

void *mappeo;

t_bitarray *bitarray;

t_config *blocks_hash_index;

char *PUERTO_ESCUCHA;
bool FRESH_START;
char *PUNTO_MONTAJE;
int RETARDO_OPERACION;
int RETARDO_ACCESO_BLOQUE;
char *LOG_LEVEL;

char *FS_SIZE = NULL;
char *BLOCK_SIZE = NULL;

int BLOCK_SIZE_INT;
char* bit_map_path_global = NULL;
int FS_SIZE_INT;

int main(int argc, char *argv[])
{

	printf("Cantidad de argumentos: %d\n", argc);
	for (int i = 0; i < argc; i++)
	{
		printf("Argumento %d: %s\n", i, argv[i]);
	}

	identificar_modulo(argc, argv, &archivo_config, 1);

	/*Crea el log*/
	storage_log = log_create("log.log", "Servidor", 1, LOG_LEVEL_INFO);

	/*Lee el archivo de config*/
	iniciar_config();

	/*storage.c*/
	// crear_punto_de_montaje();
	/*storage.c*/

	/*necesita crear archivos y estructuras?*/
	if (FRESH_START)
	{
		log_info(storage_log, "FRESH_START = TRUE");
		iniciar_superbloque();
		eliminar_physical_blocks_anterior();
		eliminar_files_anterior();
		eliminar_bitmap_anterior();
		eliminar_blocks_hash_index_anterior();

		inicializar_fz_nuevo();
	}
	else
	{
		log_info(storage_log, "FRESH_START = FALSE");
		iniciar_superbloque();
		iniciar_fz_existente();
	}

	
	if (existe_file_tag("OST_NFSMW", "V1"))
	{
		op_truncate("OST_NFSMW", "V1", 8192);
		update_metadata("OST_NFSMW", "V1", 8192, "WORK_IN_PROGRESS");
	}else{
		create("OST_NFSMW", "V1");
		op_truncate("OST_NFSMW", "V1", 8192);
		update_metadata("OST_NFSMW", "V1", 8192, "WORK_IN_PROGRESS");
	}

	 enviar_bloque_logico_worker("OST_NFSMW", "V1", 0, 15); 

	 enviar_bloque_logico_worker("OST_NFSMW", "V1", 1, 15); 

	guardar_contenido_del_bloque( "OST_NFSMW", "V1","son_16_de_largo_",  7, 90); 
	
	guardar_contenido_del_bloque( "OST_NFSMW", "V1","son_16_de_largo_",  8, 90); 
	
	guardar_contenido_del_bloque( "OST_NFSMW", "V1","son_16_de_largo_",  9, 90);
	
	guardar_contenido_del_bloque( "OST_NFSMW", "V1","son_16_de_largo_",  10, 90); 

	FILE *archivo_bitmap = fopen(block_hash_index_path, "wb");

	blocks_hash_index = config_create(&block_hash_index_path);

	log_info(storage_log, "blocks_hash_index inicalizado");
}

void inicializar_bitmap()
{
	char *bitmap_path = string_new();
	string_append(&bitmap_path, PUNTO_MONTAJE);
	string_append(&bitmap_path, "/bitmap.bin");

	FILE *archivo_bitmap = fopen(bitmap_path, "a+");
	// "a+": para que se genere si no existe y no se elimine todo si ya fue creado.

	int fildes = fileno(archivo_bitmap);
	// El file descriptor utilizado por MMap

	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	ftruncate(fildes, tamaño_bit_map);

	void *mappeo = mmap(0, tamaño_bit_map, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);

	bitarray = bitarray_create_with_mode(mappeo, tamaño_bit_map, LSB_FIRST);

	// forma de operar
	// strncpy(mappeo, "Hello World", strlen("Hello World") + 1);
	// msync(mappeo, strlen("Hello World") + 1, MS_SYNC);
	// Hello World (en el archivo)
	// strncpy(mappeo + 6, "UTNSO", strlen("UTNSO") + 1);
	// msync(mappeo, tamanio, MS_SYNC)
	// Hello UTNSO (tengo ahora en el archivo)

	log_info(storage_log, "bitmap inicializado");
}



void iniciar_fz_existente()
{
	inicializar_bitmap();

	/*Test del bitmap*/
	int i;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);
	BLOCK_SIZE_INT = block_size;
	FS_SIZE_INT = fs_size;
	int tamaño_bit_map = fs_size / block_size;

	for(i=0;i<tamaño_bit_map; i++){
		log_info(storage_log, "test de bit n:%d", bitarray_test_bit(bitarray, i));

	}
	inicializar_blocks_hash_index();
	crear_directorio_physical_blocks();
	crear_bloque_fisico_0000();
	crear_directorio_files();

}



void inicializar_blocks_hash_index()
{
	char *block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE);
	string_append(&block_hash_index_path, "/blocks_hash_index.config");

	FILE *archivo_bitmap = fopen(block_hash_index_path, "wb");

	blocks_hash_index = config_create(&block_hash_index_path);

	log_info(storage_log, "blocks_hash_index inicalizado");
}


void inicializar_bitmap()
{
	char *bitmap_path = string_new();
	string_append(&bitmap_path, PUNTO_MONTAJE);
	string_append(&bitmap_path, "/bitmap.bin");
	bit_map_path_global = bitmap_path;
	FILE *archivo_bitmap = fopen(bitmap_path, "a+");
	// "a+": para que se genere si no existe y no se elimine todo si ya fue creado.

	int fildes = fileno(archivo_bitmap);
	// El file descriptor utilizado por MMap

	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	ftruncate(fildes, tamaño_bit_map);

	void *mappeo = mmap(0, tamaño_bit_map, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);

	bitarray = bitarray_create_with_mode(mappeo, tamaño_bit_map, LSB_FIRST);

	// forma de operar
	// strncpy(mappeo, "Hello World", strlen("Hello World") + 1);
	// msync(mappeo, strlen("Hello World") + 1, MS_SYNC);
	// Hello World (en el archivo)
	// strncpy(mappeo + 6, "UTNSO", strlen("UTNSO") + 1);
	// msync(mappeo, tamanio, MS_SYNC)
	// Hello UTNSO (tengo ahora en el archivo)

	log_info(storage_log, "bitmap inicializado");
}




void inicializar_fz_nuevo()
{

//	inicializar_bitmap_fz_nvo();

	/*Test del bitmap*/
	int v;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);
	BLOCK_SIZE_INT = block_size;
	FS_SIZE_INT = fs_size;
	int tamaño_bit_map = fs_size / block_size;

	for(v=0;v<tamaño_bit_map; v++){
		log_info(storage_log, "test de bit n:%d", bitarray_test_bit(bitarray, v));

	}
	eliminar_physical_blocks_anterior();
	eliminar_files_anterior();
	eliminar_bitmap_anterior();
	eliminar_blocks_hash_index_anterior();
	

	/*Crea estructuras*/
	crear_bitmap();
	crear_blocks_hash_index();
	crear_directorio_physical_blocks();
	crear_bloque_fisico_0000();
	crear_directorio_files();

	/*Crea init_file*/
	crear_initial_file();
	crear_initial_file_tag();
	crear_initial_file_tag_arch_metadata();
	crear_initial_file_tag_carp_log_blocks();
	crear_initial_file_tag_bloque_log();
	bitarray_set_bit(bitarray, 0);
	// asociar_bloque_fis_con_hash();

	int i;
	char *contenido = malloc(block_size);

	for (i = 0; i < block_size; i++)
	{
		contenido[i] = 0;
	}

	char *digest = crypto_md5(contenido, block_size);

	log_info(storage_log, "el resultado de digest es:%s", digest);

	char *block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE);
	string_append(&block_hash_index_path, "/blocks_hash_index.config");

	FILE *archivo_bitmap = fopen(block_hash_index_path, "wb");

	blocks_hash_index = config_create(block_hash_index_path);

	char * key1 = digest;
	char * valor = "BLOCK0000";
	
	config_set_value(blocks_hash_index, key1, valor );

	config_save(blocks_hash_index);

	log_info(storage_log, "archivo hash actualizado");

	char *path_arch_log = string_new();
	string_append(&path_arch_log, PUNTO_MONTAJE);
	string_append(&path_arch_log, "/files/initial_file/BASE/");
	string_append(&path_arch_log, "logical_blocks/000000.dat");

	FILE *arch_log = fopen(path_arch_log, "wb");

	size_t buffer = fwrite(contenido, 1, block_size, arch_log); // No se si es con * antes o no, hay que probar
	log_debug(storage_log, "Escribi esto: %s", contenido);
	log_debug(storage_log, "Cant bytes: %zu", buffer);
	fclose(arch_log);

	log_info(storage_log, "archivo log actualizado");
}

void crear_initial_file_tag_bloque_log()
{
	char *arch_origen_path = string_new();
	string_append(&arch_origen_path, PUNTO_MONTAJE);
	string_append(&arch_origen_path, "/physical_blocks/");
	string_append(&arch_origen_path, "block0000.dat");

	char *hard_link_path = string_new();
	string_append(&hard_link_path, PUNTO_MONTAJE);
	string_append(&hard_link_path, "/files/initial_file/BASE/");
	string_append(&hard_link_path, "logical_blocks/000000.dat");

	if (link(arch_origen_path, hard_link_path) == 0)
		log_info(storage_log, "Hard link creado correctamente");

	else
		log_info(storage_log, "Error creando el hard link:%s", strerror(errno));
}

void crear_bloque_fisico_0000()
{
	char *path = string_new();
	string_append(&path, PUNTO_MONTAJE);
	string_append(&path, "/physical_blocks/");
	verificar_dir(path);

	char *file_path = string_duplicate(path);
	string_append(&file_path, "block0000.dat");

	FILE *archivo_bloque_0000 = fopen(file_path, "wb");
	if (archivo_bloque_0000 == NULL)
	{
		log_info(storage_log, "Error creando archivo: %s", strerror(errno));
	}
	else
	{
		fclose(archivo_bloque_0000);
		log_info(storage_log, "archivo fisico bloque 0000 creado", file_path);
	}
}

void crear_initial_file_tag_carp_log_blocks()
{
	char *files_path = string_new();
	string_append(&files_path, PUNTO_MONTAJE);
	string_append(&files_path, "/files/initial_file/BASE/");
	string_append(&files_path, "logical_blocks/");

	verificar_dir(files_path);
}

void crear_initial_file_tag_arch_metadata()
{
	char *initial_file_tag_arch_metadata_path = string_new();
	string_append(&initial_file_tag_arch_metadata_path, PUNTO_MONTAJE);
	string_append(&initial_file_tag_arch_metadata_path, "/files/initial_file/BASE/metadata.config");

	FILE *archivo_metadata = fopen(initial_file_tag_arch_metadata_path, "wb");

	t_config *initial_file_tag_arch_metadata = config_create(initial_file_tag_arch_metadata_path);

	/*config_set_value(t_config*, char *key, char *value);*/

	char *key1 = "TAMAÑO";
	char *numero_en_string = string_itoa(0);
	char *key2 = "BLOCKS";
	char *bloques = "[0]";
	char *key3 = "ESTADO";
	char *estado = "COMMITED";

	config_set_value(initial_file_tag_arch_metadata, key1, numero_en_string);
	config_set_value(initial_file_tag_arch_metadata, key2, bloques);
	config_set_value(initial_file_tag_arch_metadata, key3, estado);

	config_save(initial_file_tag_arch_metadata);

	log_info(storage_log, "archivo de metadata creado");
}

void crear_initial_file_tag()
{
	char *files_path = string_new();
	string_append(&files_path, PUNTO_MONTAJE);
	string_append(&files_path, "/files/initial_file/");
	string_append(&files_path, "BASE/");

	verificar_dir(files_path);
}
void crear_initial_file()
{
	char *files_path = string_new();
	string_append(&files_path, PUNTO_MONTAJE);
	string_append(&files_path, "/files/");
	string_append(&files_path, "initial_file/");

	verificar_dir(files_path);
}

void crear_directorio_files()
{
	char *files_path = string_new();
	string_append(&files_path, PUNTO_MONTAJE);
	string_append(&files_path, "/files/");

	verificar_dir(files_path);
}

void crear_directorio_physical_blocks()
{
	char *block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE);
	string_append(&block_hash_index_path, "/physical_blocks/");

	verificar_dir(block_hash_index_path);
}

void crear_blocks_hash_index()
{
	char *block_hash_index_path = string_new();
	string_append(&block_hash_index_path, PUNTO_MONTAJE);
	string_append(&block_hash_index_path, "/blocks_hash_index.config");

	FILE *archivo_bitmap = fopen(block_hash_index_path, "wb");

	blocks_hash_index = config_create(&block_hash_index_path);

	log_info(storage_log, "Nuevo blocks_hash_index creado");
}

void crear_bitmap()
{
	char *bitmap_path = string_new();
	string_append(&bitmap_path, PUNTO_MONTAJE);
	string_append(&bitmap_path, "/bitmap.bin");

	FILE *archivo_bitmap = fopen(bitmap_path, "a+");
	// "a+": para que se genere si no existe y no se elimine todo si ya fue creado.

	int fildes = fileno(archivo_bitmap);
	// El file descriptor utilizado por MMap

	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	ftruncate(fildes, tamaño_bit_map);

	void *mappeo = mmap(0, tamaño_bit_map, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);

	bitarray = bitarray_create_with_mode(mappeo, tamaño_bit_map, LSB_FIRST);

	// forma de operar
	// strncpy(mappeo, "Hello World", strlen("Hello World") + 1);
	// msync(mappeo, strlen("Hello World") + 1, MS_SYNC);
	// Hello World (en el archivo)
	// strncpy(mappeo + 6, "UTNSO", strlen("UTNSO") + 1);
	// msync(mappeo, tamanio, MS_SYNC)
	// Hello UTNSO (tengo ahora en el archivo)

	log_info(storage_log, "Nuevo bitmap creado");
}







void eliminar_files_anterior()
{

	char *files_anterior = string_new();
	string_append(&files_anterior, PUNTO_MONTAJE);
	string_append(&files_anterior, "/files");

	rmdir_recursive(files_anterior);

	//eliminar_carpeta(files_anterior);
}


void rmdir_recursive(const char *path) {
    char comando[1024];
    snprintf(comando, sizeof(comando), "rm -rf '%s'", path);

    int resultado = system(comando);
    if (resultado != 0) {
        perror("Error al ejecutar rm -rf");
        //return -1;
    }
    //return 0;
}



void eliminar_physical_blocks_anterior()
{

	inicializar_bitmap();

	char *physical_blocks_anterior = string_new();
	string_append(&physical_blocks_anterior, PUNTO_MONTAJE);
	string_append(&physical_blocks_anterior, "/physical_blocks");

	//int cant_bits = bitarray_get_max_bit(bitarray);

	int i;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	for(i=0;i<tamaño_bit_map; i++){

		if(bitarray_test_bit(bitarray, i)){
            char *physical_block_archivo = string_new();
			string_append(&physical_block_archivo, PUNTO_MONTAJE);
			string_append(&physical_block_archivo, "/physical_blocks");
			char buffer[5];
			sprintf(buffer, "%04d", i);
			string_append(&physical_block_archivo, "/block");
			string_append(&physical_block_archivo, buffer);
			string_append(&physical_block_archivo, ".dat");
			
			eliminar_archivo(physical_block_archivo);

		}
	eliminar_carpeta(physical_blocks_anterior);
	}
}



//	
//}

// void eliminar_archivos_carpeta(una_carpeta)
// {
// 	if(strcmp(una_carpeta, "fil", 3)){

// 	}
// 	else{

// 	}

// 	char *blocks_hash_index_anterior = string_new();
// 	string_append(&blocks_hash_index_anterior, PUNTO_MONTAJE);
// 	string_append(&blocks_hash_index_anterior, "/blocks_hash_index.config");

// 	eliminar_archivo(blocks_hash_index_anterior);
// }


void eliminar_blocks_hash_index_anterior()
{
	char *blocks_hash_index_anterior = string_new();
	string_append(&blocks_hash_index_anterior, PUNTO_MONTAJE);
	string_append(&blocks_hash_index_anterior, "/blocks_hash_index.config");

	eliminar_archivo(blocks_hash_index_anterior);
}

void eliminar_bitmap_anterior()
{
	char *bitmap_anterior = string_new();
	string_append(&bitmap_anterior, PUNTO_MONTAJE);
	string_append(&bitmap_anterior, "/bitmap.bin");

	eliminar_archivo(bitmap_anterior);
}

void eliminar_archivo(char *path)
{
	if (!existe_dir(path))
	{
		if (remove(path) == 0)
		{
			log_info(storage_log, "archivo %s fue eliminado correctamente\n", path);
		}
		else
		{
			log_info(storage_log, "archivo %s no se pudo eliminar correctamente\n", path);
		}
	}
}

void eliminar_carpeta(char *path)
{
	if (existe_dir(path))
	{

		if (rmdir (path) == 0)
		{
			log_info(storage_log, "carpeta %s fue eliminada correctamente\n", path);
		}
		else
		{
			log_info(storage_log, "carpeta %s no se pudo eliminar correctamente\n", path);
		}
	}
}

void *hilo_server()
{
	log_info(storage_log, "LOG INICIADO - STORAGE");

	fd_server = iniciar_servidor(PUERTO_ESCUCHA, storage_log, "Server levantado OK");

	log_info(storage_log, "SERVIDOR - multi-hilo iniciado");

	while (true)
	{
		int fd_cliente_conectado = esperar_cliente(fd_server, storage_log, "Worker");

		// Reservar memoria para el fd
		int *fd_ptr = malloc(sizeof(int));
		*fd_ptr = fd_cliente_conectado;

		//	free(fd_cliente_conectado);

		pthread_t thread_id_server;
		pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
		pthread_detach(thread_id_server);
	}

	return NULL;
}

void * atender_peticiones(void *fd_cliente_conectado)
{//inic atender_peticiones
	log_info(storage_log, "HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int *)fd_cliente_conectado);

	free(fd_cliente_conectado);

	int cant_workers = 0;

	while (true)
	{//inic while
		op_code cod_op = recibir_operacion(fd_cliente);

		log_info(storage_log, "Se recibe una operacion");

		struct MyStructureMessage* msj_recibido = recibir_struct(fd_cliente);

		switch (cod_op)
			{//inic switch
				case DESCONEXION:
					log_info(storage_log, "Se perdio conexion con Worker, finalizando Hilo para el fd = %d" , fd_cliente);
				return;
				break;

				case MENSAJE:
					log_info(storage_log, "NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
				break;
		
				case PAQUETE: //inic case PAQUETE
				switch (msj_recibido->message_code){
							case COD_1: //inic case COD_1
							if((msj_recibido->request)== HANDSHAKE)
									{
										log_info(storage_log,"%d\n%d\n%d\n%d\n%s\n%d\n",
													msj_recibido->message_code,
													msj_recibido->modulo_name,
													msj_recibido->request,
													msj_recibido->response,
													msj_recibido->text,
													msj_recibido->worker_id);

										struct MyStructureMessage* msg = crear_mensaje();

										msg->message_code = COD_1;
										msg->modulo_name = STORAGE;   
										msg->request = HANDSHAKE;
										msg->response = OK;
										msg->text = "SOY UN STORAGE";
										msg->INFOWorkerStorage.tamanio = atoi(BLOCK_SIZE);

										enviar_struct(msg, fd_cliente);
										free(msg);
										cant_workers++;
										log_info(storage_log, "Conexión de Worker: “##Se conecta el Worker <%d> - Cantidad de Workers: <%d>",msj_recibido->worker_id, cant_workers);
										free(msj_recibido);
								    }
					    	break; //fin switch

							case COD_2:
							switch (msj_recibido->INFOWorkerStorage.instruccion) //inic switch
								{
									case CREATE:
									log_info(storage_log, "SE RECIBE CREATE");

										log_info(storage_log,
									"%d\n%d\n%d\n%d\n%s\n%d\n%s\n%s",
									msj_recibido->message_code,
									msj_recibido->modulo_name,
									msj_recibido->request,
									msj_recibido->response,
									msj_recibido->text,
									msj_recibido->worker_id,
									msj_recibido->query_name,
									msj_recibido->INFOWorkerStorage.tag);

									create(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag);  // create(nombre_file, tag); 
									//create("ES_UNA", "PRUEBA");
									log_info(storage_log, "CREATE FINALIZADO");
									break;
							case TRUNCATE:
							log_info(storage_log, "SE RECIBE TRUNCATE");
							//truncate(nombre_file, tag, tamanio);
							break;

						case WRITE:
						log_info(storage_log, "SE RECIBE WRITE");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						// msj_recibido->INFOWorkerStorage.direccion;
						// msj_recibido->INFOWorkerStorage.contenido;
						
						//write(nombre_file, tag, direccion_base, contenido);
						break;

						case READ:
						log_info(storage_log, "SE RECIBE READ");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						// msj_recibido->INFOWorkerStorage.direccion;
						// msj_recibido->INFOWorkerStorage.tamanio;
						//read(nombre_file, tag, direccion_base, tamanio);
						break;

						case PAGE_FAULT:

								log_info(storage_log, "SE RECIBE PAGE_FAUL , EJECUTANDO LECTURA DE BLOQUE LOGICO");
		
								enviar_bloque_logico_worker( msj_recibido->query_name,  msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.direccion , fd_cliente);
						
						break;

						case TAG:
						log_info(storage_log, "SE RECIBE TAG");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						// msj_recibido->text; //nom_file_dest
						// msj_recibido->INFOWorkerStorage.tagdestino:
						// msj_recibido->INFOWorkerStorage.tamanio;
						// //tag(nom_file_orig, nom_tag_orig, nom_file_dest, nom_tag_dest);
						break;

						case COMMIT:
						log_info(storage_log, "SE RECIBE COMMIT");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						//commit(nombre_file, tag);
						break;

						case FLUSH:
						log_info(storage_log, "SE RECIBE FLUSH");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						//flush(nombre_file, tag);
						break;

						case DELETE:
						log_info(storage_log, "SE RECIBE DELETE");
						// msj_recibido->query_name;
						// msj_recibido->INFOWorkerStorage.tag;
						//delete(nombre_file, tag);
						break;
					}
			   
				}
				 break;
        	}//fin switch
    }//fin while

}//fin atender_peticiones
/*
Esta operación creará un nuevo File dentro del FS. Para ello recibirá el nombre del File y un Tag inicial para crearlo.
Deberá crear el archivo de metadata en estado WORK_IN_PROGRESS y no asignarle ningún bloque.
*/

void create(char *file, char *tag)
{
	/*creacion de file*/
	char *file_path = string_new();
	string_append(&file_path, PUNTO_MONTAJE);
	string_append(&file_path, "/files/");
	string_append(&file_path, file);
	string_append(&file_path, "/");

	verificar_dir(file_path);

	/*crecion de tag*/
	char *tag_path = string_new();
	string_append(&tag_path, PUNTO_MONTAJE);
	string_append(&tag_path, "/files/");
	string_append(&tag_path, file);
	string_append(&tag_path, "/");
	string_append(&tag_path, tag);

	verificar_dir(tag_path);

	char *metadata = string_new();
	string_append(&metadata, tag_path);
	string_append(&metadata, "/");
	string_append(&metadata, "metadata.config");

	FILE *archivo_metadata = fopen(metadata, "wb");

	t_config *arch_metadata = config_create(metadata);

	/*config_set_value(t_config*, char *key, char *value);*/

	char *key1 = "TAMAÑO";
	char *numero_en_string = string_itoa(0);
	char *key2 = "BLOCKS";
	char *bloques = "[0]";
	char *key3 = "ESTADO";
	char *estado = "WORK_IN_PROGRESS";

	config_set_value(arch_metadata, key1, numero_en_string);
	config_set_value(arch_metadata, key2, bloques);
	config_set_value(arch_metadata, key3, estado);

	config_save(arch_metadata);

	log_info(storage_log, "archivo de metadata creado");
}
/*TRUNCATE
Formato: TRUNCATE <NOMBRE_FILE>:<TAG> <TAMAÑO>
La instrucción TRUNCATE solicitará al módulo Storage la modificación del tamaño del File y Tag indicados,
asignando el tamaño recibido por parámetro (deberá ser múltiplo del tamaño de bloque).

*/

// truncate(nombre_file, tag, tamanio);
// {
// 	int block_size = atoi(BLOCK_SIZE)
// 	if((tamanio % block_size) == 0)
// 	{
//       int cant_bloques_nueva = (tamanio/block_size);

// 	  if (cant_bloques_nueva)

// 	}
// }

// es_multiplo_de_tamanio_bloque(un_num){
// 	;
// 	return (un_num % block_size == 0)
// }

truncate_file_tag(nombre_file, tag, tamanio){

	/*ALGO*/

	if (errorDeQuery)
	{
		struct MyStructureMessage *mensajeError = crear_mensaje();
		mensajeError->text = "La query quiso ejecutar TRUNCATE a un FILE TAG en estado COMMITED";
		enviar_struct(mensajeError, fd_cliente);
	}
}

write(nombre_file, tag, direccion_base, contenido){

	/*ALGO*/

	if (errorDeQuery)
	{
		struct MyStructureMessage *mensajeError = crear_mensaje();
		mensajeError->text = "La query quiso escribir un FILE TAG en estado commited";
		enviar_struct(mensajeError, fd_cliente);
	}
}

read(nombre_file, tag, direccion_base, tamanio){

	/*ALGO*/

	if (errorDeQuery)
	{
		struct MyStructureMessage *mensajeError = crear_mensaje();
		mensajeError->text = "La query quiso leer un FILE TAG fuera de tamaño";
		enviar_struct(mensajeError, fd_cliente);
	}
}

tag(nom_file_orig, nom_tag_orig, nom_file_dest, nom_tag_dest){

	/*ALGO*/

	if (errorDeQuery)
	{
		struct MyStructureMessage *mensajeError = crear_mensaje();
		mensajeError->text = "La query quiso hacerle TAG un FILE TAG ya existente";
		enviar_struct(mensajeError, fd_cliente);
	}
}

commit(nombre_file, tag);

flush(nombre_file, tag);

delete(nombre_file, tag);

void iniciar_config()
{

	//t_config *storage_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));

	t_config *storage_config = config_create(string_from_format("configs/%s.cfg", archivo_config));

	if (storage_config == NULL)
	{
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

	PUERTO_ESCUCHA = config_get_string_value(storage_config, "PUERTO_ESCUCHA");
	FRESH_START = (strcmp(config_get_string_value(storage_config, "FRESH_START"), "TRUE") == 0) ? true : false;
	RETARDO_OPERACION = config_get_int_value(storage_config, "RETARDO_OPERACION");
	RETARDO_ACCESO_BLOQUE = config_get_int_value(storage_config, "RETARDO_ACCESO_BLOQUE");
	PUNTO_MONTAJE = config_get_string_value(storage_config, "PUNTO_MONTAJE");
	LOG_LEVEL = config_get_string_value(storage_config, "LOG_LEVEL");

	log_info(storage_log,"archivo de config creado correctamente");
}

void crear_punto_de_montaje()
{
	verificar_dir(PUNTO_MONTAJE);
}

bool existe_dir(const char *path)
{
	struct stat st;
	if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
		return true;
	else
		return false;
}

void verificar_dir(char *path)
{
	if (!existe_dir(path))
	{
		log_info(storage_log, "carpeta %s no encontrada, creando\n", path);
		mkdir(path, 0777);
	}
	else
		log_info(storage_log, "carpeta %s encontrada\n", path);
}

void iniciar_superbloque()
{
	char *superbloque_path = string_new();
	string_append(&superbloque_path, PUNTO_MONTAJE);
	string_append(&superbloque_path, "/superblock.cfg");

	superbloque = config_create(superbloque_path);

	FS_SIZE = config_get_string_value(superbloque, "FS_SIZE");
	BLOCK_SIZE = config_get_string_value(superbloque, "BLOCK_SIZE");

	log_info(storage_log, "Achivo superbloque iniciado");
	log_info(storage_log, "FS_SIZE:%s, BLOCK_SIZE:%s", FS_SIZE,BLOCK_SIZE);
}


void op_truncate(char* nombre_file, char* tag, int tamanio) {

    char path_base[PATH_MAX];
    sprintf(path_base, "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_logical_blocks[PATH_MAX];
    sprintf(path_logical_blocks, "%s/logical_blocks", path_base);

    char path_physical_block[PATH_MAX];
    sprintf(path_physical_block, "%s/physical_blocks/block0000.dat", PUNTO_MONTAJE);

    log_info(storage_log, "TRUNCATE %s/%s tamaño=%d", nombre_file, tag, tamanio);

    mkdir(path_base, 0777);
    mkdir(path_logical_blocks, 0777);

    // -----------------------------
    // 1) CONTAR BLOQUES EXISTENTES
    // -----------------------------
    int bloques_existentes = 0;

    DIR *dir = opendir(path_logical_blocks);
    if (!dir) {
        log_info(storage_log, "No se pudo abrir logical_blocks, creando desde cero.");
        mkdir(path_logical_blocks, 0777);
    } else {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (strcmp(ent->d_name, ".") != 0 &&
                strcmp(ent->d_name, "..") != 0)
            {
                bloques_existentes++;
            }
        }
        closedir(dir);
    }

    log_info(storage_log, "Bloques existentes: %d", bloques_existentes);

    // -----------------------------
    // 2) Cálculo del nuevo tamaño
    // -----------------------------
    int bloques_necesarios = tamanio / BLOCK_SIZE_INT;
    log_info(storage_log, "Bloques necesarios: %d", bloques_necesarios);

    // ---------------------------------------------
    // 3) Comparación (casos: mayor, menor, igual)
    // ---------------------------------------------

    // Caso 3: Igual → no hacer nada
    if (bloques_necesarios == bloques_existentes) {
        log_info(storage_log, "No se requiere ajuste. Mismo número de bloques.");
        return;
    }

    // Caso 1: No hay logical_blocks o estamos agrandando
    if (bloques_necesarios > bloques_existentes) {

        int diferencia = bloques_necesarios - bloques_existentes;
        log_info(storage_log, "Aumentando bloques: agregando %d nuevos.", diferencia);

        for (int i = bloques_existentes; i < bloques_necesarios; i++) {

            char nombre_bloque[32];
            sprintf(nombre_bloque, "%06d.dat", i);

            char path_bloque_logico[PATH_MAX];
            sprintf(path_bloque_logico, "%s/%s", path_logical_blocks, nombre_bloque);

            if (link(path_physical_block, path_bloque_logico) == 0) {
                log_info(storage_log, "Link creado %s -> %s", path_bloque_logico, path_physical_block);
            } else {
                log_info(storage_log, "Error creando link %s (errno=%d)", path_bloque_logico, errno);
            }
        }

        return;
    }

    // Caso 2: Reducir cantidad (tamaño menor)
    if (bloques_necesarios < bloques_existentes) {

        log_info(storage_log, "Reduciendo bloques: eliminando %d bloques finales.",
                 bloques_existentes - bloques_necesarios);

        // Eliminar desde el último hacia atrás
        for (int i = bloques_necesarios; i < bloques_existentes; i++) {

            char nombre_bloque[32];
            sprintf(nombre_bloque, "%06d.dat", i);

            char path_bloque_logico[PATH_MAX];
            sprintf(path_bloque_logico, "%s/%s", path_logical_blocks, nombre_bloque);

            if (unlink(path_bloque_logico) == 0) {
                log_info(storage_log, "Bloque eliminado: %s", path_bloque_logico);
            } else {
                log_info(storage_log, "Error eliminando %s (errno=%d)", path_bloque_logico, errno);
            }
        }

        return;
    }
}



bool existe_file_tag(char* nombre_archivo, char* tag) {

    char path_file[PATH_MAX];
    sprintf(path_file, "%s/files/%s", PUNTO_MONTAJE, nombre_archivo);

    char path_tag[PATH_MAX];
    sprintf(path_tag, "%s/%s", path_file, tag);

    struct stat st;

    // Verificar file (primer directorio)
    if (stat(path_file, &st) != 0 || !S_ISDIR(st.st_mode)) {
        log_info(storage_log, "No existe el directorio del file: %s", path_file);
        return false;
    }

    // Verificar tag
    if (stat(path_tag, &st) != 0 || !S_ISDIR(st.st_mode)) {
        log_info(storage_log, "No existe el directorio del tag: %s", path_tag);
        return false;
    }

    log_info(storage_log, "Validación exitosa: existe file/tag %s/%s", nombre_archivo, tag);
    return true;
}



int detectar_bloque_fisico(const char* path_physical_base, struct stat* st_logical) {
    struct stat st_physical;

    for (int i = 0; ; i++) {

        // Formato A: block0000.dat
        char path_phys_A[PATH_MAX];
        sprintf(path_phys_A, "%s/block%04d.dat", path_physical_base, i);

        if (stat(path_phys_A, &st_physical) == 0) {
            if (st_physical.st_ino == st_logical->st_ino)
                return i;
        }

        // Formato B: 0000.dat
        char path_phys_B[PATH_MAX];
        sprintf(path_phys_B, "%s/%04d.dat", path_physical_base, i);

        if (stat(path_phys_B, &st_physical) == 0) {
            if (st_physical.st_ino == st_logical->st_ino)
                return i;
        }

        // Si ambos formatos fallan, probablemente ya se listaron todos
        if (stat(path_phys_A, &st_physical) != 0 &&
            stat(path_phys_B, &st_physical) != 0)
            break;
    }

    return -1;
}


void update_metadata(char* nombre_file, char* tag, int tamanio, char* estado) 
{
    char path_tag[PATH_MAX];
    sprintf(path_tag, "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_metadata[PATH_MAX];
    sprintf(path_metadata, "%s/metadata.config", path_tag);

    char path_logical[PATH_MAX];
    sprintf(path_logical, "%s/logical_blocks", path_tag);

    char path_physical[PATH_MAX];
    sprintf(path_physical, "%s/physical_blocks", PUNTO_MONTAJE);

    log_info(storage_log, "Actualizando metadata: %s/%s", nombre_file, tag);

    // Cargar el config existente
    t_config* config = config_create(path_metadata);
    if (!config) {
        log_error(storage_log, "No se pudo abrir metadata.config en %s", path_metadata);
        return;
    }

    // Obtener bloques lógicos existentes
    DIR* dir = opendir(path_logical);
    if (!dir) {
        log_error(storage_log, "No se pudo abrir logical_blocks en %s", path_logical);
        config_destroy(config);
        return;
    }

    struct dirent* entry;
    t_list* lista_bloques = list_create();

    while ((entry = readdir(dir)) != NULL) {

        // Ignorar . y ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        // Path del bloque lógico
        char path_logical_file[PATH_MAX];
        sprintf(path_logical_file, "%s/%s", path_logical, entry->d_name);

        struct stat st_logical;
        if (stat(path_logical_file, &st_logical) != 0)
            continue;

        // Deducir el bloque físico por hardlink
        int bloque_fisico = detectar_bloque_fisico(path_physical, &st_logical);

        if (bloque_fisico < 0) {
            log_error(storage_log, "No se pudo deducir bloque físico para %s", path_logical_file);
            continue;
        }

        // Guardar el índice deducido
        int* value = malloc(sizeof(int));
        *value = bloque_fisico;
        list_add(lista_bloques, value);
    }

    closedir(dir);

    // Construir string BLOCKS=[x,y,z]
    char bloques_str[2048] = "BLOCKS=[";

    for (int i = 0; i < list_size(lista_bloques); i++) {
        int* val = list_get(lista_bloques, i);
        char tmp[32];
        sprintf(tmp, "%d", *val);
        strcat(bloques_str, tmp);

        if (i < list_size(lista_bloques) - 1)
            strcat(bloques_str, ",");
    }

    strcat(bloques_str, "]");

    // Log de bloques detectados
    log_info(storage_log, "Nuevos bloques físicos: %s", bloques_str);

    // ACTUALIZAR CONFIG
    config_set_value(config, "BLOCKS", bloques_str);

    char tamaño_str[32];
    sprintf(tamaño_str, "%d", tamanio);
    config_set_value(config, "TAMAÑO", tamaño_str);

    config_set_value(config, "ESTADO", estado);

    // Guardar y limpiar
    config_save(config);
    config_destroy(config);

    list_destroy_and_destroy_elements(lista_bloques, free);

    log_info(storage_log, "Metadata actualizado correctamente (%s/%s)", nombre_file, tag);
}






void enviar_bloque_logico_worker(char* nombre_file, char* tag, int bloque_logico, int fd_worker) {

    char logical_block_path[512];
    snprintf(logical_block_path, sizeof(logical_block_path),
             "%s/files/%s/%s/logical_blocks/%06d.dat",
             PUNTO_MONTAJE, nombre_file, tag, bloque_logico);

    // Verificar existencia
    if (access(logical_block_path, F_OK) != 0) {
        log_error(storage_log, "Bloque lógico %d no existe en %s/%s", bloque_logico, nombre_file, tag);
        return;
    }

    // --------------------------------------------------------------------
    // Leer el archivo directamente (es un hardlink → contiene el bloque físico real)
    // --------------------------------------------------------------------
    FILE* f = fopen(logical_block_path, "rb");

    if (!f) {
        log_error(storage_log, "No se pudo leer el bloque lógico: %s", logical_block_path);
        return;
    }

    char* buffer = malloc(BLOCK_SIZE_INT);
    memset(buffer, 0, BLOCK_SIZE_INT);

    size_t read_bytes = fread(buffer, 1, BLOCK_SIZE_INT, f);
    fclose(f);

    if (read_bytes < BLOCK_SIZE_INT) {
        log_warning(storage_log, "Bloque lógico %s tiene menos datos (%zu bytes)", logical_block_path, read_bytes);
    }

    log_info(storage_log, "Enviando bloque logico %d (%s) al worker %d",
             bloque_logico, logical_block_path, fd_worker);

    // --------------------------------------------------------------------
    // Crear y enviar mensaje
    // --------------------------------------------------------------------
    // struct MyStructureMessage* msg = crear_mensaje();

    // msg->modulo_name = STORAGE;
    // msg->request = PAGE_FAULT;

    // msg->INFOWorkerStorage.direccion = bloque_logico;
    // msg->INFOWorkerStorage.contenido = buffer;

    // enviar_struct(msg, fd_worker);

    free(buffer);
}




bool guardar_contenido_del_bloque(
    char* nombre_file,
    char* tag,
    char* contenido,      // debe tener al menos BLOCK_SIZE_INT bytes
    int bloque_logico,
    int fd_worker
) {
    // -------------------------
    // Rutas principales
    // -------------------------
    char path_tag[PATH_MAX];
    snprintf(path_tag, sizeof(path_tag), "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_metadata[PATH_MAX];
    snprintf(path_metadata, sizeof(path_metadata), "%s/metadata.config", path_tag);

    char path_logical[PATH_MAX];
    snprintf(path_logical, sizeof(path_logical),
             "%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    char path_hash_index[PATH_MAX];
    snprintf(path_hash_index, sizeof(path_hash_index), "%s/blocks_hash_index.config", PUNTO_MONTAJE);

    char path_bitmap[PATH_MAX];
    if (bit_map_path_global && strlen(bit_map_path_global) > 0) {
        snprintf(path_bitmap, sizeof(path_bitmap), "%s", bit_map_path_global);
    } else {
        snprintf(path_bitmap, sizeof(path_bitmap), "%s/bitmap.bin", PUNTO_MONTAJE);
    }

    char path_physical_dir[PATH_MAX];
    snprintf(path_physical_dir, sizeof(path_physical_dir), "%s/physical_blocks", PUNTO_MONTAJE);

    log_info(storage_log, "guardar_contenido_del_bloque: %s/%s bloque_logico=%d (fd=%d)",
             nombre_file, tag, bloque_logico, fd_worker);

    // -------------------------
    // 1) Abrir metadata y validar estado
    // -------------------------
    if (access(path_metadata, F_OK) != 0) {
        log_error(storage_log, "metadata.config no encontrado en %s", path_metadata);
        return false;
    }

    t_config* metadata = config_create(path_metadata);
    if (!metadata) {
        log_error(storage_log, "No se pudo abrir metadata %s", path_metadata);
        return false;
    }

    char* estado_actual = config_get_string_value(metadata, "ESTADO");
    if (!estado_actual) estado_actual = "";

    if (!string_equals_ignore_case(estado_actual, "WORK_IN_PROGRESS")) {
        log_info(storage_log, "No se puede editar %s/%s: ESTADO=%s", nombre_file, tag, estado_actual);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 2) Validar existencia del bloque lógico
    // -------------------------
    if (access(path_logical, F_OK) != 0) {
        log_error(storage_log, "Bloque lógico %d NO existe: %s", bloque_logico, path_logical);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 3) Calcular hash del nuevo contenido
    // -------------------------
    if (!contenido) {
        log_error(storage_log, "Contenido NULL recibido para bloque %d", bloque_logico);
        config_destroy(metadata);
        return false;
    }

    char* digest_new = crypto_md5(contenido, BLOCK_SIZE_INT);
    if (!digest_new) {
        log_error(storage_log, "Error calculando MD5 del nuevo contenido");
        config_destroy(metadata);
        return false;
    }

    log_info(storage_log, "MD5 nuevo contenido: %s", digest_new);

    // -------------------------
    // 4) Abrir blocks_hash_index.config
    // -------------------------
    if (access(path_hash_index, F_OK) != 0) {
        log_error(storage_log, "blocks_hash_index.config no encontrado en %s", path_hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    t_config* hash_index = config_create(path_hash_index);
    if (!hash_index) {
        log_error(storage_log, "No se pudo abrir %s", path_hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 5) Si el hash ya existe → reutilizar bloque físico existente
    // -------------------------
    if (config_has_property(hash_index, digest_new)) {
        char* blockkey = config_get_string_value(hash_index, digest_new); // ej "BLOCK0003"
        log_info(storage_log, "Hash ya existente en index -> %s = %s", digest_new, blockkey);

        // extraer el número del bloque (soportamos formatos BLOCKxxxx o blockxxxx)
        int idx = -1;
        if (sscanf(blockkey, "BLOCK%4d", &idx) != 1) {
            if (sscanf(blockkey, "block%4d", &idx) != 1) {
                // intentar extraer sólo los dígitos
                int d;
                if (sscanf(blockkey, "%d", &d) == 1) idx = d;
            }
        }

        if (idx < 0) {
            log_error(storage_log, "Nombre de bloque inválido en index: %s", blockkey);
            config_destroy(hash_index);
            free(digest_new);
            config_destroy(metadata);
            return false;
        }

        // ruta física objetivo (formato físico: block%04d.dat)
        char path_fisico_obj[PATH_MAX];
        snprintf(path_fisico_obj, sizeof(path_fisico_obj), "%s/block%04d.dat", path_physical_dir, idx);

        if (access(path_fisico_obj, F_OK) != 0) {
            log_error(storage_log, "Bloque físico indicado por index no existe: %s", path_fisico_obj);
            config_destroy(hash_index);
            free(digest_new);
            config_destroy(metadata);
            return false;
        }

        // reasignar hardlink: unlink logical y link physical -> logical
        if (unlink(path_logical) != 0) {
            log_warning(storage_log, "No se pudo unlinkear %s (puede que no exista). errno=%d", path_logical, errno);
            // seguimos intentando linkear de todas formas
        }

        if (link(path_fisico_obj, path_logical) != 0) {
            log_error(storage_log, "Error creando hardlink %s -> %s (errno=%d)", path_fisico_obj, path_logical, errno);
            config_destroy(hash_index);
            free(digest_new);
            config_destroy(metadata);
            return false;
        }

        log_info(storage_log, "Reutilizado bloque físico %s para bloque lógico %d", path_fisico_obj, bloque_logico);

        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return true;
    }

    // -------------------------
    // 6) Si no existe el hash: buscar bloque libre en bitmap
    // -------------------------
    int fd_bitmap = open(path_bitmap, O_RDWR);
    if (fd_bitmap == -1) {
        log_error(storage_log, "No se pudo abrir bitmap %s (errno=%d)", path_bitmap, errno);
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    struct stat sb;
    if (fstat(fd_bitmap, &sb) != 0) {
        log_error(storage_log, "fstat(bitmap) falló (errno=%d)", errno);
        close(fd_bitmap);
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    void* map = mmap(NULL, sb.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd_bitmap, 0);
    if (map == MAP_FAILED) {
        log_error(storage_log, "mmap del bitmap falló (errno=%d)", errno);
        close(fd_bitmap);
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    t_bitarray* bitmap = bitarray_create_with_mode((char*)map, sb.st_size, MSB_FIRST);
    int maxbits = bitarray_get_max_bit(bitmap);
    int bloque_libre = -1;

    // posición 0 reservada (según tu nota)
    for (int i = 1; i < maxbits; i++) {
        if (!bitarray_test_bit(bitmap, i)) {
            bitarray_set_bit(bitmap, i);
            bloque_libre = i;
            break;
        }
    }

    if (bloque_libre == -1) {
        log_error(storage_log, "No se encontraron bloques físicos libres en bitmap");
        bitarray_destroy(bitmap);
        munmap(map, sb.st_size);
        close(fd_bitmap);
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    // persistir bitmap
    msync(map, sb.st_size, MS_SYNC);
    bitarray_destroy(bitmap);
    munmap(map, sb.st_size);
    close(fd_bitmap);

    log_info(storage_log, "Se asignó bloque físico libre: %d", bloque_libre);

    // -------------------------
    // 7) Escribir el contenido en el nuevo bloque físico
    // -------------------------
    char path_fisico_nuevo[PATH_MAX];
    snprintf(path_fisico_nuevo, sizeof(path_fisico_nuevo), "%s/block%04d.dat", path_physical_dir, bloque_libre);

    int fd_out = open(path_fisico_nuevo, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd_out == -1) {
        log_error(storage_log, "No se pudo crear/escribir %s (errno=%d)", path_fisico_nuevo, errno);
        // Intentamos liberar el bit en caso de error (opcional)
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    ssize_t wr = write(fd_out, contenido, BLOCK_SIZE_INT);
    close(fd_out);

    if (wr != BLOCK_SIZE_INT) {
        log_warning(storage_log, "Se escribieron %zd bytes en %s (esperado %d)", wr, path_fisico_nuevo, BLOCK_SIZE_INT);
    }

    // -------------------------
    // 8) Reasignar hardlink del logical al nuevo físico
    // -------------------------
    if (unlink(path_logical) != 0) {
        log_warning(storage_log, "unlink previo %s falló (errno=%d)", path_logical, errno);
    }

    if (link(path_fisico_nuevo, path_logical) != 0) {
        log_error(storage_log, "Error creando hardlink %s -> %s (errno=%d)", path_fisico_nuevo, path_logical, errno);
        // No deshago bitmap aquí, pero podrías implementarlo si lo necesitás
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 9) Actualizar blocks_hash_index.config
    // -------------------------
    // usamos la key en formato "BLOCK%04d"
    char block_key[32];
    snprintf(block_key, sizeof(block_key), "BLOCK%04d", bloque_libre);

    config_set_value(hash_index, digest_new, block_key);
    config_save(hash_index);

    log_info(storage_log, "Agregado en blocks_hash_index: %s = %s", digest_new, block_key);

    // -------------------------
    // 10) Final - liberar recursos
    // -------------------------
    config_destroy(hash_index);
    free(digest_new);
    config_destroy(metadata);

    log_info(storage_log, "guardar_contenido_del_bloque OK -> bloque físico %d (logical %d)", bloque_libre, bloque_logico);
    return true;
}