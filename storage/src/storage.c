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