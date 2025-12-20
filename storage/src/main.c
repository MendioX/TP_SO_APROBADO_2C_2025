#include <utils/hello.h>

#include "storage.h"

int fd_server;

t_log *storage_log;

char *archivo_config = NULL;

t_config *superbloque;

void *mappeo;

t_bitarray *bitarray;

t_config *blocks_hash_index;

t_dictionary* mutex_dict;
pthread_mutex_t mutex_dict_lock;
pthread_mutex_t mutex_bitmap;
pthread_mutex_t mutex_tabla_hash;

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

int cant_workers;

t_config *storage_config = NULL;
 t_config *network_config = NULL;

int main(int argc, char *argv[])
{

    // printf("Cantidad de argumentos: %d\n", argc);
    // for (int i = 0; i < argc; i++)
    // {
    //     printf("Argumento %d: %s\n", i, argv[i]);
    // }

    identificar_modulo(argc, argv, &archivo_config, 1);

    /*Crea el log*/
    storage_log = log_create("storage.log", "STORAGE", 1, LOG_LEVEL_INFO);

    /*Lee el archivo de config*/
    iniciar_config();

    /*inicia dicc de mutex*/
    mutex_manager_init();

    /*storage.c*/
    crear_punto_de_montaje();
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
        //iniciar_fz_existente();
    }


   // dump_bitmap();

    pthread_t server;

    log_info(storage_log, "crea el hilo server");

    pthread_create(&server, NULL, hilo_server, NULL);

    pthread_detach(server);

    pthread_exit(NULL);

    // log_destroy(storage_log);
    // free(archivo_config);
    // config_destroy(superbloque);
    // free(mappeo);
    // config_destroy(blocks_hash_index);

    // free(PUERTO_ESCUCHA);
    // free(PUNTO_MONTAJE);
    // free(LOG_LEVEL);
    // free(FS_SIZE);
    // free(BLOCK_SIZE);
    // free(bit_map_path_global);


    limpiar_todos_recursos();
    return 0;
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

    // for(i=0;i<tamaño_bit_map; i++){
    // 	log_info(storage_log, "test de bit n:%d", bitarray_test_bit(bitarray, i));

    // }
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
    free(block_hash_index_path);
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

    free(bitmap_path);
}


// void crear_bitmap()
// {
// 	char *bitmap_path = string_new();
// 	string_append(&bitmap_path, PUNTO_MONTAJE);
// 	string_append(&bitmap_path, "/bitmap.bin");

// 	FILE *archivo_bitmap = fopen(bitmap_path, "a+");
// 	// "a+": para que se genere si no existe y no se elimine todo si ya fue creado.

// 	int fildes = fileno(archivo_bitmap);
// 	// El file descriptor utilizado por MMap

// 	int fs_size = atoi(FS_SIZE);
// 	int block_size = atoi(BLOCK_SIZE);

// 	int tamaño_bit_map = fs_size / block_size;

// 	ftruncate(fildes, tamaño_bit_map);

// 	void *mappeo = mmap(0, tamaño_bit_map, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);

// 	bitarray = bitarray_create_with_mode(mappeo, tamaño_bit_map, LSB_FIRST);

// 	// forma de operar
// 	// strncpy(mappeo, "Hello World", strlen("Hello World") + 1);
// 	// msync(mappeo, strlen("Hello World") + 1, MS_SYNC);
// 	// Hello World (en el archivo)
// 	// strncpy(mappeo + 6, "UTNSO", strlen("UTNSO") + 1);
// 	// msync(mappeo, tamanio, MS_SYNC)
// 	// Hello UTNSO (tengo ahora en el archivo)

// 	log_info(storage_log, "Nuevo bitmap creado");
// }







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






