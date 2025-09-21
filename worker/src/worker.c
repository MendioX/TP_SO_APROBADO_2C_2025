#include "worker.h"

char *IP_MASTER = NULL;
char *PUERTO_MASTER = NULL;
char *IP_STORAGE = NULL;
char *PUERTO_STORAGE = NULL;
int TAM_MEMORIA = NULL;
int RETARDO_MEMORIA = NULL;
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

void *worker_main(void *arg) { //Como parámetro el pthread_create le va a mandar como arg un void* (que va a ser el path de la query)

    log_info(worker_log ,"En el MAIN del WORKER - CONFIG OK");

    while (true)
    {
        /*En este punto lo unico que hicimos fue avisarle a master que se conectó un worker.
        Este worker_main será el encargado de ejecutar todas las instrucciones de la query que se le asignó.
        El void* arg recibido es el nombre de la query. */

        //Convertimos el void* a char*
        char *nombreQuery = (char*) arg; //Nombre del Query a ejecutar

        //Ahora armamos el path completo para poder abrir el archivo usando las funciones de las commons
        //Creo uno vacío, agrego el path de las config, un /, y el nombre => /utnso/queries/nombre.f
        char* pathQuery = string_new();
        string_append (&pathQuery, PATH_SCRIPTS);
        string_append (&pathQuery, "/");
        string_append (&pathQuery, nombreQuery); 

        FILE *archivoQuery = fopen(pathQuery,"r");

        if (archivoQuery == NULL){

            printf("NO SE ENCONTRÓ EL ARCHIVO");
            return; //termina el hilo

        } 

        //Se encontró el archivo, comienzo a leerlo y hacer un switch según las funciones a ejecutar
        //Para leerlo definí una "INSTRUCCION" (tipo enum) para meter en el switch, está definida en el utils.h

        switch (leerInstruccion(archivoQuery)){
            case CREATE:{
                /* code */
                break;
            }

            case TRUNCATE:{
                /* code */
                break;
            }

            case WRITE:{
                /* code */
                break;
            }

            case READ:{
                /* code */
                break;
            }

            case TAG:{
                /* code */
                break;
            }

            case COMMIT:{
                /* code */
                break;
            }

            case FLUSH:{
                /* code */
                break;
            }

            case DELETE:{
                /* code */
                break;
            }

            case END:{
                /* code */
                break;
            }

            default:{
                printf("NO SE ENCONTRÓ LA INSTRUCCIÓN");
                break;
            }
        }

        fclose(archivoQuery); //este no se si iria aca o afuera del while
    }

}
    
INSTRUCCION leerInstruccion(FILE *archivoQuery){ //Lee la instruccion del archivo (primera palabra de la linea)
    char* instrucc = string_new();
    char leido;
    while (fread(&leido, sizeof(char), 1, archivoQuery) == 1){ //Lee letrita por letrita
        if(leido == ' ') break;
        else {
            char aux[2]={leido, '\0'};
            string_append(instrucc, aux); //append no acepta un caracter asi que tengo que crear un vector
        }
    }

    char* instrucc = ;
    //Usando las func de las commons comparo si lo leido es = a una instruccion de query
    if (string_equals_ignore_case(instrucc, "CREATE")) return CREATE;
    if (string_equals_ignore_case(instrucc, "TRUNCATE")) return TRUNCATE;
    if (string_equals_ignore_case(instrucc, "WRITE")) return WRITE;
    if (string_equals_ignore_case(instrucc, "READ")) return READ;
    if (string_equals_ignore_case(instrucc, "TAG")) return TAG;
    if (string_equals_ignore_case(instrucc, "COMMIT")) return COMMIT;
    if (string_equals_ignore_case(instrucc, "FLUSH")) return FLUSH;
    if (string_equals_ignore_case(instrucc, "DELETE")) return DELETE;
    if (string_equals_ignore_case(instrucc, "END")) return END;
    
    //Si no retornó antes es porque leyó mal
    printf("ERROR EN LA LECTURA");
    return -1;
}

/*Esto solo lee una instrucción, habria que meter todo dentro de un while != feof para que esto se ejecute hasta que termine
el archivo Query*/