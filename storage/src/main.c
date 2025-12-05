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

	log_info(storage_log, "va a crear iniciar el superbloque");
	iniciar_superbloque();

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
		log_info(storage_log, "entra en el falso del fresh");
	}

	pthread_t server;

	log_info(storage_log, "crea el hilo server");

	pthread_create(&server, NULL, hilo_server, NULL);

	pthread_detach(server);

	pthread_exit(NULL);

	return 0;
}

void iniciar_fz_existente()
{
	inicializar_bitmap();

	/*Test del bitmap*/
	int i;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	for (i = 0; i < tamaño_bit_map; i++)
	{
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
	log_info(storage_log, "Inicializando file system nuevo");

	//	inicializar_bitmap_fz_nvo();

	/*Test del bitmap*/
	int v;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	for (v = 0; v < tamaño_bit_map; v++)
	{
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
	int block_size = atoi(BLOCK_SIZE);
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

	char *key1 = digest;
	char *valor = "BLOCK0";

	config_set_value(blocks_hash_index, key1, valor);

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
	log_info(storage_log, "Eliminando carpeta files anterior");

	char *files_anterior = string_new();
	string_append(&files_anterior, PUNTO_MONTAJE);
	string_append(&files_anterior, "/files");

	rmdir_recursive(files_anterior);

	// eliminar_carpeta(files_anterior);
}

void rmdir_recursive(const char *path)
{
	char comando[1024];
	snprintf(comando, sizeof(comando), "rm -rf '%s'", path);

	int resultado = system(comando);
	if (resultado != 0)
	{
		perror("Error al ejecutar rm -rf");
		// return -1;
	}
	// return 0;
}

void eliminar_physical_blocks_anterior()
{
	log_info(storage_log, "Eliminando carpeta physical_blocks anterior");

	char *physical_blocks_anterior = string_new();
	string_append(&physical_blocks_anterior, PUNTO_MONTAJE);
	string_append(&physical_blocks_anterior, "/physical_blocks");

	// int cant_bits = bitarray_get_max_bit(bitarray);

	int i;
	int fs_size = atoi(FS_SIZE);
	int block_size = atoi(BLOCK_SIZE);

	int tamaño_bit_map = fs_size / block_size;

	for (i = 0; i < tamaño_bit_map; i++)
	{

		if (bitarray_test_bit(bitarray, i))
		{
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
	log_info(storage_log, "Eliminando archivo de block hash index anterior");

	char *blocks_hash_index_anterior = string_new();
	string_append(&blocks_hash_index_anterior, PUNTO_MONTAJE);
	string_append(&blocks_hash_index_anterior, "/blocks_hash_index.config");

	eliminar_archivo(blocks_hash_index_anterior);
}

void eliminar_bitmap_anterior()
{
	log_info(storage_log, "Eliminando archivo de bitmap anterior");

	char *bitmap_anterior = string_new();
	string_append(&bitmap_anterior, PUNTO_MONTAJE);
	string_append(&bitmap_anterior, "/bitmap.bin");

	eliminar_archivo(bitmap_anterior);
}

void eliminar_archivo(char *path)
{
	if (!existe_dir(path))
	{
		log_info(storage_log, "archivo %s encontrado, eliminando\n", path);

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
		log_info(storage_log, "carpeta %s encontrada, eliminando\n", path);

		if (rmdir(path) == 0)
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

void *atender_peticiones(void *fd_cliente_conectado)
{ // inic atender_peticiones
	log_info(storage_log, "HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int *)fd_cliente_conectado);

	free(fd_cliente_conectado);

	while (true)
	{ // inic while
		op_code cod_op = recibir_operacion(fd_cliente);

		log_info(storage_log, "Se recibe una operacion");

		struct MyStructureMessage *msj_recibido = recibir_struct(fd_cliente);

		switch (cod_op)
		{ // inic switch
		case MENSAJE:
			log_info(storage_log, "NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
			break;

		case PAQUETE: // inic case PAQUETE
			switch (msj_recibido->message_code)
			{
			case COD_1: // inic case COD_1
				if ((msj_recibido->request) == HANDSHAKE)
				{
					log_info(storage_log, "%d\n%d\n%d\n%d\n%s\n%d\n",
							 msj_recibido->message_code,
							 msj_recibido->modulo_name,
							 msj_recibido->request,
							 msj_recibido->response,
							 msj_recibido->text,
							 msj_recibido->worker_id);

					struct MyStructureMessage *msg = crear_mensaje();

					msg->message_code = COD_1;
					msg->modulo_name = STORAGE;
					msg->request = HANDSHAKE;
					msg->response = OK;
					msg->text = "SOY UN STORAGE";
					msg->INFOWorkerStorage.tamanio = atoi(BLOCK_SIZE);

					enviar_struct(msg, fd_cliente);
					free(msg);
					cant_workers++;
					log_info(storage_log, "Conexión de Worker: “##Se conecta el Worker <%d> - Cantidad de Workers: <%d>", msj_recibido->worker_id, cant_workers);
					free(msj_recibido);
				}
				break; // fin switch

			case COD_2:
				switch (msj_recibido->INFOWorkerStorage.instruccion) // inic switch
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

					create(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag); // create(nombre_file, tag);
					// create("ES_UNA", "PRUEBA");
					log_info(storage_log, "CREATE FINALIZADO");
					break;
				case TRUNCATE:
					log_info(storage_log, "SE RECIBE TRUNCATE");
					// truncate(nombre_file, tag, tamanio);
					break;

				case WRITE:
					log_info(storage_log, "SE RECIBE WRITE");
					// msj_recibido->query_name;
					// msj_recibido->INFOWorkerStorage.tag;
					// msj_recibido->INFOWorkerStorage.direccion;
					// msj_recibido->INFOWorkerStorage.contenido;

					// write(nombre_file, tag, direccion_base, contenido);
					break;

				case READ:
					log_info(storage_log, "SE RECIBE READ");
					// msj_recibido->query_name;
					// msj_recibido->INFOWorkerStorage.tag;
					// msj_recibido->INFOWorkerStorage.direccion;
					// msj_recibido->INFOWorkerStorage.tamanio;
					// read(nombre_file, tag, direccion_base, tamanio);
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
					// commit(nombre_file, tag);
					break;

				case FLUSH:
					log_info(storage_log, "SE RECIBE FLUSH");
					// msj_recibido->query_name;
					// msj_recibido->INFOWorkerStorage.tag;
					// flush(nombre_file, tag);
					break;

				case DELETE:
					log_info(storage_log, "SE RECIBE DELETE");
					// msj_recibido->query_name;
					// msj_recibido->INFOWorkerStorage.tag;
					// delete(nombre_file, tag);
					break;
				}
				break;
			}
		} // fin switch
	} // fin while

} // fin atender_peticiones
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

	// t_config *storage_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));

	//t_config *storage_config = config_create(archivo_config);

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

	log_info(storage_log, "archivo de config creado correctamente");
}

void crear_punto_de_montaje()
{
	log_info(storage_log, "Creando punto de montaje si no se encuentra");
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
	string_append(&superbloque_path, "/superblock.config");

	superbloque = config_create(superbloque_path);

	log_info(storage_log, "va a buscar los valores al archivo de super bloque");

	FS_SIZE = config_get_string_value(superbloque, "FS_SIZE");
	BLOCK_SIZE = config_get_string_value(superbloque, "BLOCK_SIZE");

	log_info(storage_log, "el valor de FS_SIZE es:%s", FS_SIZE);
	log_info(storage_log, "el valor de BLOCK_SIZE es:%s", BLOCK_SIZE);
	log_info(storage_log, "Achivo superbloque iniciado");
	log_info(storage_log, "FS_SIZE:%s, BLOCK_SIZE:%s", FS_SIZE, BLOCK_SIZE);
}