void *hilo_server()
{
    log_info(storage_log, "LOG INICIADO - STORAGE");

    fd_server = iniciar_servidor(PUERTO_ESCUCHA, storage_log, "Server levantado OK");

    log_info(storage_log, "SERVIDOR - multi-hilo iniciado");

    cant_workers = 0;

    while (true)
    {
        int fd_cliente_conectado = esperar_cliente(fd_server, storage_log, "Worker");

        // Reservar memoria para el fd
        int *fd_ptr = malloc(sizeof(int));
        *fd_ptr = fd_cliente_conectado;

            // free(fd_cliente_conectado);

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
    { // inic while inic
        op_code cod_op = recibir_operacion(fd_cliente);
        log_info(storage_log, "Se recibe una operacion");
        
        if (cod_op == DESCONEXION)
        {
            cant_workers--;
            log_info(storage_log, "Se perdio conexion con Worker, finalizando Hilo para el fd = %d", fd_cliente);
            // destruir_struct(msj_recibido);
            // destruir_struct(msg_response);
            close(fd_cliente);
            return NULL;
        }
        
         struct MyStructureMessage *msj_recibido = recibir_struct(fd_cliente);
         struct MyStructureMessage *msg_response = crear_mensaje();


        switch (cod_op)
        { // inic switch cod_op
        case DESCONEXION:
            cant_workers--;
            log_info(storage_log, "Se perdio conexion con Worker, finalizando Hilo para el fd = %d", fd_cliente);
            // destruir_struct(msj_recibido);
            // destruir_struct(msg_response);
            return NULL;
        break;

        case MENSAJE:
            log_info(storage_log, "NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
        break;

        case PAQUETE: // inic case PAQUETE


         usleep(RETARDO_OPERACION * 1000);
         
            switch (msj_recibido->message_code)
                {
                case COD_1: // inic case COD_1
                    if ((msj_recibido->request) == HANDSHAKE)
                        {
                            

                            msg_response->message_code = COD_1;
                            msg_response->modulo_name = STORAGE;
                            msg_response->request = HANDSHAKE;
                            msg_response->response = OK;
                            free(msg_response->text);
                            msg_response->text = strdup("SOY UN STORAGE");
                            msg_response->INFOWorkerStorage.tamanio = atoi(BLOCK_SIZE);

                            enviar_struct(msg_response, fd_cliente);
                            // free(msg);
                            cant_workers++;
                            log_info(storage_log, "Conexión de Worker: “##Se conecta el Worker <%d> - Cantidad de Workers: <%d>", msj_recibido->worker_id, cant_workers);
                            // free(msj_recibido);
                        }
                break; // fin switch

                case COD_2:

                // struct MyStructureMessage *msg_response = crear_mensaje();
                
                switch (msj_recibido->INFOWorkerStorage.instruccion) {
                                case CREATE:

                                    lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);


                                        if(existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free(msg_response->text);
                                            msg_response->text = strdup("YA EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);
                                            
                                          
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }

                                    create(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag);  // create(nombre_file, tag); 
                                    log_info(storage_log, "##<%d> - File Creado <%s>:<%s>",msj_recibido->query_id,msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag);
                                    


                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = OK;
                                            free( msg_response->text);
                                            msg_response->text = strdup("CREATE EXITOSO"); 
                                            enviar_struct(msg_response, fd_cliente);

                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                break;

                                case TRUNCATE:

                                    lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    pthread_mutex_lock(&mutex_bitmap);
                                    pthread_mutex_lock(&mutex_tabla_hash);

                                          // validar existencia y validar estado COMMITED
                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            pthread_mutex_unlock(&mutex_bitmap);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }

                                    if (is_commited(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag))
                                    {
                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO SE PUEDE OPERAR SOBRE UN FILE:TAG COMMITED - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            pthread_mutex_unlock(&mutex_bitmap);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 
                                    }
                                    
                                    op_truncate(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag,msj_recibido->INFOWorkerStorage.tamanio);
                                    update_metadata(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag,msj_recibido->INFOWorkerStorage.tamanio, "WORK_IN_PROGRESS");
                                    log_info(storage_log, "##<%d> - File Truncado <%s>:<%s> - Tamaño: <%d>",msj_recibido->query_id,msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.tamanio);
                                    
                                               msg_response->modulo_name = STORAGE;
                                            msg_response->response = OK;
                                            free( msg_response->text);
                                            msg_response->text = strdup("TRUNCATE EXITOSO"); 
                                            enviar_struct(msg_response, fd_cliente);        
                                    pthread_mutex_unlock(&mutex_bitmap);
                                    pthread_mutex_unlock(&mutex_tabla_hash);
                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                break;

                                // Se necesita saber en que campo de la estructura viene el filedestino
                                case TAG:

                                 lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                 lock_file_tag( msj_recibido->INFOWorkerStorage.contenido,msj_recibido->INFOWorkerStorage.tagdestino);

                                if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);
                                            
                                            // pthread_mutex_unlock(&mutex_tabla_hash);
                                            // pthread_mutex_unlock(&mutex_bitmap);
                                             lock_file_tag( msj_recibido->INFOWorkerStorage.contenido,msj_recibido->INFOWorkerStorage.tagdestino);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }


                                        if(existe_file_tag(msj_recibido->text,msj_recibido->INFOWorkerStorage.tagdestino)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("YA EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);
                                            
                                                // pthread_mutex_unlock(&mutex_tabla_hash);
                                                // pthread_mutex_unlock(&mutex_bitmap);
                                            unlock_file_tag( msj_recibido->INFOWorkerStorage.contenido,msj_recibido->INFOWorkerStorage.tagdestino);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }
                                    
                                 copy_tag(msj_recibido->query_name, // file src
                                             msj_recibido->INFOWorkerStorage.tag,  // tag src
                                             msj_recibido->text, // file destino
                                             msj_recibido->INFOWorkerStorage.tagdestino); // tag destino
                                    log_info(storage_log, "##<%d> - Tag creado <%s>:<%s>",msj_recibido->query_id,msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = OK;
                                            free( msg_response->text);
                                            msg_response->text = strdup("TAG EXITOSO"); 
                                            enviar_struct(msg_response, fd_cliente);

                                unlock_file_tag( msj_recibido->INFOWorkerStorage.contenido,msj_recibido->INFOWorkerStorage.tagdestino);
                                unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                break;

                                case COMMIT:
                                lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                log_info(storage_log, "SE RECIBE COMMIT");

                                     if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                             free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);
                                          
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }
                                update_metadata(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag , -1 , "COMMITED");

                                msg_response->modulo_name = STORAGE;
                                msg_response->response = OK;
                                 
                                enviar_struct(msg_response, fd_cliente);
                                unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                //dump_bitmap();
                                break;

                                case WRITE:

                                    lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    pthread_mutex_lock(&mutex_bitmap);
                                    pthread_mutex_lock(&mutex_tabla_hash);
                                    

                                    // validar existencia y validar estado COMMITED
                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                             free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            pthread_mutex_unlock(&mutex_bitmap);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }

                                    if (is_commited(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag))
                                    {
                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO SE PUEDE OPERAR SOBRE UN FILE:TAG COMMITED - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            pthread_mutex_unlock(&mutex_bitmap);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 
                                    }
                                    

                                    
                                    if(guardar_contenido_del_bloque(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.contenido,msj_recibido->INFOWorkerStorage.direccion, fd_cliente)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = OK;
                                            msg_response->request = WRITE;
                                            enviar_struct(msg_response, fd_cliente);

                                            update_metadata(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.direccion, "WORK_IN_PROGRESS");
                                            log_info(storage_log, "##<%d> - Bloque Lógico Escrito <%s>:<%s> - Número de Bloque: <%d>",
                                                msj_recibido->query_id, 
                                                msj_recibido->query_name,
                                                msj_recibido->INFOWorkerStorage.tag, 
                                                msj_recibido->INFOWorkerStorage.direccion);
                                    }
                                   
                                   
                                    pthread_mutex_unlock(&mutex_tabla_hash);
                                    pthread_mutex_unlock(&mutex_bitmap);
                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                break;
                                        
                                case READ:

                                    lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    //  pthread_mutex_lock(&mutex_bitmap);
                                    // pthread_mutex_lock(&mutex_tabla_hash);

                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                           
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }
                                       
                                   if(enviar_bloque_logico_worker(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag,msj_recibido->INFOWorkerStorage.direccion, fd_cliente)){
                                    log_info(storage_log, "##<%d> - Bloque Lógico Leído <%s>:%s> - Número de Bloque: <%d>",msj_recibido->query_id, msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.direccion);
                                    }
                                    //  pthread_mutex_unlock(&mutex_bitmap);
                                    // pthread_mutex_unlock(&mutex_tabla_hash);
                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                break;

                                case PAGE_FAULT:
                                      lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    // pthread_mutex_lock(&mutex_bitmap);
                                    // pthread_mutex_lock(&mutex_tabla_hash);
                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                           
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }
                                    
                                   if(enviar_bloque_logico_worker(msj_recibido->query_name, msj_recibido->INFOWorkerStorage.tag,msj_recibido->INFOWorkerStorage.direccion, fd_cliente)){
                                    log_info(storage_log, "##<%d> - Bloque Lógico Leído <%s>:%s> - Número de Bloque: <%d>",msj_recibido->query_id, msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag, msj_recibido->INFOWorkerStorage.direccion);
                                    }
                                    // pthread_mutex_unlock(&mutex_bitmap);
                                    // pthread_mutex_unlock(&mutex_tabla_hash);
                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                break;

                                case LENGHT_TABLA:

                                 lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                    // validar existencia y validar estado COMMITED
                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                           
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }else{
                                            // int tamanio_tag(char* file, char* tag )

                                       int aux =   tamanio_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                       if (aux < 0) //menor a 0
                                       {
                                             msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                       } else{

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = OK;
                                            msg_response->INFOWorkerStorage.tamanio;

                                       }
                                        
                                    }

                                      enviar_struct(msg_response, fd_cliente);
                                 unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);

                                break;

                                case DELETE:

                                    lock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    pthread_mutex_lock(&mutex_bitmap);
                                    pthread_mutex_lock(&mutex_tabla_hash);

                                    if(!existe_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag)){

                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            free( msg_response->text);
                                            msg_response->text = strdup("NO EXISTE EL FILE:TAG SOLICITADO - FINALIZAR"); 
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_bitmap);
                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 

                                    }

                                    
                                    if(!eliminar_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag, fd_cliente )) {
                                            
                                            msg_response->modulo_name = STORAGE;
                                            msg_response->response = ERROR;
                                            msg_response->request = DELETE;
                                            free( msg_response->text);
                                            msg_response->text = strdup("ERROR FUERA DE CONTROL DE STORAGE");
                                            enviar_struct(msg_response, fd_cliente);

                                            pthread_mutex_unlock(&mutex_bitmap);
                                            pthread_mutex_unlock(&mutex_tabla_hash);
                                            unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                            break; 
                                    }
                                    log_info(storage_log, "##<%d> - Tag Eliminado <%s>:<%s>",msj_recibido->query_id, msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    
                                    pthread_mutex_unlock(&mutex_bitmap);
                                    pthread_mutex_unlock(&mutex_tabla_hash);
                                    unlock_file_tag(msj_recibido->query_name,msj_recibido->INFOWorkerStorage.tag);
                                    //  dump_bitmap();
                                break;

                    
                    }
                        
                break;
                } // fin switch

            // destruir_struct(msj_recibido);
            // destruir_struct(msg);
        
       } // fin while

             destruir_struct(msj_recibido);
             destruir_struct(msg_response);
            
    } // fin while inic


}// fin atender_peticiones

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

    char *key1 = strdup("TAMAÑO");
    char *numero_en_string = string_itoa(0);
    char *key2 = strdup("BLOCKS");
    char *bloques = strdup("[0]");
    char *key3 = strdup("ESTADO");
    char *estado = strdup("WORK_IN_PROGRESS");

    config_set_value(arch_metadata, key1, numero_en_string);
    config_set_value(arch_metadata, key2, bloques);
    config_set_value(arch_metadata, key3, estado);

    config_save(arch_metadata);
    config_destroy(arch_metadata);

    free(file_path); free(tag_path); free(metadata);
    free(key1);free(key2); free(key3); free(numero_en_string); free(bloques); free(estado);
    log_info(storage_log, "archivo de metadata creado");
}

