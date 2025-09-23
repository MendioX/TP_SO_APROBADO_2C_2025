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

    t_config *worker_config = config_create(string_from_format("configs/%s.cfg", modulo_config));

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
    
    }
    
}


void queryControl(char* path,int pc){  //Paso el archivo de las query y el pc para buscar la instruccion
    
    //recibimos el pc para elegir el archivo query

    char* nuevoPath=NULL;

    int cod_op= recibir_operacion(fd_master);
    
    switch (cod_op)
    {
    case MENSAJE:
        printf("Mensaje");
        break;
    case PAQUETE:
        struct MyStructureMessage* recibido = recibir_struct(fd_master);

        log_info(worker_log,"PC RECIBIDO: %d", recibido->pc);        
    default:
        break;
    }
    
    sprintf(nuevoPath, path,"/%d",pc);

    FILE* f = fopen(nuevoPath, "r");  // Abrimos el archivo con el path nuevo 
    if (f == NULL) {
        perror("Error al abrir el archivo");
        
        //return 1;
    }

    char buffer[256];


    //Parseamos el archivo para interpretar las instrucciones de la query
    while (fgets(buffer, sizeof(buffer), f)) {
        // Eliminar salto de línea final
        buffer[strcspn(buffer, "\n")] = 0;

        // Tokenizar
        char *cmd = strtok(buffer, " "); // primer palabra
        if (!cmd) continue; // línea vacía

        if (strcmp(cmd, "CREATE") == 0) {
            char *arg = strtok(NULL, " ");
            printf("[CREATE] -> %s\n", arg);
        }
        else if (strcmp(cmd, "TRUNCATE") == 0) {
            char *arg1 = strtok(NULL, " ");
            char *arg2 = strtok(NULL, " ");
            printf("[TRUNCATE] -> %s %s\n", arg1, arg2);
        }
        else if (strcmp(cmd, "WRITE") == 0) {
            char *arg1 = strtok(NULL, " ");
            char *arg2 = strtok(NULL, " ");
            char *arg3 = strtok(NULL, " ");
            printf("[WRITE] -> %s %s %s\n", arg1, arg2, arg3);
        }
        else if (strcmp(cmd, "FLUSH") == 0) {
            char *arg = strtok(NULL, " ");
            printf("[FLUSH] -> %s\n", arg);
        }
        else if (strcmp(cmd, "COMMIT") == 0) {
            char *arg = strtok(NULL, " ");
            printf("[COMMIT] -> %s\n", arg);
        }
        else if (strcmp(cmd, "READ") == 0) {
            char *arg1 = strtok(NULL, " ");
            char *arg2 = strtok(NULL, " ");
            char *arg3 = strtok(NULL, " ");
            printf("[READ] -> %s %s %s\n", arg1, arg2, arg3);
        }
        else if (strcmp(cmd, "TAG") == 0) {
            char *arg1 = strtok(NULL, " ");
            char *arg2 = strtok(NULL, " ");
            printf("[TAG] -> %s %s\n", arg1, arg2);
        }
        else if (strcmp(cmd, "DELETE") == 0) {
            char *arg = strtok(NULL, " ");
            printf("[DELETE] -> %s\n", arg);
        }
        else if (strcmp(cmd, "END") == 0) {
            printf("[END]\n");
            break; // terminamos
        }
        else {
            printf("Comando desconocido: %s\n", cmd);
        }
    }

    fclose(f);





}