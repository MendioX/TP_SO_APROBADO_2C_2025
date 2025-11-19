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
	crear_punto_de_montaje();
	/*storage.c*/

	log_info(storage_log, "va a crear iniciar el superbloque");
	iniciar_superbloque();

	/*necesita crear archivos y estructuras?*/
	if (FRESH_START)
	{
		log_info(storage_log, "entra en el verdadero del fresh");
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

void inicializar_fz_nuevo()
{
	log_info(storage_log, "Inicializando file system nuevo");

	eliminar_bitmap_anterior();
	eliminar_blocks_hash_index_anterior();
	eliminar_physical_blocks_anterior();
	eliminar_files_anterior();

	crear_bitmap();
	crear_blocks_hash_index();
	crear_directorio_physical_blocks();
	crear_bloque_fisico_0000();
	crear_directorio_files();
	
	crear_initial_file();
	crear_initial_file_tag();
	crear_initial_file_tag_arch_metadata();
	crear_initial_file_tag_carp_log_blocks();
	crear_initial_file_tag_log_block();

	//crear_initial_file_tag_bloque_log();

	/*Hardlink del bloque logico de initial file a bloque0000 fisico*/

/*

	char *arch_origen_path = string_new();
	string_append(&arch_origen_path, PUNTO_MONTAJE);
	string_append(&arch_origen_path, "/physical_blocks/");
	string_append(&arch_origen_path, "block0000.dat");

	char *hard_link_path = string_new();
	string_append(&hard_link_path, PUNTO_MONTAJE);	
	string_append(&hard_link_path, "/files/initial_file/BASE/");
	string_append(&hard_link_path, "logical_blocks/000000.dat");

	const char *original_file = arch_origen_path;  
    const char *hard_link = hard_link_path;

    // Crea el hard link
    if (link(original_file, hard_link) == 0) {
        printf("Hard link creado correctamente: %s -> %s\n", hard_link, original_file);
    } else {
        printf("Error creando el hard link");
    }

/*	
	const char* archivo_inic = arch_inicio_enlace_path;

	const char* archivo_fin = arch_fin_enlace_path;
	
int devlink;
	
	devlink = link(archivo_fin, archivo_inic);

	if(devlink == 0){
		log_info(storage_log, "hardlink realizado correctamente");
	}
	else{
		log_info(storage_log, "hardlink incorrecto");
	}*/
}


	//crear_initial_file_tag_logical_blocks();
	//crear_initial_file_tag_logical_block();
	
    //crear_file_tag(file,tag);
      // cuantos bloques necesito?

void crear_bloque_fisico_0000()
{
	char *path = string_new();
	string_append(&path, PUNTO_MONTAJE);
	string_append(&path, "/physical_blocks/");
	string_append(&path, "block0000.dat");
	
	verificar_dir(path);

}


void crear_initial_file_tag_log_block()
{
	char *path = string_new();
	string_append(&path, PUNTO_MONTAJE);
	string_append(&path, "/files/initial_file/BASE/logical_blocks/");
	string_append(&path, "000000.dat");
	
	verificar_dir(path);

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

	t_config * initial_file_tag_arch_metadata = config_create(initial_file_tag_arch_metadata_path);

    config_set_value(initial_file_tag_arch_metadata, "TAMAÑO", "0" );

    config_set_value(initial_file_tag_arch_metadata, "BLOCKS", "[0]" );

	config_set_value(initial_file_tag_arch_metadata, "ESTADO", "COMMITED" );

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

	eliminar_carpeta(files_anterior);
}

void eliminar_physical_blocks_anterior()
{
	log_info(storage_log, "Eliminando carpeta physical_blocks anterior");

	char *physical_blocks_anterior = string_new();
	string_append(&physical_blocks_anterior, PUNTO_MONTAJE);
	string_append(&physical_blocks_anterior, "/physical_blocks");

	eliminar_carpeta(physical_blocks_anterior);
}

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
		int fd_cliente_conectado = esperar_cliente(fd_server, storage_log, "Storage");

		// Reservar memoria para el fd
		int *fd_ptr = malloc(sizeof(int));
		*fd_ptr = fd_cliente_conectado;

		free(fd_cliente_conectado);

		pthread_t thread_id_server;
		pthread_create(&thread_id_server, NULL, atender_peticiones, fd_ptr);
		pthread_detach(thread_id_server);
	}

	return NULL;
}

void *atender_peticiones(void *fd_cliente_conectado)
{
	log_info(storage_log, "HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int *)fd_cliente_conectado);

	free(fd_cliente_conectado);

	while (true)
	{
		op_code cod_op = recibir_operacion(fd_cliente);

		switch (cod_op)
		{

		case MENSAJE:
			log_info(storage_log, "NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
			break;
		case PAQUETE:
			log_info(storage_log, "LLEGO UN PAQUETE");
			struct MyStructureMessage *msg_recibido = recibir_struct(fd_cliente);

			log_info(storage_log,

					 "%d\n%d\n%d\n%d\n%s\n",
					 msg_recibido->message_code,
					 msg_recibido->modulo_name,
					 msg_recibido->request,
					 msg_recibido->response,
					 msg_recibido->text);

			struct MyStructureMessage *msg;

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

void iniciar_config()
{

	t_config *storage_config = config_create(string_from_format("/home/utnso/tp20252c/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));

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

	log_info(storage_log, "el valor de PUERTO_ESUCHA es:%s", PUERTO_ESCUCHA);

	printf("archivo de config levantado\n");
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
}
