#include "storage.h"


// aqui dejamos funciones AUX para mejor vizualizacion.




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


 void retardo_operacion(){
     usleep(RETARDO_OPERACION * 1000);

 }

 void retardo_acceso_bloque(){
     usleep(RETARDO_ACCESO_BLOQUE * 1000);
 }



 char* generar_path_metadata(char* nombre_file, char* tag) {
    char* path = malloc(PATH_MAX);

    sprintf(path,
        "%s/files/%s/%s/metadata.config",
        PUNTO_MONTAJE,   // tu variable global del punto de montaje
        nombre_file,
        tag
    );

    return path;
}


char* generar_path_logical(char* nombre_file, char* tag) {
    char* path = malloc(PATH_MAX);

    sprintf(path,
        "%s/files/%s/%s/logical_blocks",
        PUNTO_MONTAJE,
        nombre_file,
        tag
    );

    return path;
}


char* generar_path_phisical() {
    char* path = malloc(PATH_MAX);

    sprintf(path,
        "%s/physical_blocks",
        PUNTO_MONTAJE);

    return path;
}


char* generar_array_desde_lista(t_list* lista) {
    char* buffer = malloc(4096);
    buffer[0] = '\0';

    strcat(buffer, "[");

    for (int i = 0; i < list_size(lista); i++) {
        char* elem = list_get(lista, i);
        strcat(buffer, elem);

        if (i < list_size(lista) - 1)
            strcat(buffer, ",");
    }

    strcat(buffer, "]");

    return buffer;  // debe liberarlo el caller
}



