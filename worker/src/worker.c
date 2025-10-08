#include "worker.h"

char *IP_MASTER = NULL;
char *PUERTO_MASTER = NULL;
char *IP_STORAGE = NULL;
char *PUERTO_STORAGE = NULL;
int TAM_MEMORIA = 0;
int RETARDO_MEMORIA = 0;
char *ALGORITMO_REEMPLAZO = NULL;
char *PATH_SCRIPTS = NULL;
char *LOG_LEVEL = NULL;



void iniciar_config()
{

    char* pathNuevo = string_from_format("../configs/%s.cfg", modulo_config);

    printf("%s", pathNuevo);

    t_config *worker_config = config_create(pathNuevo);
    
    if (worker_config == NULL)
    {
        perror("Error al cargar el config");
        exit(EXIT_FAILURE);
    }

    IP_MASTER = config_get_string_value(worker_config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(worker_config, "PUERTO_MASTER");
    IP_STORAGE = config_get_string_value(worker_config, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(worker_config, "PUERTO_STORAGE");
    TAM_MEMORIA = config_get_int_value(worker_config, "TAM_MEMORIA");
    RETARDO_MEMORIA = config_get_int_value(worker_config, "RETARDO_MEMORIA");
    ALGORITMO_REEMPLAZO = config_get_string_value(worker_config, "ALGORITMO_REEMPLAZO");
    PATH_SCRIPTS = config_get_string_value(worker_config, "PATH_SCRIPTS");
    LOG_LEVEL = config_get_string_value(worker_config, "LOG_LEVEL");
}

void *worker_main() {

    log_info(worker_log ,"En el MAIN del WORKER - CONFIG OK");



    while (true)
    {
        queryControl(PATH_SCRIPTS);

        sleep(5);
    
    }
    
}


void queryControl(char* path) {
    
     //int cod_op= recibir_operacion(fd_master);
    /*
    switch (cod_op)
    {
    case MENSAJE:
        printf("Mensaje");
        break;
    case PAQUETE:
        struct MyStructureMessage* recibido = recibir_struct(fd_master);

        int pc= recibido->pc;

        log_info(worker_log,"PC RECIBIDO: %d", recibido->pc);      
  
    default:
        break;
    }
    */
    
    
    int pc = 1;
    char* pcString = string_itoa(pc);
    char* nuevoPath = string_duplicate(path);
    

    string_append(&nuevoPath, "/");
    string_append(&nuevoPath, pcString);
    string_append(&nuevoPath, ".txt");
    
    FILE* f = fopen(nuevoPath, "r");
    printf("%s\n", nuevoPath);
    
    if (f == NULL) {
        perror("Error al abrir el archivo");
        free(nuevoPath);
        free(pcString);
        return;
    }
    
    printf("Archivo abierto exitosamente!\n");
    fflush(stdout);
    
    char buffer[256];
    
    while (fgets(buffer, sizeof(buffer), f)) {
        buffer[strcspn(buffer, "\n")] = 0;
        
        char *cmd = strtok(buffer, " ");
        if (!cmd) continue;
        
        if (strcmp(cmd, "CREATE") == 0) {
            char *arg = strtok(NULL, ":");
            if (arg) {
                strtok(arg, ":");
                char* tag = strtok(NULL, ":");
                
                
                
                if (tag) {
                    printf("CREATE tag: %s\n", tag);
                }
            }
        }
        else if (strcmp(cmd, "TRUNCATE") == 0) {
            char *tabla_completa = strtok(NULL, " ");
            char *tam = strtok(NULL, " ");
            
            if (tabla_completa && tam) {
                char *tabla_copia = string_duplicate(tabla_completa);
                char *primera_parte = strtok(tabla_copia, ":");
                char *tag = strtok(NULL, ":");
                
                if (tag) {
                    int tamanio = atoi(tam);
                    printf("TRUNCATE tag: %s, tamaño: %d\n", tag, tamanio);
                }
                
                free(tabla_copia);
            }
        }  
        else if (strcmp(cmd, "WRITE") == 0) {
            char *tabla = strtok(NULL, " ");
            char *direccion = strtok(NULL, " ");
            char *contenido = strtok(NULL, " ");
            
            if (tabla && direccion && contenido) {
                char *tabla_copia = string_duplicate(tabla);
                char *primera = strtok(tabla_copia, ":");
                char *tag = strtok(NULL, ":");
                
                if (tag) {
                    int dir = atoi(direccion);
                    printf("WRITE tag: %s, dir: %d, contenido: %s\n", tag, dir, contenido);
                }
                
                free(tabla_copia);
            }
        }
        else if (strcmp(cmd, "FLUSH") == 0) {
            char *arg = strtok(NULL, ":");
            if (arg) {
                strtok(arg, ":");
                char* tag = strtok(NULL, ":");
                if (tag) {
                    printf("FLUSH tag: %s\n", tag);
                }
            }
        }
        else if (strcmp(cmd, "COMMIT") == 0) {
            char *arg = strtok(NULL, ":");
            if (arg) {
                strtok(arg, ":");
                char* tag = strtok(NULL, ":");
                if (tag) {
                    printf("COMMIT tag: %s\n", tag);
                }
            }
        }
        else if (strcmp(cmd, "READ") == 0) {
            char *tabla = strtok(NULL, " ");
            char *direccion = strtok(NULL, " ");
            char *bytes = strtok(NULL, " ");
            
            if (tabla && direccion && bytes) {
                char *tabla_copia = string_duplicate(tabla);
                char *primera = strtok(tabla_copia, ":");
                char *tag = strtok(NULL, ":");
                
                if (tag) {
                    int dir = atoi(direccion);
                    int nbytes = atoi(bytes);
                    printf("READ tag: %s, dir: %d, bytes: %d\n", tag, dir, nbytes);
                }
                
                free(tabla_copia);
            }
        }
        else if (strcmp(cmd, "TAG") == 0) {
            char *origen = strtok(NULL, " ");
            char *destino = strtok(NULL, " ");
            
            if (origen && destino) {
                char *origen_copia = string_duplicate(origen);
                char *destino_copia = string_duplicate(destino);
                
                strtok(origen_copia, ":");
                char *tag_origen = strtok(NULL, ":");
                
                strtok(destino_copia, ":");
                char *tag_destino = strtok(NULL, ":");
                
                if (tag_origen && tag_destino) {
                    printf("TAG origen: %s, destino: %s\n", tag_origen, tag_destino);
                }
                
                free(origen_copia);
                free(destino_copia);
            }
        }
        else if (strcmp(cmd, "DELETE") == 0) {
            char *tabla = strtok(NULL, " ");
            
            if (tabla) {
                char *tabla_copia = string_duplicate(tabla);
                char *primera = strtok(tabla_copia, ":");
                char *tag = strtok(NULL, ":");
                
                if (tag) {
                    printf("DELETE tag: %s\n", tag);
                }
                
                free(tabla_copia);
            }
        }
        else if (strcmp(cmd, "END") == 0) {
            printf("[END]\n");
            break;
        }
        else {
            printf("Comando desconocido: %s\n", cmd);
        }
    }
    
    fclose(f);
    free(nuevoPath);
    free(pcString);
}