#ifndef STORAGE_H
#define STORAGE_H


#include <utils/utils.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>
#include <commons/bitarray.h>
#include <sys/mman.h>
#include <errno.h>
#include <commons/crypto.h>
#include <commons/config.h>
#include <fcntl.h>
#include <unistd.h>
#include <commons/collections/dictionary.h>
#include <dirent.h>

extern char* PUERTO_ESCUCHA;
extern bool FRESH_START;
extern char* PUNTO_MONTAJE;
extern int RETARDO_OPERACION;
extern int RETARDO_ACCESO_BLOQUE;
extern char* LOG_LEVEL;
extern int BLOCK_SIZE_INT;
extern int FS_SIZE_INT;
extern int cant_workers;

extern t_log* storage_log ;
extern int fd_server;
extern char* archivo_config;

extern t_bitarray *bitarray;
extern char* bit_map_path_global;
extern t_config *blocks_hash_index;

typedef struct {
    pthread_mutex_t mutex;
} filetag_mutex_t;

extern t_dictionary* mutex_dict;
extern pthread_mutex_t mutex_dict_lock;


extern pthread_mutex_t mutex_bitmap;

extern pthread_mutex_t mutex_tabla_hash;

extern t_config *storage_config ;
 extern t_config *network_config ;

void crear_punto_de_montaje();

void eliminar_physical_blocks_anterior();

void iniciar_config();

void iniciar_superbloque();

void inicializar_fz_nuevo();

void eliminar_bitmap_anterior();

void eliminar_blocks_hash_index_anterior();

void eliminar_physical_blocks_anterior();

void eliminar_files_anterior();

void eliminar_archivo(char* path);

void eliminar_carpeta(char* path);

void crear_bitmap();

void crear_blocks_hash_index();

void crear_directorio_physical_blocks();

void crear_directorio_files();

void crear_initial_file();

void crear_initial_file_tag();

void crear_initial_file_tag_arch_metadata();

void crear_initial_file_tag_carp_log_blocks();

void crear_initial_file_tag_bloque_log();

void crear_bloque_fisico_0000();

void create(char* file, char* tag);

void* atender_peticiones(void* fd_cliente_conectado);
//void inicializar_file_system();

//void crear_punto_de_montaje();
//void crear_files_path();
void verificar_dir(char* path);

bool existe_dir(const char* path);
void* hilo_server();

void iniciar_fz_existente();

void inicializar_bitmap();

void inicializar_blocks_hash_index();

void rmdir_recursive(const char *path);

void op_truncate(char* nombre_file, char* tag, int tamanio);

bool existe_file_tag(char* nombre_archivo, char* tag);

int detectar_bloque_fisico(const char* path_physical_base, struct stat* st_logical) ;

void update_metadata(char* nombre_file, char* tag, int tamanio, char* estado) ;

bool enviar_bloque_logico_worker(char* nombre_file, char* tag, int bloque_logico, int fd_worker);

bool guardar_contenido_del_bloque( char* nombre_file, char* tag,char* contenido,  int bloque_logico, int fd_worker);

bool eliminar_tag(char* nombre_file, char* tag, int fd_worker);

void dump_bitmap() ;

void copy_tag(char* nombre_file_origen, char* tag_origen, char* nombre_file_destino, char* tag_destino);

void retardo_operacion();

void retardo_acceso_bloque();

char* generar_array_desde_lista(t_list* lista);

char* generar_path_logical(char* nombre_file, char* tag) ;

 char* generar_path_metadata(char* nombre_file, char* tag);

 char* generar_path_phisical();

 void mutex_manager_init(void);

 void mutex_manager_destroy(void);

    // static char* make_filetag_key(const char* file, const char* tag); no llevan declaracion externa

    // static filetag_mutex_t* _get_or_create_mutex_entry(const char* file, const char* tag);


 int lock_file_tag(const char* file, const char* tag);

 int unlock_file_tag(const char* file, const char* tag);


 int remove_file_tag_mutex(const char* file, const char* tag);

 bool is_commited(char* nombre_file , char* tag);

 int tamanio_tag(char* file, char* tag);

 void manejar_senal_terminacion(int signal_num) ;
 void limpiar_todos_recursos();
 void destroy_filetag_mutex_dict(void);
 void destroy_filetag_mutex(void* value);
#endif