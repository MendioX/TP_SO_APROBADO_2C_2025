#include "worker.h"

char *IP_MASTER = NULL;
char *PUERTO_MASTER = NULL;
char *IP_STORAGE = NULL;
char *PUERTO_STORAGE = NULL;
int TAM_MEMORIA ;
int RETARDO_MEMORIA ;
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
        /* code */


        int cod_op= recibir_operacion(fd_master);

        switch (cod_op)
        {
        case MENSAJE:
            printf("Mensaje");
            break;
        case PAQUETE:
            struct MyStructureMessage* recibido = recibir_struct(fd_master);

            // int pc= recibido->pc;

            if (recibido->modulo_name == MASTER)
            {
                /* code */
                log_info(worker_log,"PC RECIBIDO: %s", recibido->query_name);   
                queryControl(recibido->query_name); 

            }
        
            




        default:
            break;
        }

    
    }
    

}

void ejecutarCREATE(){
    /* code */
}

void ejecutarTRUNCATE(){
    /* code */
}

void ejecutarWRITE(){


    //solamente debe mandar mensaje si no alcanzaron las paginas
    /*
    if(pDisponibles < nbytes){
        int tamanio = nbytes - disponibles;
        msg->INFOWorkerStorage.tamanio = tamanio
        enviar_struct(msg, fd_storage);

        //Ahora debe esperar a que le llegue esa memoria de storage

        recibir_operacion(fd_storage)
    }
    */
}

void ejecutarREAD(){
    /* code */

    /*
    //mandarle mensaje al worker si no alcanzaron las paginas:

    if(pDisponibles < nbytes){
        int tamanio = nbytes - disponibles;
        msg->INFOWorkerStorage.tamanio = tamanio
        enviar_struct(msg, fd_storage);

        //Ahora debe esperar a que le llegue esa memoria de storage

        recibir_operacion(fd_storage)
    }
    */

    //esta instrucción le envía info a master y a storage. Falta el storage
}

void ejecutarTAG(){
    /* code */
}

void ejecutarCOMMIT(){
    /* code */
}

void ejecutarFLUSH()
{
    /* code */

    //infoArchivo->modificado = false; //Ya se hizo el flush, a menos que vuelva a modificarse estará en false
}

void ejecutarDELETE(){
    /* code */
}

void ejecutarEND(){
    //Termina el archivoQuery, hay que hacer flush de todo lo que tenga modificado = true
    
    ejecutarFLUSH();

    /* code */
}



struct MyStructureMessage* leerInstruccion(char* buffer){ //En realidad lee todos los datos no solo la instruccion
    buffer[strcspn(buffer, "\n")] = 0; // saca el salto de línea

    //Usamos las commons para separar las instrucciones y los datos de archivoQuery
    char** tokens = string_split(buffer, " ");
    if (!tokens[0]) { string_array_destroy(tokens); return NULL; }

    struct MyStructureMessage* msg = crear_mensaje();

    //Entonces ahora dependiendo de cuantos espacios haya me quedó un array de cantEspacios+2 lugares

    // Leemos la instruccion para meter al switch
    if(string_equals_ignore_case(tokens[0], "CREATE")) msg->INFOWorkerStorage.instruccion = CREATE;
    else if(string_equals_ignore_case(tokens[0], "TRUNCATE")) msg->INFOWorkerStorage.instruccion = TRUNCATE;
    else if(string_equals_ignore_case(tokens[0], "WRITE")) msg->INFOWorkerStorage.instruccion = WRITE;
    else if(string_equals_ignore_case(tokens[0], "READ")) msg->INFOWorkerStorage.instruccion = READ;
    else if(string_equals_ignore_case(tokens[0], "TAG")) msg->INFOWorkerStorage.instruccion = TAG;
    else if(string_equals_ignore_case(tokens[0], "COMMIT")) msg->INFOWorkerStorage.instruccion = COMMIT;
    else if(string_equals_ignore_case(tokens[0], "FLUSH")) msg->INFOWorkerStorage.instruccion = FLUSH;
    else if(string_equals_ignore_case(tokens[0], "DELETE")) msg->INFOWorkerStorage.instruccion = DELETE;
    else if(string_equals_ignore_case(tokens[0], "END")) msg->INFOWorkerStorage.instruccion = END;
    else {
        printf("Instrucción desconocida: %s\n", tokens[0]);
        string_array_destroy(tokens); return NULL;
    }

    if(msg->INFOWorkerStorage.instruccion == END){ //Si es end y no termina ahí va a empezar a hacer split de arrays que no hay y tira segfault
        string_array_destroy(tokens);
        return msg;
    } 

    // Se hace otro array con stringsplit para separar file de tag
    char** filetag = string_split(tokens[1], ":");
    msg->query_name = string_duplicate(filetag[0]); //Duplico por las dudas, para no mezclar los punteros del struct con las commons q capaz trae problemas cuando libero el array
    msg->INFOWorkerStorage.tag = string_duplicate(filetag[1]);
    string_array_destroy(filetag);
    

