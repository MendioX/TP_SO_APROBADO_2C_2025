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

void ejecutarFLUSH()
{
    /* code */

    //infoArchivo->modificado = false; //Ya se hizo el flush, a menos que vuelva a modificarse estará en false
}

int obtenerIndice(t_list* lista, char* file, char* tag)
{
    for (int i = 0; i < list_size(lista); i++){
        archivomodificado* comparado = list_get(lista, i);
        if (strcmp(comparado->file, file) == 0 && strcmp(comparado->tag, tag) == 0){
            return i; // Encuentro la posición
        }
    }
    return -1; // Si no se encontro
}

void agregarAModificar(t_list* lista, int indice){ //Cambiarle el nombre, no agrega a otra lista ni nada, solamente cambia el bool del que se debe modificar
    archivomodificado* auxiliar;
    auxiliar = list_get(lista, indice);
    if(auxiliar != NULL) auxiliar->modificado = true;
}

void liberarlista(t_list* modificaciones_pendientes){
    int tamaniolista = list_size(modificaciones_pendientes), i;
    archivomodificado* aux;
    for(i=0; i<tamaniolista; i++){
        aux = list_get(modificaciones_pendientes, i);
        free(aux->file);
        free(aux->tag);
        free(aux);
                
    }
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

    t_list* modificaciones_pendientes = list_create(); //Lista para ir agregando los archivos q se modificaron y los que no (Cuando termina la query hay que hacer flush de todo a lo q no se le hizo)
    int indice = 0; //Necesario para obtener el indice del archivo modificado en la lista

    struct MyStructureMessage* msg = crear_mensaje();
        // request de worker a storage
	msg->modulo_name = WORKER;
	msg->response = OK;
	msg->query_name = "FILE"; //Lo voy a usar en vez de como query_name como file_name
	msg->INFOWorkerStorage.tag = "TAG";

    //t_paquete* paqInstrucciones = crear_paquete();
    //El paquete siempre va a contener primero el nombre de la operación para que storage sepa qué esperar.
    //si es write o read solamente llegara un int con el tamaño solicitado, si es tag llegara file y tag origen
    //Además, la informacion se envía en exactamente el mismo orden que el documento de ejemplo

    //t_paquete* infoAMaster = crear_paquete();
    archivomodificado* archivoAux; //Necesario para pasar informacion a las funciones

    while (fgets(buffer, sizeof(buffer), f)) {
        buffer[strcspn(buffer, "\n")] = 0;
        
        char *cmd = strtok(buffer, " ");
        if (!cmd) continue; //continue manda al final del while (Si no encuentra comando, lee la linea siguiente del archivoQuery)
        
        if (strcmp(cmd, "CREATE") == 0) {
            char *arg = strtok(NULL, ":"); //Las llamadas posteriores de strtok usan NULL porque es como fread, guarda donde quedó cuando terminó
            if (arg) {
                strtok(arg, ":");
                char* tag = strtok(NULL, ":");
                
                
                
                if (tag) {

                    printf("CREATE tag: %s\n", tag);

                    msg->INFOWorkerStorage.instruccion = CREATE;
                    msg->query_name = arg;
                    msg->INFOWorkerStorage.tag = tag;

                    enviar_struct(msg, fd_storage);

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

                    msg->INFOWorkerStorage.instruccion = TRUNCATE;
                    msg->query_name = primera_parte;
                    msg->INFOWorkerStorage.tag = tag;
                    msg->INFOWorkerStorage.tamanio = tamanio;

                    enviar_struct(msg, fd_storage);     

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

                    msg->INFOWorkerStorage.instruccion = WRITE;
                    msg->query_name = primera;
                    msg->INFOWorkerStorage.tag = tag;
                    msg->INFOWorkerStorage.direccion = dir;
                    msg->INFOWorkerStorage.contenido = contenido;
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

                    msg->INFOWorkerStorage.instruccion = FLUSH;
                    msg->query_name = arg;
                    msg->INFOWorkerStorage.tag = tag;

                    ejecutarFLUSH();

                    //no le manda nada a storage pero cambie el msg por si sirve para otra cosa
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

                    //Antes de un commit debe hacerse un flush por consigna
                    
                    ejecutarFLUSH();

                    //agrego al mensaje la info
                    msg->INFOWorkerStorage.instruccion = COMMIT;
                    msg->query_name = arg;
                    msg->INFOWorkerStorage.tag = tag;
                    enviar_struct(msg, fd_storage);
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


                    msg->INFOWorkerStorage.instruccion = READ;
                    msg->query_name = primera;
                    msg->INFOWorkerStorage.tag = tag;
                    msg->INFOWorkerStorage.direccion = dir;
                    msg->INFOWorkerStorage.tamanio = nbytes;
                    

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
                

                
                free(tabla_copia);
            }
        }
        else if (strcmp(cmd, "TAG") == 0) {
            char *origen = strtok(NULL, " ");
            char *destino = strtok(NULL, " ");
            
            if (origen && destino) {
                char *origen_copia = string_duplicate(origen);
                char *destino_copia = string_duplicate(destino);
                
                char* file_origen = strtok(origen_copia, ":");
                char *tag_origen = strtok(NULL, ":");
                
                char* file_destino = strtok(destino_copia, ":");
                char *tag_destino = strtok(NULL, ":");
                
                if (tag_origen && tag_destino) {
                    printf("TAG origen: %s, destino: %s\n", tag_origen, tag_destino);

                    //mando al storage solo file y tag origen
                    msg->INFOWorkerStorage.instruccion = TAG;
                    msg->query_name = file_origen;
                    msg->INFOWorkerStorage.tag = tag_origen;
                    enviar_struct(msg, fd_storage);
                    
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

                    //agrego al msg el file y tag para que storage lo borre
                    msg->INFOWorkerStorage.instruccion = DELETE;
                    msg->query_name = primera;
                    msg->INFOWorkerStorage.tag = tag;
                    enviar_struct(msg, fd_storage);
                }
                
                free(tabla_copia);
            }
        }
        else if (strcmp(cmd, "END") == 0) {
            printf("[END]\n");

            //Termina el archivoQuery, hay que hacer flush de todo lo que tenga modificado = true

            int tamaniolista = list_size(modificaciones_pendientes), i;

            msg->INFOWorkerStorage.instruccion = END;
            msg->request = END_QUERY;

            for(i=0; i<tamaniolista; i++){
                archivoAux = list_get(modificaciones_pendientes, i);
                if(archivoAux->modificado == true){
                 ejecutarFLUSH();
                }
            }

            break;
        }
        else {
            printf("Comando desconocido: %s\n", cmd);
        }
    }

    fclose(f);
    free(nuevoPath);
    free(pcString);
    liberarlista(modificaciones_pendientes); //Libera todos los archivosmodificados que hicieron malloc
    list_destroy(modificaciones_pendientes);
    //free(MEMORIA->Memoria);
}



//Defini unos structs en el worker.h para la memoria
//Capaz conviene o armar una lista con cada file:tag para saber cantidad de paginas o directamente agregarlo al struct

/*void inicializarMemoriaInterna (){
    MEMORIA->Memoria = malloc(TAM_MEMORIA); //Se libera cuando termina QueryControl

    //Cuando crea la conexión con storage recibe el tamaño de página.
    //MEMORIA->tamanioPagina = *info*

    t_list* listaPaginas = list_create();

        
}*/