void dump_bitmap() {
    //int cant_bits = bitarray_get_max_bit(bitarray);

    int cant_bits = 40;

    log_info(storage_log, "--- BITMAP (bit por bit) ---");

    for (int i = 0; i < cant_bits; i++) {
        int v = bitarray_test_bit(bitarray, i);
        log_info(storage_log, "BLOCK %-4d : %d", i, v);
    }

    log_info(storage_log, "----------------------------");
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

// Inicializar el manager (llamar al arrancar el servidor)
void mutex_manager_init(void) {
    mutex_dict = dictionary_create();
    if (pthread_mutex_init(&mutex_dict_lock, NULL) != 0) {
        log_error(storage_log, "mutex_manager_init: pthread_mutex_init fallo");
        // manejar error si querés abortar
    }
    log_info(storage_log, "mutex_manager_init: inicializado");
}



void mutex_manager_destroy(void) {
    if (!mutex_dict) return;

    pthread_mutex_lock(&mutex_dict_lock);

    void _free_value(void* v) {
        if (!v) return;
        filetag_mutex_t* fm = (filetag_mutex_t*) v;
        pthread_mutex_destroy(&fm->mutex);
        free(fm);
    }

    dictionary_destroy_and_destroy_elements(mutex_dict, _free_value);
    mutex_dict = NULL;

    pthread_mutex_unlock(&mutex_dict_lock);
    pthread_mutex_destroy(&mutex_dict_lock);

    log_info(storage_log, "mutex_manager_destroy: destruido");
}



// Construye la key "FILE|TAG"
static char* make_filetag_key(const char* file, const char* tag) {
    // devuelve char* heap, caller debe free si no la pone en dictionary
    char* k = string_from_format("%s|%s", file, tag);
    return k;
}


// Obtener o crear el mutex para file:tag
// Retorna pointer a filetag_mutex_t (NO duplicarlo). NO bloquearlo aquí.
static filetag_mutex_t* _get_or_create_mutex_entry(const char* file, const char* tag) {
    char* key = make_filetag_key(file, tag);

    pthread_mutex_lock(&mutex_dict_lock);

    if (dictionary_has_key(mutex_dict, key)) {
        filetag_mutex_t* existing = dictionary_get(mutex_dict, key);
        // dictionary almacena la key que pusimos; como vamos a reutilizar la key creada,
        // no la insertamos y la liberamos aquí
        free(key);
        pthread_mutex_unlock(&mutex_dict_lock);
        return existing;
    }

    // crear nueva entry
    filetag_mutex_t* entry = malloc(sizeof(filetag_mutex_t));
    if (!entry) {
        log_error(storage_log, "get_or_create_mutex: malloc fallo");
        free(key);
        pthread_mutex_unlock(&mutex_dict_lock);
        return NULL;
    }

    if (pthread_mutex_init(&entry->mutex, NULL) != 0) {
        log_error(storage_log, "get_or_create_mutex: pthread_mutex_init fallo");
        free(entry);
        free(key);
        pthread_mutex_unlock(&mutex_dict_lock);
        return NULL;
    }

    // insertar en dictionary: la key la dejamos (no la liberamos), dictionary no copia la string
    dictionary_put(mutex_dict, key, entry);
    free(key);
    pthread_mutex_unlock(&mutex_dict_lock);
    log_info(storage_log, "get_or_create_mutex: creado mutex para %s", key);
    return entry;
}



int lock_file_tag(const char* file, const char* tag) {
    filetag_mutex_t* entry = _get_or_create_mutex_entry(file, tag);
    if (!entry) return -1;
    if (pthread_mutex_lock(&entry->mutex) != 0) {
        log_error(storage_log, "lock_file_tag: pthread_mutex_lock fallo para %s|%s", file, tag);
        return -1;
    }
    // opcional: log_info(storage_log, "lock_file_tag: locked %s|%s", file, tag);
    return 0;
}


// desbloquea el mutex asociado a file:tag.
// Devuelve 0 ok, -1 error.
int unlock_file_tag(const char* file, const char* tag) {
    // asumimos la entry existe (si no existe, no hay nada que desbloquear)
    char* key = make_filetag_key(file, tag);
    pthread_mutex_lock(&mutex_dict_lock);
    if (!dictionary_has_key(mutex_dict, key)) {
        free(key);
        pthread_mutex_unlock(&mutex_dict_lock);
        log_warning(storage_log, "unlock_file_tag: no existe mutex para %s|%s", file, tag);
        return -1;
    }
    filetag_mutex_t* entry = dictionary_get(mutex_dict, key);
    pthread_mutex_unlock(&mutex_dict_lock);
    free(key);

    if (pthread_mutex_unlock(&entry->mutex) != 0) {
        log_error(storage_log, "unlock_file_tag: pthread_mutex_unlock fallo para %s|%s", file, tag);
        return -1;
    }
    // opcional: log_info(storage_log, "unlock_file_tag: unlocked %s|%s", file, tag);
    return 0;
}



// Remover la entrada (cuando borrás definitivamente el tag).
// Devuelve 0 ok, -1 si no existía.
int remove_file_tag_mutex(const char* file, const char* tag) {
    char* key = make_filetag_key(file, tag);

    pthread_mutex_lock(&mutex_dict_lock);

    if (!dictionary_has_key(mutex_dict, key)) {
        pthread_mutex_unlock(&mutex_dict_lock);
        free(key);
        log_warning(storage_log, "remove_file_tag_mutex: no existía %s|%s", file, tag);
        return -1;
    }

    filetag_mutex_t* entry = dictionary_remove(mutex_dict, key);
    // dictionary_remove devuelve el value y deja que liberes la key si querés. Como guardamos la key original,
    // debemos free(key) también.
    free(key);

    pthread_mutex_unlock(&mutex_dict_lock);

    // destruir el mutex y liberar memoria
    pthread_mutex_destroy(&entry->mutex);
    free(entry);

    log_info(storage_log, "remove_file_tag_mutex: removido mutex para %s:%s", file, tag);
    return 0;
}

bool is_commited(char* nombre_file , char* tag){


      // -------------------------------
    // 1) Paths
    // -------------------------------
    char path_tag[PATH_MAX];
    sprintf(path_tag, "%s/files/%s/%s", PUNTO_MONTAJE, nombre_file, tag);

    char path_metadata[PATH_MAX];
    sprintf(path_metadata, "%s/metadata.config", path_tag);


     t_config *metadata = config_create(path_metadata);
      if (!metadata)
    {
        log_info(storage_log, "No se pudo abrir metadata.config en %s", path_metadata);
        config_destroy(metadata);
         return false;
    }

    char* estado_aux = config_get_string_value(metadata,"ESTADO");

    if (strcmp(estado_aux, "COMMITED") == 0)
    {
        config_destroy(metadata);
         return true;
    } else {
         config_destroy(metadata);
         return false;
    }
    

  
}




int tamanio_tag(char* file, char* tag)
{
    int cantidad = 0;

    // Obtener path al metadata
    char* path_meta = generar_path_metadata(file, tag);
    t_config* cfg = config_create(path_meta);

    if (cfg == NULL) {
        log_error(storage_log, "tamanio_tag: No se pudo abrir metadata %s:%s", file, tag);
        free(path_meta);
        return -1;
    }

    // Obtener array de bloques
    char** bloques = config_get_array_value(cfg, "BLOCKS");

    if (bloques == NULL) {
        log_error(storage_log, "tamanio_tag: Metadata sin campo BLOCKS en %s:%s", file, tag);
        config_destroy(cfg);
        free(path_meta);
        return -1;
    }

    // Contar elementos del array
    for (int i = 0; bloques[i] != NULL; i++) {
        cantidad++;
    }

    // Limpieza
    config_destroy(cfg);
    free(path_meta);
    string_array_destroy(bloques);
    return cantidad;
}



void destroy_filetag_mutex(void* value) {
    filetag_mutex_t* entry = (filetag_mutex_t*) value;
    pthread_mutex_destroy(&entry->mutex);
    free(entry);
}



void destroy_filetag_mutex_dict(void) {
    pthread_mutex_lock(&mutex_dict_lock);

    dictionary_destroy_and_destroy_elements(
        mutex_dict,
        destroy_filetag_mutex
    );

    pthread_mutex_unlock(&mutex_dict_lock);

    pthread_mutex_destroy(&mutex_dict_lock);
}




void limpiar_todos_recursos() {

    // 2. Destruir configuraciones
    if (storage_config) {
        config_destroy(storage_config);
        storage_config = NULL;
    }
    if (network_config) {
        config_destroy(network_config);
        network_config = NULL;
    }

    
    // 5. Destruir semáforos y mutex
 
    pthread_mutex_destroy(&mutex_bitmap);
    pthread_mutex_destroy(&mutex_tabla_hash);

    destroy_filetag_mutex_dict();
    
    // 6. Liberar logger si existe
    if (storage_log) {
        log_destroy(storage_log);
        storage_log = NULL;
    }
    
    printf("\n✅ Recursos liberados correctamente\n");
}


void manejar_senal_terminacion(int signal_num) {
    printf("\n🔴 Señal %d recibida. Finalizando limpiamente...\n", signal_num);
    
    // Si usas logging:
    if (storage_log) {
        log_info(storage_log, "Se recibió señal %d. Liberando recursos...", signal_num);
    }
    
    limpiar_todos_recursos();
    exit(0);
}