    //Los parámetros extra que no son file:tag, quedaron sin leer.
    if (msg->INFOWorkerStorage.instruccion == TRUNCATE && tokens[2]) msg->INFOWorkerStorage.tamanio = atoi(tokens[2]);

    if (msg->INFOWorkerStorage.instruccion == WRITE && tokens[2] && tokens[3]){
        msg->INFOWorkerStorage.direccion = atoi(tokens[2]);
        msg->INFOWorkerStorage.contenido = string_duplicate(tokens[3]);
    }

    if (msg->INFOWorkerStorage.instruccion == READ && tokens[2] && tokens[3]) {
        msg->INFOWorkerStorage.direccion = atoi(tokens[2]);
        msg->INFOWorkerStorage.tamanio = atoi(tokens[3]);
    }

    if (msg->INFOWorkerStorage.instruccion == TAG && tokens[2]) {
        char** filetag_dest = string_split(tokens[2], ":");
        msg->text = string_duplicate(filetag_dest[0]);
        msg->INFOWorkerStorage.tagdestino  = string_duplicate(filetag_dest[1]);
        string_array_destroy(filetag_dest);
    }

    string_array_destroy(tokens);

    return msg;
}

void queryControl(char* nombreQuery){ 

    
    /*NO LO PUDE HACER FUNCIONAR CON ESTO
    int pc = 1; 
    char* pcString = string_itoa(pc);
    char* nuevoPath = string_duplicate(path);
    // path + ruta
    string_append(&nuevoPath, "/");
    string_append(&nuevoPath, pcString);
    string_append(&nuevoPath, ".ins");*/

    int pc = 1;
    char* pcString = string_itoa(pc);
    char* nuevoPath = string_duplicate(PATH_SCRIPTS);
    string_append(&nuevoPath, "/");
    string_append(&nuevoPath, nombreQuery);
    
    char buffer[256];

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

    struct MyStructureMessage* msg;

    while (fgets(buffer, sizeof(buffer), f)) {
        msg = leerInstruccion(buffer); //devuelve msg para guardar la info que lee la funcion en algun lado y poder meterle todo al switch directo. Además como es posible que le mandemos esa info a storage puede servir
        //Ya esta toda la información necesaria guardada en la estructura msg.
        //RECORDAR: query_name es el nombre FILE, y text lo use para el FILEORIGEN que usa tag, para tag destino cree una nueva llamada tagdestino

        //Para checkear si esta bien
        /*printf("INSTRUCCION: %d\n" //(TIPO ENUM)
        "FILE: %s\n"
        "TAG: %s\n"
        "TAMAÑO: %d\n"
        "DIRECCION: %d\n"
        "CONTENIDO: %s\n"
        "FILEORIGEN (para TAG): %s\n"
        "TAGDESTINO (para TAG): %s\n\n",
        msg->INFOWorkerStorage.instruccion,
        msg->query_name ? msg->query_name : "NULL",
        msg->INFOWorkerStorage.tag ? msg->INFOWorkerStorage.tag : "NULL",
        msg->INFOWorkerStorage.tamanio,
        msg->INFOWorkerStorage.direccion,
        msg->INFOWorkerStorage.contenido ? msg->INFOWorkerStorage.contenido : "NULL",
        msg->text ? msg->text : "NULL",
        msg->INFOWorkerStorage.tagdestino ? msg->INFOWorkerStorage.tagdestino : "NULL");*/

        
        switch (msg->INFOWorkerStorage.instruccion) {
            case CREATE: {ejecutarCREATE();  break;}
            case WRITE:  {ejecutarWRITE();   break;}
            case READ:   {ejecutarREAD();    break;}
            case TAG:    {ejecutarTAG();     break;}
            case COMMIT: {ejecutarCOMMIT();  break;}
            case FLUSH:  {ejecutarFLUSH();   break;}
            case DELETE: {ejecutarDELETE();  break;}
            case END:    {ejecutarEND();     break;}
            default:     {break;}
        }

        //Libero todo lo que tuve que duplicar en la funcion leer (son todos tipo char* (file, tag, contenido, filedestino, tagdestino) )
        if (msg->INFOWorkerStorage.instruccion != END){
            free(msg->query_name); //file
            free(msg->INFOWorkerStorage.tag); //tag
            //Si libera algo que no se modifico tira error asi que solamente lo libero en estos casos
            if(msg->INFOWorkerStorage.instruccion == WRITE) free(msg->INFOWorkerStorage.contenido); //contenido
            if(msg->INFOWorkerStorage.instruccion == TAG){
                free(msg->text); //filedestino
                free(msg->INFOWorkerStorage.tagdestino); //tagdestino
            }
        }
        free(msg);
    }

    

    fclose(f);
    free(nuevoPath);
    free(pcString);
    //free(MEMORIA->Memoria);
    //free(MEMORIA);
}