void iniciar_config()
{

     signal(SIGINT, manejar_senal_terminacion);   // Ctrl+C
    signal(SIGTERM, manejar_senal_terminacion);  // kill command
    signal(SIGSEGV, manejar_senal_terminacion);  // Segmentation fault


    // t_config *storage_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));
    char* config = string_from_format("configs/%s.cfg", archivo_config);
    char* network= strdup("configs/network.cfg");
    storage_config = config_create(config);
    network_config = config_create(network);

    free(config);
    free(network);
    if (storage_config == NULL)
    {
        perror("Error al cargar el config");
        exit(EXIT_FAILURE);
    }

      if (network_config == NULL)
    {
        perror("Error al cargar el config RED");
        exit(EXIT_FAILURE);
    }

    PUERTO_ESCUCHA = (char*)config_get_string_value(network_config, "PUERTO_ESCUCHA");
    FRESH_START = (strcmp(config_get_string_value(storage_config, "FRESH_START"), "TRUE") == 0) ? true : false;
    RETARDO_OPERACION = config_get_int_value(storage_config, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_int_value(storage_config, "RETARDO_ACCESO_BLOQUE");
    PUNTO_MONTAJE = (char*)config_get_string_value(storage_config, "PUNTO_MONTAJE");
    LOG_LEVEL = (char*)config_get_string_value(storage_config, "LOG_LEVEL");

    log_info(storage_log, "archivo de config creado correctamente");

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

void op_truncate(char *nombre_file, char *tag, int tamanio)
{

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
    if (!dir)
    {
        log_info(storage_log, "No se pudo abrir logical_blocks, creando desde cero.");
        mkdir(path_logical_blocks, 0777);
    }
    else
    {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL)
        {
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
    if (bloques_necesarios == bloques_existentes)
    {
        log_info(storage_log, "No se requiere ajuste. Mismo número de bloques.");
        return;
    }

    // Caso 1: No hay logical_blocks o estamos agrandando
    if (bloques_necesarios > bloques_existentes)
    {

        int diferencia = bloques_necesarios - bloques_existentes;
        log_info(storage_log, "Aumentando bloques: agregando %d nuevos.", diferencia);

        for (int i = bloques_existentes; i < bloques_necesarios; i++)
        {

            char nombre_bloque[32];
            sprintf(nombre_bloque, "%06d.dat", i);

            char path_bloque_logico[PATH_MAX];
            sprintf(path_bloque_logico, "%s/%s", path_logical_blocks, nombre_bloque);

            if (link(path_physical_block, path_bloque_logico) == 0)
            {
                log_info(storage_log, "Link creado %s -> %s", path_bloque_logico, path_physical_block);
            }
            else
            {
                log_info(storage_log, "Error creando link %s (errno=%d)", path_bloque_logico, errno);
            }
        }

        return;
    }

    // Caso 2: Reducir cantidad (tamaño menor)
    if (bloques_necesarios < bloques_existentes)
    {

        log_info(storage_log, "Reduciendo bloques: eliminando %d bloques finales.",
                 bloques_existentes - bloques_necesarios);

        // Eliminar desde el último hacia atrás
        for (int i = bloques_necesarios; i < bloques_existentes; i++)
        {

            char nombre_bloque[32];
            sprintf(nombre_bloque, "%06d.dat", i);

            char path_bloque_logico[PATH_MAX];
            sprintf(path_bloque_logico, "%s/%s", path_logical_blocks, nombre_bloque);

            if (unlink(path_bloque_logico) == 0)
            {
                log_info(storage_log, "Bloque eliminado: %s", path_bloque_logico);
            }
            else
            {
                log_info(storage_log, "Error eliminando %s (errno=%d)", path_bloque_logico, errno);
            }
        }

        return;
    }
}

void update_metadata(char *nombre_file, char *tag, int tamanio, char *estado)
{
    log_info(storage_log, "Actualizando metadata con hash mapping para %s/%s",
             nombre_file, tag);

    // -------------------------------
    // 1) Paths
    // -------------------------------
    char path_tag[PATH_MAX];
    sprintf(path_tag, "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_metadata[PATH_MAX];
    sprintf(path_metadata, "%s/metadata.config", path_tag);

    char path_logical_blocks[PATH_MAX];
    sprintf(path_logical_blocks, "%s/logical_blocks", path_tag);

    char path_blocks_hash[PATH_MAX];
    sprintf(path_blocks_hash, "%s/blocks_hash_index.config", PUNTO_MONTAJE);

    // -------------------------------
    // 2) Cargar metadata existente
    // -------------------------------
    t_config *metadata = config_create(path_metadata);
    if (!metadata)
    {
        log_error(storage_log, "No se pudo abrir metadata.config en %s", path_metadata);
        return;
    }

    // -------------------------------
    // 3) Abrir blocks_hash_index.config
    // -------------------------------
    t_config *blocks_hash_index = config_create(path_blocks_hash);
    if (!blocks_hash_index)
    {
        log_error(storage_log, "No se pudo abrir blocks_hash_index.config");
        config_destroy(metadata);
        return;
    }

    // -------------------------------
    // 4) Contar bloques lógicos --- escanear el directorio
    // -------------------------------
    DIR *dir = opendir(path_logical_blocks);
    if (!dir)
    {
        log_error(storage_log, "No se pudo abrir logical_blocks en %s", path_logical_blocks);
        config_destroy(metadata);
        config_destroy(blocks_hash_index);
        return;
    }

    int max_bloque_logico = -1;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        // extraer el número NNNNNN.dat → entero
        int bloq = atoi(entry->d_name);
        if (bloq > max_bloque_logico)
            max_bloque_logico = bloq;
    }
    closedir(dir);

    if (max_bloque_logico < 0)
    {
        log_error(storage_log, "No existen bloques lógicos en %s", path_logical_blocks);
        config_destroy(metadata);
        config_destroy(blocks_hash_index);
        return;
    }

    int total_logicos = max_bloque_logico + 1;
    log_info(storage_log, "Total de bloques lógicos detectados: %d", total_logicos);

    // -------------------------------
    // 5) Crear array físico
    // -------------------------------
    int *bloques_fisicos = calloc(total_logicos, sizeof(int));

    // -------------------------------
    // 6) Recorrer del 0 al max
    // -------------------------------
    for (int bloq = 0; bloq < total_logicos; bloq++)
    {

        char path_bloq[PATH_MAX];
        sprintf(path_bloq, "%s/%06d.dat", path_logical_blocks, bloq);

        FILE *f = fopen(path_bloq, "rb");
        if (!f)
        {
            // log_error(storage_log, "No se puede leer: %s", path_bloq);
            bloques_fisicos[bloq] = 0;
            continue;
        }

        // leer 16 bytes
        char buffer[BLOCK_SIZE_INT];
        fread(buffer, 1, BLOCK_SIZE_INT, f);
        fclose(f);

        // hash
        char *digest = crypto_md5(buffer, BLOCK_SIZE_INT);

        // buscar entrada en config
        char *entry_val = config_get_string_value(blocks_hash_index, digest);
        if (!entry_val)
        {
            // log_error(storage_log,
            //           "Hash inexistente en blocks_hash_index: %s (bloque lógico %d)",
            //           digest, bloq);
            free(digest);
            bloques_fisicos[bloq] = 0;
            continue;
        }

        // entry_val = "BLOCK0014"
        int bloque_fisico = atoi(entry_val + 5); // salteamos "BLOCK"
        bloques_fisicos[bloq] = bloque_fisico;

        free(digest);
    }

    // -------------------------------
    // 7) Construir string BLOCKS=[x,y,z]
    // -------------------------------
    char bloques_str[4096];
    strcpy(bloques_str, "[");

    for (int i = 0; i < total_logicos; i++)
    {
        char tmp[32];
        sprintf(tmp, "%d", bloques_fisicos[i]);
        strcat(bloques_str, tmp);

        if (i < total_logicos - 1)
            strcat(bloques_str, ",");
    }

    strcat(bloques_str, "]");

    // log_info(storage_log, "Nuevo mapping físico: %s", bloques_str);

    // -------------------------------
    // 8) Guardar metadata
    // -------------------------------
    config_set_value(metadata, "BLOCKS", bloques_str);
    config_set_value(metadata, "ESTADO", estado);

    if (tamanio > 0)
    {
        char tamaño_str[32];
        sprintf(tamaño_str, "%d", tamanio);
        config_set_value(metadata, "TAMAÑO", tamaño_str);
    }

    config_save(metadata);

    // cleanup
    config_destroy(metadata);
    config_destroy(blocks_hash_index);
    free(bloques_fisicos);

    log_info(storage_log, "Metadata actualizado correctamente (%s/%s)", nombre_file, tag);
}

bool enviar_bloque_logico_worker(char *nombre_file, char *tag, int bloque_logico, int fd_worker)
{

    char logical_block_path[512];
    snprintf(logical_block_path, sizeof(logical_block_path),
             "%s/files/%s/%s/logical_blocks/%06d.dat",
             PUNTO_MONTAJE, nombre_file, tag, bloque_logico);

    // Verificar existencia
    if (access(logical_block_path, F_OK) != 0)
    {    struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = ERROR;
                            msg_response->request = READ;
                            free(msg_response->text);
                            msg_response->text = strdup("LECTURA FUERA DE ESPACIO DE DIRECCIONES LOGICAS");
                            enviar_struct(msg_response, fd_worker);
                            destruir_struct(msg_response);
        log_error(storage_log, "Bloque lógico %d no existe en %s/%s", bloque_logico, nombre_file, tag);
        return false;
    }

    // --------------------------------------------------------------------
    // Leer el archivo directamente (es un hardlink → contiene el bloque físico real)
    // --------------------------------------------------------------------
    FILE *f = fopen(logical_block_path, "rb");

    if (!f)
    {
        log_error(storage_log, "No se pudo leer el bloque lógico: %s", logical_block_path);

         struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = ERROR;
                            msg_response->request = READ;
                             free(msg_response->text);
                            msg_response->text = strdup("LECTURA FUERA DE ESPACIO DE DIRECCIONES LOGICAS");
                            enviar_struct(msg_response, fd_worker);
                              destruir_struct(msg_response);
        return false;
    }

    char *buffer = malloc(BLOCK_SIZE_INT);
    memset(buffer, 0, BLOCK_SIZE_INT);

    size_t read_bytes = fread(buffer, 1, BLOCK_SIZE_INT, f);
    fclose(f);

    if (read_bytes < BLOCK_SIZE_INT)
    {
        log_warning(storage_log, "Bloque lógico %s tiene menos datos (%zu bytes)", logical_block_path, read_bytes);
    }

    log_info(storage_log, "Enviando bloque logico %d (%s) al worker %d",
             bloque_logico, logical_block_path, fd_worker);

    // --------------------------------------------------------------------
    // Crear y enviar mensaje
    // --------------------------------------------------------------------
     struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = OK;
                            msg_response->request = READ;
                            msg_response->INFOWorkerStorage.direccion = bloque_logico;
                            free(msg_response->INFOWorkerStorage.contenido );
                            msg_response->INFOWorkerStorage.contenido = buffer;
                            msg_response->INFOWorkerStorage.tamanio =  tamanio_tag(nombre_file, tag);
                            
                            enviar_struct(msg_response, fd_worker);
                            destruir_struct(msg_response);

    return true;
}

bool guardar_contenido_del_bloque(char *nombre_file, char *tag, char *contenido, int bloque_logico, int fd_worker)
{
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
    if (bit_map_path_global && strlen(bit_map_path_global) > 0)
    {
        snprintf(path_bitmap, sizeof(path_bitmap), "%s", bit_map_path_global);
    }
    else
    {
        snprintf(path_bitmap, sizeof(path_bitmap), "%s/bitmap.bin", PUNTO_MONTAJE);
    }

    char path_physical_dir[PATH_MAX];
    snprintf(path_physical_dir, sizeof(path_physical_dir), "%s/physical_blocks", PUNTO_MONTAJE);

    log_info(storage_log, "guardar_contenido_del_bloque: %s/%s bloque_logico=%d (fd=%d)",
             nombre_file, tag, bloque_logico, fd_worker);

    // -------------------------
    // 1) Abrir metadata y validar estado
    // -------------------------
    if (access(path_metadata, F_OK) != 0)
    {
        log_error(storage_log, "metadata.config no encontrado en %s", path_metadata);
        return false;
    }

    t_config *metadata = config_create(path_metadata);
    if (!metadata)
    {
        log_error(storage_log, "No se pudo abrir metadata %s", path_metadata);
        return false;
    }

    char *estado_actual = config_get_string_value(metadata, "ESTADO");
    if (!estado_actual)
        estado_actual = "";

    if (!string_equals_ignore_case(estado_actual, "WORK_IN_PROGRESS"))
    {
        log_info(storage_log, "No se puede editar %s/%s: ESTADO=%s", nombre_file, tag, estado_actual);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 2) Validar existencia del bloque lógico
    // -------------------------
    if (access(path_logical, F_OK) != 0)
    {
        log_error(storage_log, "Bloque lógico %d NO existe: %s", bloque_logico, path_logical);
        config_destroy(metadata);
                            struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = ERROR;
                            msg_response->request = WRITE;
                            free(msg_response->text);
                            msg_response->text = strdup("FUERA DE ESPACIO DE DIRECCIONES LOGICAS");
                            enviar_struct(msg_response, fd_worker);
                            destruir_struct(msg_response);

        return false;
    }

    // -------------------------
    // 3) Calcular hash del nuevo contenido
    // -------------------------
    if (!contenido)
    {
        log_error(storage_log, "Contenido NULL recibido para bloque %d", bloque_logico);
        config_destroy(metadata);
        return false;
    }

    char *digest_new = crypto_md5(contenido, BLOCK_SIZE_INT);
    if (!digest_new)
    {
        log_error(storage_log, "Error calculando MD5 del nuevo contenido");
        config_destroy(metadata);
        return false;
    }

    log_info(storage_log, "MD5 nuevo contenido: %s", digest_new);

    // -------------------------
    // 4) Abrir blocks_hash_index.config
    // -------------------------
    if (access(path_hash_index, F_OK) != 0)
    {
        log_error(storage_log, "blocks_hash_index.config no encontrado en %s", path_hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    t_config *hash_index = config_create(path_hash_index);
    if (!hash_index)
    {
        log_error(storage_log, "No se pudo abrir %s", path_hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    // -------------------------
    // 5) Si el hash ya existe → reutilizar bloque físico existente
    // -------------------------
    if (config_has_property(hash_index, digest_new))
    {
        char *blockkey = config_get_string_value(hash_index, digest_new); // ej "BLOCK0003"
        log_info(storage_log, "Hash ya existente en index -> %s = %s", digest_new, blockkey);

        // extraer el número del bloque (soportamos formatos BLOCKxxxx o blockxxxx)
        int idx = -1;
        if (sscanf(blockkey, "BLOCK%4d", &idx) != 1)
        {
            if (sscanf(blockkey, "block%4d", &idx) != 1)
            {
                // intentar extraer sólo los dígitos
                int d;
                if (sscanf(blockkey, "%d", &d) == 1)
                    idx = d;
            }
        }

        if (idx < 0)
        {
            log_error(storage_log, "Nombre de bloque inválido en index: %s", blockkey);
            config_destroy(hash_index);
            free(digest_new);
            config_destroy(metadata);
            return false;
        }

        // ruta física objetivo (formato físico: block%04d.dat)
        char path_fisico_obj[PATH_MAX];
        snprintf(path_fisico_obj, sizeof(path_fisico_obj), "%s/block%04d.dat", path_physical_dir, idx);

        if (access(path_fisico_obj, F_OK) != 0)
        {
            log_error(storage_log, "Bloque físico indicado por index no existe: %s", path_fisico_obj);
            config_destroy(hash_index);
            free(digest_new);
            config_destroy(metadata);
            return false;
        }

        // reasignar hardlink: unlink logical y link physical -> logical
        if (unlink(path_logical) != 0)
        {
            log_warning(storage_log, "No se pudo unlinkear %s (puede que no exista). errno=%d", path_logical, errno);
            // seguimos intentando linkear de todas formas
        }

        if (link(path_fisico_obj, path_logical) != 0)
        {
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
    // Abrir bitmap
    int fd_bitmap = open(path_bitmap, O_RDWR);
    if (fd_bitmap == -1)
    { /* error */
    }

    // stat para saber tamaño (ya en bytes)
    struct stat sb;
    if (fstat(fd_bitmap, &sb) != 0)
    { /* error */
    }

    size_t tam_bytes = sb.st_size;
    void *map = mmap(NULL, tam_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd_bitmap, 0);
    if (map == MAP_FAILED)
    { /* error */
    }

    // IMPORTANTE: usar el mismo modo LSB_FIRST que en crear_bitmap()
    t_bitarray *bitmap = bitarray_create_with_mode((char *)map, tam_bytes, LSB_FIRST);

    // cantidad de bits reales
    int maxbits = bitarray_get_max_bit(bitmap); // = tam_bytes * 8 (internamente)
    int bloque_libre = -1;

    // buscar desde 1 (reservado 0)
    for (int i = 1; i < maxbits; i++)
    {
        if (!bitarray_test_bit(bitmap, i))
        {
            bitarray_set_bit(bitmap, i);
            bloque_libre = i;
            break;
        }
    }

    if (bloque_libre == -1)
    { /* no hay libres */

                             struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = ERROR;
                            msg_response->request = WRITE;
                            free(  msg_response->text );
                            msg_response->text = strdup("SIN ESPACIO FISICO DISPONIBLE");
                            enviar_struct(msg_response, fd_worker);
                            destruir_struct(msg_response);

    }

    // persistir
    msync(map, tam_bytes, MS_SYNC);

    // limpieza
    bitarray_destroy(bitmap);
    munmap(map, tam_bytes);
    close(fd_bitmap);

    log_info(storage_log, "Se asignó bloque físico libre: %d", bloque_libre);

    // -------------------------
    // 7) Escribir el contenido en el nuevo bloque físico
    // -------------------------
    char path_fisico_nuevo[PATH_MAX];
    snprintf(path_fisico_nuevo, sizeof(path_fisico_nuevo), "%s/block%04d.dat", path_physical_dir, bloque_libre);

    int fd_out = open(path_fisico_nuevo, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd_out == -1)
    {
        log_error(storage_log, "No se pudo crear/escribir %s (errno=%d)", path_fisico_nuevo, errno);
        // Intentamos liberar el bit en caso de error (opcional)
        config_destroy(hash_index);
        free(digest_new);
        config_destroy(metadata);
        return false;
    }

    ssize_t wr = write(fd_out, contenido, BLOCK_SIZE_INT);
    close(fd_out);

    if (wr != BLOCK_SIZE_INT)
    {
        log_warning(storage_log, "Se escribieron %zd bytes en %s (esperado %d)", wr, path_fisico_nuevo, BLOCK_SIZE_INT);
    }

    // -------------------------
    // 8) Reasignar hardlink del logical al nuevo físico
    // -------------------------
    if (unlink(path_logical) != 0)
    {
        log_warning(storage_log, "unlink previo %s falló (errno=%d)", path_logical, errno);
    }

    if (link(path_fisico_nuevo, path_logical) != 0)
    {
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

bool eliminar_tag(char *nombre_file, char *tag, int fd_worker)
{
    log_info(storage_log, "Eliminando Tag %s:%s", nombre_file, tag);
    
    // Lo quitamos ya que validamos y lockeamos antes de empezar a ejecutar DELETE
    // if (!existe_file_tag(nombre_file, tag))
    // {
    //     log_error(storage_log, "No existe File:Tag %s:%s", nombre_file, tag);
    //     return;
    // }

    char path_tag[PATH_MAX];
    snprintf(path_tag, sizeof(path_tag), "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_logical[PATH_MAX];
    snprintf(path_logical, sizeof(path_logical), "%s/logical_blocks", path_tag);

    char path_physical[PATH_MAX];
    snprintf(path_physical, sizeof(path_physical), "%s/physical_blocks", PUNTO_MONTAJE);

    char path_hash_index[PATH_MAX];
    snprintf(path_hash_index, sizeof(path_hash_index), "%s/blocks_hash_index.config", PUNTO_MONTAJE);

    char path_bitmap_file[PATH_MAX];
    snprintf(path_bitmap_file, sizeof(path_bitmap_file), "%s/bitmap.bin", PUNTO_MONTAJE);

    // ---------- abrir & mapear bitmap ----------
    int fd_bitmap = open(path_bitmap_file, O_RDWR);
    if (fd_bitmap == -1)
    {
        log_error(storage_log, "No se pudo abrir bitmap.bin %s (errno=%d)", path_bitmap_file, errno);
        return false;
    }

    struct stat sb;
    if (fstat(fd_bitmap, &sb) != 0)
    {
        log_error(storage_log, "fstat(bitmap) falló (errno=%d)", errno);
        close(fd_bitmap);
        return false;
    }

    size_t tam_bytes = sb.st_size;
    if (tam_bytes == 0)
    {
        log_error(storage_log, "bitmap.bin tiene tamaño 0");
        close(fd_bitmap);
        return false;
    }

    void *map = mmap(NULL, tam_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd_bitmap, 0);
    if (map == MAP_FAILED)
    {
        log_error(storage_log, "mmap del bitmap falló (errno=%d)", errno);
        close(fd_bitmap);
        return false;
    }

    // Usa el mismo modo que creaste el bitmap (LSB_FIRST recomendado)
    t_bitarray *bitmap = bitarray_create_with_mode((char *)map, tam_bytes, LSB_FIRST);

    log_info(storage_log, "Bitmap mmap OK: bytes=%zu bits=%d", tam_bytes, bitarray_get_max_bit(bitmap));

    // ---------- abrir hash index ----------
    t_config *hash_index = config_create(path_hash_index);
    if (!hash_index)
    {
        log_error(storage_log, "No se pudo abrir blocks_hash_index.config en %s", path_hash_index);
        bitarray_destroy(bitmap);
        munmap(map, tam_bytes);
        close(fd_bitmap);
        return false;
    }

    // ---------- recorrer logical_blocks ----------
    DIR *dir = opendir(path_logical);
    if (!dir)
    {
        log_error(storage_log, "No se pudo abrir logical_blocks de %s:%s", nombre_file, tag);
        config_destroy(hash_index);
        bitarray_destroy(bitmap);
        munmap(map, tam_bytes);
        close(fd_bitmap);
        return false;
    }

    bool hash_index_modificado = false;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;

        char path_logical_block[PATH_MAX];
        snprintf(path_logical_block, sizeof(path_logical_block), "%s/%s", path_logical, entry->d_name);

        // 1) leer bloque lógico (contenido) para obtener hash
        FILE *fb = fopen(path_logical_block, "rb");
        if (!fb)
        {
            log_error(storage_log, "No se pudo abrir bloque lógico %s", path_logical_block);
            continue;
        }

        char buffer[BLOCK_SIZE_INT];
        size_t r = fread(buffer, 1, BLOCK_SIZE_INT, fb);
        fclose(fb);
        if (r == 0)
        {
            log_warning(storage_log, "Bloque lógico %s vacío", path_logical_block);
            // intentar unlink igualmente para limpiar
            if (unlink(path_logical_block) == 0)
            {
                log_info(storage_log, "Se unlinkeó bloque lógico vacío %s", path_logical_block);
            }
            continue;
        }

        // 2) calcular hash del contenido
        char *hash = crypto_md5(buffer, BLOCK_SIZE_INT);
        if (!hash)
        {
            log_error(storage_log, "crypto_md5 falló para %s", path_logical_block);
            continue;
        }

        // 3) buscar en blocks_hash_index
        if (!config_has_property(hash_index, hash))
        {
            log_error(storage_log, "Hash %s no registrado en blocks_hash_index (archivo %s)", hash, path_logical_block);
            free(hash);
            // unlink del logical de todas formas, porque estamos eliminando el tag
            if (unlink(path_logical_block) == 0)
            {
                log_info(storage_log, "Se unlinkeó bloque lógico (hash no encontrado) %s", path_logical_block);
            }
            continue;
        }

        char *blockname = config_get_string_value(hash_index, hash); // ej "BLOCK0010"
        if (!blockname)
        {
            log_error(storage_log, "blocks_hash_index devolvió NULL para hash %s", hash);
            free(hash);
            // unlink logical y seguir
            unlink(path_logical_block);
            continue;
        }

        // 4) parsear número de bloque físico
        int bloque_fisico = -1;
        if (sscanf(blockname, "BLOCK%4d", &bloque_fisico) != 1)
        {
            if (sscanf(blockname, "block%4d", &bloque_fisico) != 1)
            {
                const char *p = blockname;
                while (*p && !isdigit((unsigned char)*p))
                    p++;
                if (*p)
                    bloque_fisico = atoi(p);
            }
        }

        if (bloque_fisico < 0)
        {
            log_error(storage_log, "No pude parsear bloque físico desde '%s' (hash=%s)", blockname, hash);
            free(hash);
            unlink(path_logical_block);
            continue;
        }

        log_info(storage_log, "Procesando logical %s -> fisico %d (key=%s)", entry->d_name, bloque_fisico, blockname);

        // nunca tocar el bloque 0
        if (bloque_fisico == 0)
        {
            // unlink del logical (porque estamos eliminando el tag)
            if (unlink(path_logical_block) == 0)
            {
                log_info(storage_log, "Se unlinkeó bloque lógico %s (bloque físico 0 no liberable)", path_logical_block);
            }
            else
            {
                log_warning(storage_log, "No se pudo unlinkear %s (errno=%d)", path_logical_block, errno);
            }
            free(hash);
            continue;
        }

        // 5) unlink del nombre lógico (lo quitamos ya)
        if (unlink(path_logical_block) == 0)
        {
            log_info(storage_log, "unlink OK: %s", path_logical_block);
        }
        else
        {
            log_warning(storage_log, "unlink fallo para %s (errno=%d) — seguiremos para comprobar nlink", path_logical_block, errno);
            // aun asi seguimos para stat del physical
        }

        // 6) stat del archivo físico para ver referencias restantes
        char path_test[PATH_MAX];
        snprintf(path_test, sizeof(path_test), "%s/block%04d.dat", path_physical, bloque_fisico);

        struct stat st;
        if (stat(path_test, &st) != 0)
        {
            log_error(storage_log, "stat fallo para %s (errno=%d)", path_test, errno);
            free(hash);
            continue;
        }

        log_info(storage_log, "Después unlink: stat %s -> inode=%ld nlink=%ld size=%ld",
                 path_test, (long)st.st_ino, (long)st.st_nlink, (long)st.st_size);

        // 7) decidir si liberar: si tras el unlink nlink == 1 -> ningún otro logical apunta -> liberar
        if (st.st_nlink <= 1)
        {
            // limpiar bit en bitmap
            bitarray_clean_bit(bitmap, bloque_fisico);
            log_info(storage_log, "Bloque físico %d liberado en bitmap", bloque_fisico);

            // quitar entrada del hash_index
            // config_remove_property(hash_index, hash);
            // hash_index_modificado = true;

            // // opcional: eliminar archivo físico del disco
            // if (unlink(path_test) == 0) {
            //     log_info(storage_log, "Archivo físico %s eliminado del disco", path_test);
            // } else {
            //     // si no se pudo eliminar, lo dejamos (pero bitmap está liberado)
            //     log_warning(storage_log, "No se pudo eliminar archivo físico %s (errno=%d)", path_test, errno);
            // }
        }
        else
        {
            log_info(storage_log, "Bloque físico %d sigue compartido (nlink=%ld) -> no se libera", bloque_fisico, (long)st.st_nlink);
        }

        free(hash);
    } // end while

    closedir(dir);

    // persistir cambios en blocks_hash_index si hubo modificaciones
    if (hash_index_modificado)
    {
        config_save(hash_index);
        log_info(storage_log, "blocks_hash_index.config actualizado (entradas removidas)");
    }

    // ---------- sincronizar bitmap en disco ----------
    if (msync(map, tam_bytes, MS_SYNC) != 0)
    {
        log_error(storage_log, "msync bitmap falló (errno=%d)", errno);
    }
    else
    {
        log_info(storage_log, "Bitmap msync OK");
    }

    // cleanup mmap
    bitarray_destroy(bitmap);
    munmap(map, tam_bytes);
    close(fd_bitmap);

    // ---------- borrar directorio tag (lo que quede) ----------
    char cmd[PATH_MAX + 32];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", path_tag);
    int sysr = system(cmd);
    if (sysr != 0)
    {
        log_warning(storage_log, "rm -rf %s devolvió %d", path_tag, sysr);
    }

    log_info(storage_log, "Tag %s:%s eliminado correctamente", nombre_file, tag);

    if (fd_worker > 0)
    {
        // char respuesta[128];
        // snprintf(respuesta, sizeof(respuesta), "TAG_ELIMINADO_OK %s:%s", nombre_file, tag);
        // send(fd_worker, respuesta, strlen(respuesta) + 1, 0);

          struct MyStructureMessage *msg_response = crear_mensaje();        
                            msg_response->modulo_name = STORAGE;
                            msg_response->response = OK;
                            msg_response->request = DELETE;
                            free(msg_response->text);
                            msg_response->text = strdup("FILE TAG ELIMINADO CORRECTAMENTE");
                            enviar_struct(msg_response, fd_worker);
                            destruir_struct(msg_response);
    }

    config_destroy(hash_index);
    return true;
}

void copy_tag(char *nombre_file_origen, char *tag_origen, char *nombre_file_destino, char *tag_destino)
{
    // 1) Validación de origen
    if (!existe_file_tag(nombre_file_origen, tag_origen))
    {
        log_error(storage_log,
                  "COPY_TAG: El origen %s:%s no existe. Abortando.", nombre_file_origen, tag_origen);
        return;
    }

    // 2) Si el destino existe -> eliminar
    if (existe_file_tag(nombre_file_destino, tag_destino))
            {
                log_info(storage_log,
                        "COPY_TAG: El destino %s:%s ya existe. Eliminándolo...", nombre_file_destino, tag_destino);
                eliminar_tag(nombre_file_destino, tag_destino, 90);

                        if (existe_file_tag(nombre_file_destino, tag_destino))
                        {
                            log_error(storage_log,
                                    "COPY_TAG: Error al eliminar destino %s:%s",
                                    nombre_file_destino, tag_destino);
                            return;
                        }
            }

    // 3) Crear file:tag destino (estructura vacía)
    create(nombre_file_destino, tag_destino);

    if (!existe_file_tag(nombre_file_destino, tag_destino))
            {
                log_error(storage_log,
                        "COPY_TAG: No se pudo crear el destino %s:%s",
                        nombre_file_destino, tag_destino);
                return;
            }

    // 4) Copiar metadata del origen al destino
    char *path_meta_src = generar_path_metadata(nombre_file_origen, tag_origen);
    char *path_meta_dst = generar_path_metadata(nombre_file_destino, tag_destino);

    t_config *cfg_src = config_create(path_meta_src);
    t_config *cfg_dst = config_create(path_meta_dst);

    // copiar SIZE
    int size = config_get_int_value(cfg_src, "TAMAÑO");
    char* aux = string_itoa(size);
    config_set_value(cfg_dst, "TAMAÑO", aux);
    free(aux);
    // copiar bloques lógicos
    char **bloques = config_get_array_value(cfg_src, "BLOCKS");

    t_list *lista_bloques = list_create();
    for (int i = 0; bloques[i] != NULL; i++)
    {
        list_add(lista_bloques, strdup(bloques[i]));
    }

    // reescribir BLOCKS como array
    char *array_str = generar_array_desde_lista(lista_bloques);
    config_set_value(cfg_dst, "BLOCKS", array_str);

    config_save(cfg_dst);
    config_destroy(cfg_src);
    config_destroy(cfg_dst);
    free(path_meta_src);
    free(path_meta_dst);
    free(array_str);

    // 5) Crear hardlinks de cada logical_block
    log_info(storage_log,
             "COPY_TAG: Creando hardlinks de bloques lógicos...");

    char *dir_log_src = generar_path_logical(nombre_file_origen, tag_origen);
    char *dir_log_dst = generar_path_logical(nombre_file_destino, tag_destino);
    char *dir_phisical = generar_path_phisical();

    log_info(storage_log, "COPY_TAG: Creando carpeta logical_blocks destino si no existe...");
    if (mkdir(dir_log_dst, 0777) != 0 && errno != EEXIST)
            {
                log_error(storage_log,
                        "COPY_TAG: Error creando directorio %s",
                        dir_log_dst);
                // free(dir_log_dst);
                return;
            }

    for (int i = 0; bloques[i] != NULL; i++)
    {

        char src_phisical[PATH_MAX];
        sprintf(src_phisical, "%s/block%04d.dat", dir_phisical, atoi(bloques[i])); // fisico block0000.dat contenido del indece i

        char dst_log[PATH_MAX];
        sprintf(dst_log, "%s/%06d.dat", dir_log_dst, i); // bloque logico indice

        // Crear hardlink
        if (link(src_phisical, dst_log) != 0)
                { // link bloque fisico
                    log_error(storage_log,
                            "COPY_TAG: Error creando hardlink %s -> %s",
                            src_phisical, dst_log);
                }
        else
                {
                    log_info(storage_log,
                            "COPY_TAG: Hardlink creado %s -> %s",
                            src_phisical, dst_log);
                }
    }

    free(dir_log_src);
    free(dir_log_dst);
    free(dir_phisical);
    list_destroy_and_destroy_elements(lista_bloques, free);
    for (int i = 0; bloques[i] != NULL; i++) {
            free(bloques[i]);
        }
        free(bloques);

   
    // 6) Marcar en bitmap los bloques físicos usados: NO CAMBIA NADA
    // Porque los bloques ya estaban marcados y solo se agregó un hardlink.
    // Esto está perfecto.

    // 7) Update final
    update_metadata(nombre_file_destino, tag_destino, -1, "WORK_IN_PROGRESS");
}




void crear_punto_de_montaje()
{
    verificar_dir(PUNTO_MONTAJE);
}

void iniciar_superbloque()
{
    char *superbloque_path = string_new();
    string_append(&superbloque_path, PUNTO_MONTAJE);
    string_append(&superbloque_path, "/superblock.config");

    superbloque = config_create(superbloque_path);

    FS_SIZE = config_get_string_value(superbloque, "FS_SIZE");
    BLOCK_SIZE = config_get_string_value(superbloque, "BLOCK_SIZE");

    int fs_size = atoi(FS_SIZE);
    int block_size = atoi(BLOCK_SIZE);
    BLOCK_SIZE_INT = block_size;
    FS_SIZE_INT = fs_size;

    log_info(storage_log, "Achivo superbloque iniciado");
    log_info(storage_log, "FS_SIZE:%s, BLOCK_SIZE:%s", FS_SIZE, BLOCK_SIZE);
    free(superbloque_path);
}

void eliminar_physical_blocks_anterior()
{

    char *physical_blocks_anterior = string_new();
    string_append(&physical_blocks_anterior, PUNTO_MONTAJE);
    string_append(&physical_blocks_anterior, "/physical_blocks");

    rmdir_recursive(physical_blocks_anterior);

    eliminar_carpeta(physical_blocks_anterior);
    free(physical_blocks_anterior);
}

void eliminar_files_anterior()
{

    char *files_anterior = string_new();
    string_append(&files_anterior, PUNTO_MONTAJE);
    string_append(&files_anterior, "/files");

    rmdir_recursive(files_anterior);

    eliminar_carpeta(files_anterior);
    free(files_anterior);
}

void eliminar_bitmap_anterior()
{
    char *bitmap_anterior = string_new();
    string_append(&bitmap_anterior, PUNTO_MONTAJE);
    string_append(&bitmap_anterior, "/bitmap.bin");

    eliminar_archivo(bitmap_anterior);
    free(bitmap_anterior);
}

void eliminar_blocks_hash_index_anterior()
{
    char *blocks_hash_index_anterior = string_new();
    string_append(&blocks_hash_index_anterior, PUNTO_MONTAJE);
    string_append(&blocks_hash_index_anterior, "/blocks_hash_index.config");

    eliminar_archivo(blocks_hash_index_anterior);
    free(blocks_hash_index_anterior);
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

    // for(v=0;v<tamaño_bit_map; v++){
    // 	log_info(storage_log, "test de bit n:%d", bitarray_test_bit(bitarray, v));

    // }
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

    char *key1 = digest;
    char *valor = strdup("BLOCK0000");

    config_set_value(blocks_hash_index, key1, valor);

    config_save(blocks_hash_index);

    log_info(storage_log, "archivo hash actualizado");

    // char *path_arch_log = string_new();
    // string_append(&path_arch_log, PUNTO_MONTAJE);
    // string_append(&path_arch_log, "/files/initial_file/BASE/");
    // string_append(&path_arch_log, "logical_blocks/000000.dat");

    // FILE *arch_log = fopen(path_arch_log, "wb");

    // size_t buffer = fwrite(contenido, 1, block_size, arch_log); // No se si es con * antes o no, hay que probar
    // log_debug(storage_log, "Escribi esto: %s", contenido);
    // log_debug(storage_log, "Cant bytes: %zu", buffer);
    // fclose(arch_log);

    // free(path_arch_log); 
    free(block_hash_index_path); 
    free(digest); 
    free(valor); 
    // free(key1); 
    free(contenido);

    log_info(storage_log, "archivo log actualizado");
    config_destroy(blocks_hash_index);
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

        free(arch_origen_path);
        free(hard_link_path);
}

                // void crear_bloque_fisico_0000()
                // {
                //     char *path = string_new();
                //     string_append(&path, PUNTO_MONTAJE);
                //     string_append(&path, "/physical_blocks/");
                //     verificar_dir(path);

                //     char *file_path = string_duplicate(path);
                //     string_append(&file_path, "block0000.dat");

                //     FILE *archivo_bloque_0000 = fopen(file_path, "wb");
                //     if (archivo_bloque_0000 == NULL)
                //     {
                //         log_info(storage_log, "Error creando archivo: %s", strerror(errno));
                //     }
                //     else
                //     {
                //         fclose(archivo_bloque_0000);
                //         log_info(storage_log, "archivo fisico bloque 0000 creado", file_path);
                //     }

                //     free(path);
                //     free(file_path);

                // }

  void crear_bloque_fisico_0000(void)
{
    char *path = string_new();
    string_append(&path, PUNTO_MONTAJE);
    string_append(&path, "/physical_blocks/");
    verificar_dir(path);

    char *file_path = string_duplicate(path);
    string_append(&file_path, "block0000.dat");

    FILE *archivo = fopen(file_path, "wb");
    if (!archivo)
    {
        log_error(storage_log,
                  "Error creando archivo %s: %s",
                  file_path, strerror(errno));
        goto cleanup;
    }

    char *buffer = malloc(BLOCK_SIZE_INT);
    if (!buffer)
    {
        log_error(storage_log,
                  "No se pudo alocar buffer para block0000");
        fclose(archivo);
        goto cleanup;
    }

    memset(buffer, '0', BLOCK_SIZE_INT);

    size_t escritos = fwrite(buffer, 1, BLOCK_SIZE_INT, archivo);
    if (escritos != BLOCK_SIZE_INT)
    {
        log_error(storage_log,
                  "Error escribiendo block0000 (%zu/%d bytes)",
                  escritos, BLOCK_SIZE_INT);
    }
    else
    {
        log_info(storage_log,
                 "Bloque fisico block0000.dat creado con %d caracteres '0'",
                 BLOCK_SIZE_INT);
    }

    free(buffer);
    fclose(archivo);

cleanup:
    free(path);
    free(file_path);
}


void crear_initial_file_tag_carp_log_blocks()
{
    char *files_path = string_new();
    string_append(&files_path, PUNTO_MONTAJE);
    string_append(&files_path, "/files/initial_file/BASE/");
    string_append(&files_path, "logical_blocks/");

    verificar_dir(files_path);

    free(files_path);
}

void crear_initial_file_tag_arch_metadata()
{
    char *initial_file_tag_arch_metadata_path = string_new();
    string_append(&initial_file_tag_arch_metadata_path, PUNTO_MONTAJE);
    string_append(&initial_file_tag_arch_metadata_path, "/files/initial_file/BASE/metadata.config");

    FILE *archivo_metadata = fopen(initial_file_tag_arch_metadata_path, "wb");

    t_config *initial_file_tag_arch_metadata = config_create(initial_file_tag_arch_metadata_path);

    free(initial_file_tag_arch_metadata_path);


    char *key1 = strdup("TAMAÑO");
    char *numero_en_string = string_itoa(0);
    char *key2 = strdup("BLOCKS");
    char *bloques =  strdup("[0]");
    char *key3 = strdup("ESTADO");
    char *estado = strdup("COMMITED");

    config_set_value(initial_file_tag_arch_metadata, key1, numero_en_string);
    config_set_value(initial_file_tag_arch_metadata, key2, bloques);
    config_set_value(initial_file_tag_arch_metadata, key3, estado);

    config_save(initial_file_tag_arch_metadata);
    config_destroy(initial_file_tag_arch_metadata);

    log_info(storage_log, "archivo de metadata creado");

    free(key1);free(key2); free(numero_en_string); free(bloques); free(key3); free(estado);

}

void crear_initial_file_tag()
{
    char *files_path = string_new();
    string_append(&files_path, PUNTO_MONTAJE);
    string_append(&files_path, "/files/initial_file/");
    string_append(&files_path, "BASE/");

    verificar_dir(files_path);

    free(files_path);
}
void crear_initial_file()
{
    char *files_path = string_new();
    string_append(&files_path, PUNTO_MONTAJE);
    string_append(&files_path, "/files/");
    string_append(&files_path, "initial_file/");

    verificar_dir(files_path);

    free(files_path);
}

void crear_directorio_files()
{
    char *files_path = string_new();
    string_append(&files_path, PUNTO_MONTAJE);
    string_append(&files_path, "/files/");

    verificar_dir(files_path);

    free(files_path);
}

void crear_directorio_physical_blocks()
{
    char *block_hash_index_path = string_new();
    string_append(&block_hash_index_path, PUNTO_MONTAJE);
    string_append(&block_hash_index_path, "/physical_blocks/");

    verificar_dir(block_hash_index_path);

    free(block_hash_index_path);
}

void crear_blocks_hash_index()
{
    char *block_hash_index_path = string_new();
    string_append(&block_hash_index_path, PUNTO_MONTAJE);
    string_append(&block_hash_index_path, "/blocks_hash_index.config");

    FILE *archivo_bitmap = fopen(block_hash_index_path, "wb");

    blocks_hash_index = config_create(&block_hash_index_path);

    log_info(storage_log, "Nuevo blocks_hash_index creado");

    free(block_hash_index_path);
}

void crear_bitmap()
{
    char *bitmap_path = string_new();
    string_append(&bitmap_path, PUNTO_MONTAJE);
    string_append(&bitmap_path, "/bitmap.bin");

    FILE *archivo_bitmap = fopen(bitmap_path, "a+");
    if (!archivo_bitmap)
    {
        log_error(storage_log, "crear_bitmap: fopen falló %s", bitmap_path);
        return;
    }

    free(bitmap_path);

    int fildes = fileno(archivo_bitmap);

    int fs_size = atoi(FS_SIZE);       // ej 65536
    int block_size = atoi(BLOCK_SIZE); // ej 16

    int cantidad_bloques = fs_size / block_size; // 4096
    int tam_bytes = (cantidad_bloques + 7) / 8;  // ceil(bits/8) -> 512

    // Reservar el archivo con la cantidad de BYTES correcta
    if (ftruncate(fildes, tam_bytes) != 0)
    {
        log_error(storage_log, "crear_bitmap: ftruncate fallo (errno=%d)", errno);
        fclose(archivo_bitmap);
        return;
    }

    void *mappeo = mmap(NULL, tam_bytes, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);
    if (mappeo == MAP_FAILED)
    {
        log_error(storage_log, "crear_bitmap: mmap fallo (errno=%d)", errno);
        fclose(archivo_bitmap);
        return;
    }

    // Inicializar a 0 si el archivo era nuevo
    memset(mappeo, 0, tam_bytes);
    msync(mappeo, tam_bytes, MS_SYNC);

    // Usar el mismo modo en toda la app. Recomiendo LSB_FIRST si lo venías usando.
    bitarray = bitarray_create_with_mode((char *)mappeo, tam_bytes, LSB_FIRST);

    log_info(storage_log, "Nuevo bitmap creado: bloques=%d bytes=%d", cantidad_bloques, tam_bytes);

    // No cerrar antes de desmapear: dejamos que la función que cierre/frees haga munmap/close cuando corresponda,
    // o si querés desmapear ya:
    // bitarray_destroy(bitarray); munmap(mappeo, tam_bytes); fclose(archivo_bitmap);

}