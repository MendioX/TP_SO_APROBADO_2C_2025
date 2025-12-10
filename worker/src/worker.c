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

int programCounter = 0;
int loguearIDQuery ;
bool ejecutando = false;
bool interrumpido = false;
bool desalojado = false;
int lineaActual = 0;
char* fileVictima = NULL;
char* tagVictima = NULL;
int pagVictima = -1;
bool errorDeQuery = false;


void* queryControl(void* arg);

void iniciar_config()
{

    t_config *worker_config = config_create(string_from_format("configs/%s.cfg", modulo_config));
    t_config *network_config = config_create("configs/network.cfg");

   // t_config *worker_config = config_create("/home/utnso/tp-2025-2c-KernelPanic/worker/configs/worker1.cfg");


    if (worker_config == NULL)
    {
        perror("Error al cargar el config");
        exit(EXIT_FAILURE);
    }

    if (network_config == NULL)
    {
        perror("Error al cargar el config RED");
        exit(EXIT_FAILURE);
    }

    IP_MASTER = config_get_string_value(network_config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(network_config, "PUERTO_MASTER");
    IP_STORAGE = config_get_string_value(network_config, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(network_config, "PUERTO_STORAGE");
    TAM_MEMORIA = config_get_int_value(worker_config, "TAM_MEMORIA");
    RETARDO_MEMORIA = config_get_int_value(worker_config, "RETARDO_MEMORIA");
    ALGORITMO_REEMPLAZO = config_get_string_value(worker_config, "ALGORITMO_REEMPLAZO");
    PATH_SCRIPTS = config_get_string_value(worker_config, "PATH_SCRIPTS");
    LOG_LEVEL = config_get_string_value(worker_config, "LOG_LEVEL");

        // config_destroy(worker_config);
        // config_destroy(network_config);
}

void *worker_main() {

    pthread_t hiloEjecucion;
    ejecutando = false;

    log_info(worker_log ,"En el MAIN del WORKER - CONFIG OK, inicializada memoria intera");
    // inicializarMemoriaInterna();

    while (true)
    {

        int cod_op= recibir_operacion(fd_master);

        switch (cod_op)
        {
        case MENSAJE:
            printf("Mensaje");
            break;
        case PAQUETE:
            //ini mock
            struct MyStructureMessage* recibido = recibir_struct(fd_master);
            struct MyStructureMessage* copia = malloc(sizeof(struct MyStructureMessage));
            memcpy(copia, recibido, sizeof(struct MyStructureMessage));
                // pthread_t ejecucion_mock;
                // pthread_create(&ejecucion_mock, NULL, queryControl_mock, (void*)copia);
                // pthread_detach(ejecucion_mock);
                // break;
            //end mock


            if (recibido->modulo_name == MASTER)
            {
                if(recibido->request == INIT_QUERY){
                    
                  

                    if(ejecutando == false){
                        programCounter = recibido->query_pc; //CAMBIAR pc (que no existe) por la variable real donde se manda el dato del program counter
                        loguearIDQuery = recibido->query_id;
                        pthread_create(&hiloEjecucion, NULL, queryControl, (void*)copia);
                        pthread_detach(hiloEjecucion);
                        free(recibido);
                    } else {
                        log_info(worker_log, "Quiso iniciarse una query pero no se desalojo o termino la anterior, rechazando solicitud");
                    }
                }

                if(recibido->request == INTERRUPT || recibido->request == INTERRUPT_DISCONNECT_QUERY) interrumpido = true;

            }
        
            
        break;



        default:
            break;
        }
    }

    finalizarMemoriaInterna();
}

void flushearPagina(pagina* pagina, file_en_memoria* archivo){
    //Las paginas se las mando a storage en un paquete la pagina que tengo en memoria para que guarde los cambios

    struct MyStructureMessage* msg = crear_mensaje();
    
    msg->message_code = COD_2;
    msg->query_id = loguearIDQuery;
    msg->INFOWorkerStorage.instruccion = FLUSH; //Con esto storage sabe que tiene que flushear el contenido y tamaño X de este file:tag
    msg->query_name = string_duplicate(archivo->file);
    msg->INFOWorkerStorage.tag = string_duplicate(archivo->tag);
    msg->INFOWorkerStorage.tamanio = MEMORIA->tamanioPagina;

    //Tengo que hacer aritmetica de punteros, a la pagina le saco el marco, lo multiplico por tam pagina. Esa es la base
    //Todo el recorrido va a ser tamaño de pagina, que esta guardado en msg->info->tamanio

    msg->INFOWorkerStorage.contenido = MEMORIA->Memoria + (pagina->marco * MEMORIA->tamanioPagina);

    enviar_struct(msg, fd_storage); //Lo mandamos
    pagina->modificada = false; //ya lo flusheamos, cambiamos el bit de modificado

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

    free(msg);

}

void flushearArchivo(file_en_memoria* archivo){
    //Recorro todas las paginas del archivo y las mando a flushear
    pagina* paginaLeida = NULL;
    

    for(int i = 0; i < list_size(archivo->paginas) ; i++){
        paginaLeida = list_get(archivo->paginas, i);
        if(paginaLeida->presente == true && paginaLeida->modificada == true){
            flushearPagina(paginaLeida, archivo);
        }
    }
}

//-----------------------------------------------------Instrucciones--------------------------------------------------------

void ejecutarCREATE(struct MyStructureMessage* msg){
    //Le mando a storage que se tiene que crear un file con nombre y tag:
    enviar_struct(msg, fd_storage);
    /*/Creo una tabla de paginas vacía para ese file:tag
    file_en_memoria* archivo = malloc(sizeof(file_en_memoria));
    archivo->file = string_duplicate(msg->query_name);
    archivo->tag = string_duplicate(msg->INFOWorkerStorage.tag);
    archivo->paginas = list_create(); //Todo esto se destruye al invocar la funcion de fin de memint
    archivo->tamanio_total = 0;  //0 porque hasta ahora esta vacío
    list_add(MEMORIA->filesActivos, archivo);
    
    MAL, como es bajo demanda ni tienen que estar en realidad, lo mismo pasa con tag.
    La tabla de paginas aparecerá cuando haya que buscar alguna pagina de un file con obtenerPagina().
    */
   int cod_op = recibir_operacion(fd_storage);
   struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

   log_info(worker_log, "## Query <%d>: - Instrucción realizada: <CREATE>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarTRUNCATE(struct MyStructureMessage* msg){
    //Nuevamente se le manda un msg a storage, no se aclara que sucede si el tamaño no es multiplo del bloque (worker no se encarga de eso supongo)
    enviar_struct(msg, fd_storage);
    
    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <TRUNCATE>", loguearIDQuery);

    
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

#include "worker.h"

void ejecutarWRITE(struct MyStructureMessage* msg){
    //Igual que en READ, hay que buscar primero si ya tenemos el FILE TAG en memoria, para eso obtenemos el n° de pagina y el offset a partir del cual se quiere escribir

    int numPagina = msg->INFOWorkerStorage.direccion / MEMORIA->tamanioPagina;
    int offsetpagina = msg->INFOWorkerStorage.direccion % MEMORIA->tamanioPagina;
    int tamañoRestanteDelTexto = strlen(msg->INFOWorkerStorage.contenido);
    int offsetTexto = 0;
    bool primeraIteracion = true;
   
   tamañoRestanteDelTexto = strlen(msg->INFOWorkerStorage.contenido);

    while(tamañoRestanteDelTexto > 0){
        pagina* pag = obtenerPagina(msg->query_name, msg->INFOWorkerStorage.tag, numPagina);
        if (!pag){
            printf("Error al cargar página %d", numPagina);
        }

        
        //Escribir la memoria--------------------------------------------------------------------
        int cantidadAEscribir;
        //Uso memcpy por ahora (No se si puede haber conflicto segun lo que haya en archivoQuery)
        if(primeraIteracion){
            cantidadAEscribir = MEMORIA->tamanioPagina - offsetpagina;
        }else if(tamañoRestanteDelTexto > MEMORIA->tamanioPagina){
            cantidadAEscribir = MEMORIA->tamanioPagina;
        }else cantidadAEscribir = tamañoRestanteDelTexto;
        
        memcpy(MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina)+offsetpagina, msg->INFOWorkerStorage.contenido + offsetTexto, cantidadAEscribir);
        

        //Para loguear esto voy a tener que hacer un string sino el %s y %d rompen (No son memoria dinamica asi que se liberan solos cuando termina la funcion)
        char contenidoEscrito[cantidadAEscribir + 1];
        memcpy(contenidoEscrito, (char*)MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina) + offsetpagina, cantidadAEscribir);
        contenidoEscrito[cantidadAEscribir] = '\0';
        int direccionFisica = pag->marco * MEMORIA->tamanioPagina +offsetpagina;

        
        log_info(worker_log, "## Query <%d>: Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>", loguearIDQuery, direccionFisica, contenidoEscrito);

        //Aplicar retardo de memoria
        usleep(RETARDO_MEMORIA);

        //Tengo que cambiar el bit de modificado para que se tenga en cuenta para el flush y el bitUSO para el CLOCK

        pag->modificada = true;
        pag->bitUso = 1;
        

        //Si se llego hasta aca y sobra texto a copiar quedan pags por llenar, pasan las siguientes cosas:
        //el offset en la pag pasa a ser 0, el numero de pagina aumenta, aparece un offset en el texto a copiar 
        numPagina++;
        primeraIteracion = false;
        offsetTexto = offsetTexto + cantidadAEscribir;
        offsetpagina = 0;
        tamañoRestanteDelTexto = tamañoRestanteDelTexto-cantidadAEscribir;//Este solamente por si llega a la ultima pagina y quedo un cachito de texto      
    }

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <WRITE>", loguearIDQuery);
    
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarREAD(struct MyStructureMessage* msg){
    int numPagina = msg->INFOWorkerStorage.direccion / MEMORIA->tamanioPagina;
    int offsetpagina = msg->INFOWorkerStorage.direccion % MEMORIA->tamanioPagina;
    int offsetLectura = 0;
    bool primeraIteracion = true;
    int LecturaRestante = msg->INFOWorkerStorage.tamanio;

    //Creo el msj para master
    struct MyStructureMessage* msg1 = crear_mensaje(); //Para enviarle a master lo leido
    msg1->request = DATA_READ;
    
    char* MemoriaLeida = malloc(msg->INFOWorkerStorage.tamanio+1);

    while(LecturaRestante>0){
        // Tiene que buscar el archivo en la lista de filesactivos para saber si esta las paginas que quiero leer, si no esta va a tirar pagefault
        
        pagina* pag = obtenerPagina(msg->query_name, msg->INFOWorkerStorage.tag, numPagina);
        if (!pag){
            printf("Error al cargar página %d", numPagina);
        }

        //Como se leyó, fue usada, cambio el bitUSO
        pag->bitUso = 1;
        
        

        int cantidadALeer;
        if(primeraIteracion){
            cantidadALeer = MEMORIA->tamanioPagina - offsetpagina;
            if(cantidadALeer > msg->INFOWorkerStorage.tamanio) cantidadALeer = LecturaRestante;
        }else if(LecturaRestante > MEMORIA->tamanioPagina){
            cantidadALeer = MEMORIA->tamanioPagina;
        }else cantidadALeer = LecturaRestante;

        // Leer de la memoria
        char contenidoLeido[cantidadALeer + 1];
        memcpy(contenidoLeido, (char*)MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina) + offsetpagina, cantidadALeer);
        memcpy(MemoriaLeida + offsetLectura, contenidoLeido, cantidadALeer);
        contenidoLeido[cantidadALeer] = '\0';
    
        
        int direccionFisica = pag->marco * MEMORIA->tamanioPagina +offsetpagina;
        log_info(worker_log,"Query <%d>: Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>", loguearIDQuery, direccionFisica, contenidoLeido);

        // Aplicar retardo de memoria
        usleep(RETARDO_MEMORIA);

        //Si se llego hasta aca y sobra texto a copiar quedan pags por llenar, pasan las siguientes cosas:
        //el offset en la pag pasa a ser 0, el numero de pagina aumenta, aparece un offset en el texto a copiar 
        numPagina++;
        primeraIteracion = false;
        offsetLectura = offsetLectura + cantidadALeer;
        offsetpagina = 0;
        LecturaRestante = LecturaRestante - cantidadALeer;//Este solamente por si llega a la ultima pagina y quedo un cachito de texto      
    }

    MemoriaLeida[msg->INFOWorkerStorage.tamanio] = '\0';
    msg1->text = MemoriaLeida;
    
    //Enviar los datos al Master
    enviar_struct(msg1, fd_master);

    free(MemoriaLeida);

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <READ>", loguearIDQuery);

    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarTAG(struct MyStructureMessage* msg){
    //Mandamos a storage para que sepa que tiene que crear ese nuevo file:tag
    enviar_struct(msg, fd_storage);

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

    //No hay que hacer nada mas desde worker porque si creamos una tabla de paginas desde ya, dejaria de ser bajo demanda
    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <TAG>", loguearIDQuery);

    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarCOMMIT(struct MyStructureMessage* msg){
    //Le enviamos a storage el mensaje
    enviar_struct(msg, fd_storage);

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

    //Como no se haran mas cambios podemos eliminar el file:tag de memoria
    ejecutarDELETE(msg); //Aca como instruccion == COMMIT no se le va a mandar una instruccion de borrar file:tag a storage

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <COMMIT>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarFLUSH(struct MyStructureMessage* msg){
    //Agarro solamente el File:Tag recibido y le hago flush a toda la tabla de ese file:tag que tengo en memoria

    //Busco donde esta ese file y tag en memoria (Extraído de la funcion buscarPaginaEnMemoria de memint)
    for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivoAFlushear = list_get(MEMORIA->filesActivos, i); //Temporal para ir haciendo las comparaciones
        if (string_equals_ignore_case(archivoAFlushear->file, msg->query_name) && string_equals_ignore_case(archivoAFlushear->tag, msg->INFOWorkerStorage.tag)){
            flushearArchivo(archivoAFlushear); //mando todo el archivo, flushear se encarga de leer todas las pags de ese archivo
        }
    }

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <FLUSH>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarDELETE(struct MyStructureMessage* msg){
    //Le decimos a storage que se debe eliminar el file:tag que se indicó

    if(msg->INFOWorkerStorage.instruccion == DELETE){ //Este if lo agregué para poder llamar a la funcion en ejecutarCOMMIT sin que le pida a storage borrarlo
        enviar_struct(msg, fd_storage);
    }

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
    }

    //Ahora eliminamos todas sus pags activas de memoria interna
    //Busco donde esta ese file y tag en memoria (Extraído de ejecutarFlush)
    for (int i = 0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivoAEliminar = list_get(MEMORIA->filesActivos, i);
        if (string_equals_ignore_case(archivoAEliminar->file, msg->query_name) && 
            string_equals_ignore_case(archivoAEliminar->tag, msg->INFOWorkerStorage.tag)){
            for (int j = 0; j < list_size(archivoAEliminar->paginas); j++){ 
                pagina* pagleida = list_get(archivoAEliminar->paginas, j);
                if (pagleida->presente){
                    MEMORIA->bitmap[pagleida->marco] = 0;
                    pagleida->presente = false; //Para mi es redundante, total se va a eliminar, pero por las dudas

                    log_info(worker_log, "Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, pagleida->marco, archivoAEliminar->file, archivoAEliminar->tag);
                }
                free(pagleida);
            }

            //Liberamos al archivo en sí
            list_remove(MEMORIA->filesActivos, i);
            list_destroy(archivoAEliminar->paginas);
            free(archivoAEliminar->file);
            free(archivoAEliminar->tag);
            free(archivoAEliminar);
            break;
        }
    }

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <DELETE>", loguearIDQuery);

    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarEND(){
    //Si termina porque la query rompio el programa directamente mando un END QUERY a master y no flusheo nada.
    if(errorDeQuery == true){
        struct MyStructureMessage* msg = crear_mensaje();
        msg->message_code = COD_2; //Si termino porque fue desalojada le mando COD_2 (no se si sirve esta diferenciacion)
        msg->INFOWorkerStorage.direccion = lineaActual; //No sabia donde guardar este dato, cambiarlo como prefiera, sea direccion u otra parte de msg
        desalojado = true;
        msg->request = END_QUERY;
        enviar_struct(msg, fd_master);
        ejecutando = false;
        return;
    }

    //Termina el archivoQuery, hay que hacer flush de todo lo que tenga modificado = true
    //Esta instruccion es agarrar todos los file tag que tengo en memoria y que tienen en cada pagina modificado = true para bajar esos cambios a disco (mandarselos a storage basicamente)
    //Para hacer esto voy a usar la lista de filesActivos que tengo en memoria, y recorrer cada pagina a ver si fue modificada

    file_en_memoria* fileLeido;

    for (int i=0; i<list_size(MEMORIA->filesActivos) ; i++){ //Recordar que es una lista de structs file_en_memoria
        fileLeido = list_get(MEMORIA->filesActivos,i);
        flushearArchivo(fileLeido);
    }

    //Le Mandamos a master que terminó la query (si fue por desalojo tambien le mandamos la linea en la que quedamos)
    struct MyStructureMessage* msg = crear_mensaje();
    msg->message_code = COD_1; //Si termino realmente porque llego al final del archivo le mando COD_1
    if(interrumpido == true){
        msg->message_code = COD_2; //Si termino porque fue desalojada le mando COD_2 (no se si sirve esta diferenciacion)
         msg->request = INTERRUPT;
        msg->INFOWorkerStorage.direccion = lineaActual; //No sabia donde guardar este dato, cambiarlo como prefiera, sea direccion u otra parte de msg
        desalojado = true;
        log_info(worker_log, "## Query <%d>: Desalojada por pedido del Master", loguearIDQuery);
    }
    
    enviar_struct(msg, fd_master);
    free (msg);
    ejecutando = false;
    if(interrumpido == false) log_info(worker_log, "## Query <%d>: - Instrucción realizada: <END>", loguearIDQuery);
}

//-------------------------------------------------Fin Instrucciones--------------------------------------------------------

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

    // Hago otro array con stringsplit para separar file de tag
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

    msg->message_code = COD_2;
    msg->query_id = loguearIDQuery;

    log_info(worker_log, "## Query <%d>: FETCH - Program Counter: <%d> - <%s>", loguearIDQuery, lineaActual, tokens[0]);
    string_array_destroy(tokens);

    return msg;
}

void* queryControl(void* arg){ 
    struct MyStructureMessage* msj_exec = (struct MyStructureMessage*)arg;
    ejecutando = true;
    
    /*NO LO PUDE HACER FUNCIONAR CON ESTO
    int pc = 0; 
    char* pcString = string_itoa(pc);
    char* nuevoPath = string_duplicate(path);
    // path + ruta
    string_append(&nuevoPath, "/");
    string_append(&nuevoPath, pcString);
    string_append(&nuevoPath, ".ins");*/

    int pc = msj_exec->query_pc; // si es primera vez viene en 0 si no viene donde se quedó.
    char* pcString = string_itoa(pc);
    char* nuevoPath = string_duplicate(PATH_SCRIPTS);
    string_append(&nuevoPath, "/");
    string_append(&nuevoPath, msj_exec->query_name);

    log_info(worker_log, "## Query <%d>: Se recibe la Query. El path de operaciones es: <%s>", loguearIDQuery, nuevoPath);

    lineaActual = 0; //Este si siempre empezaría en 0 cuando se ejecuta la query x primera vez, ejecuta instrucc solo si coincide con PC

    char buffer[256];

    FILE* f = fopen(nuevoPath, "r");
    printf("%s\n", nuevoPath);
    
    if (f == NULL) {
        perror("Error al abrir el archivo");
        free(nuevoPath);
        free(pcString);
        return NULL;
    }
    
    printf("Archivo abierto exitosamente!\n");
    fflush(stdout);

    struct MyStructureMessage* msg = crear_mensaje();

    while (fgets(buffer, sizeof(buffer), f)) {
        
         if(desalojado == true) return NULL;
        
        msg = leerInstruccion(buffer); //devuelve msg para guardar la info que lee la funcion en algun lado y poder meterle todo al switch directo. Además como es posible que le mandemos esa info a storage puede servir
        //Ya esta toda la información necesaria guardada en la estructura msg.
        //RECORDAR: query_name es el nombre FILE, y text lo use para el FILEORIGEN que usa tag, para tag destino cree una nueva llamada tagdestino

        if(lineaActual < programCounter){
            continue;
        }
        
        switch (msg->INFOWorkerStorage.instruccion) {
            case CREATE:  {ejecutarCREATE(msg);   break;}
            case TRUNCATE:{ejecutarTRUNCATE(msg); break;}
            case WRITE:   {ejecutarWRITE(msg);    break;}
            case READ:    {ejecutarREAD(msg);     break;}
            case TAG:     {ejecutarTAG(msg);      break;}
            case COMMIT:  {ejecutarCOMMIT(msg);   break;}
            case FLUSH:   {ejecutarFLUSH(msg);    break;}
            case DELETE:  {ejecutarDELETE(msg);   break;}
            case END:     {ejecutarEND();         break;}
            default:      {break;}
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
        lineaActual++;
    }

    
    // lineaActual++;
    fclose(f);
    free(nuevoPath);
    free(pcString);
    //free(MEMORIA->Memoria);
    //free(MEMORIA);
     free(msj_exec);
    return NULL;
}




void* queryControl_mock(void* arg){ 

struct MyStructureMessage* copia = (struct MyStructureMessage*)arg;
    switch (copia->request)
    {
    case INIT_QUERY:
         log_info(worker_log,"QUERY RECIBIDA: %s , ID: %d", copia->query_name, copia->query_id);  

         if (!ejecutando){
                    ejecutando = true;
                    int pc = copia->query_pc; // en 0 normalemente
                    for (int i = 0; i < 15; i++)
                    {   
                        //------------------------------------AGREGADO PARA CHECKEAR SI LEE BIEN----------------------------
                            char* pcString = string_itoa(pc);
                            char* nuevoPath = string_duplicate(PATH_SCRIPTS);
                            string_append(&nuevoPath, "/");
                            string_append(&nuevoPath, copia->query_name);

                            log_info(worker_log, "## Query <%d>: Se recibe la Query. El path de operaciones es: <%s>", loguearIDQuery, nuevoPath);

                            lineaActual = 0; //Este si siempre empezaría en 0 cuando se ejecuta la query x primera vez, ejecuta instrucc solo si coincide con PC

                            char buffer[256];

                            FILE* f = fopen(nuevoPath, "r");
                            printf("%s\n", nuevoPath);
                            
                            if (f == NULL) {
                                perror("Error al abrir el archivo");
                                free(nuevoPath);
                                free(pcString);
                                return NULL;
                            }
                            
                            printf("Archivo abierto exitosamente!\n");
                            fflush(stdout);

                            struct MyStructureMessage* msg;

                            while (fgets(buffer, sizeof(buffer), f)) {
                                
                                if(desalojado == true) return NULL;
                                    
                                msg = leerInstruccion(buffer);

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
                        //------------------------------------FIN CHECK-----------------------------------------------------
                        if (!interrumpido)// check de interrup con cada ciclo
                        {
                             sleep(1); // ejecuta ciclo
                             pc++;
                             if (pc == 10)
                             {
                                struct MyStructureMessage* msg_mock_lectura = crear_mensaje();
                                msg_mock_lectura->request = DATA_READ;
                                msg_mock_lectura->INFOWorkerStorage.tag = "TAG CUSTOM";
                                msg_mock_lectura->text = " ESTE ES UN MSJ LEIDO DESDE WORKER ";
                                 enviar_struct(msg_mock_lectura,fd_master);
                             }
                             
                        }else{
                                //romper bucle porque interrumpido == true
                            log_info(worker_log, "Query interrumpida: %s , ID: %d", copia->query_name , copia->query_id);
                            break;
                         } 
                         
                      
                    }
                    
                     struct MyStructureMessage* msg_mock = crear_mensaje();
                      msg_mock->query_pc = pc;
                    if (interrumpido)
                    {
                        msg_mock->request = INTERRUPT;
                       
                    }else{

                        msg_mock->request = END_QUERY;

                    }
                    
                    
                    
                    enviar_struct(msg_mock,fd_master);
                    ejecutando = false;
                    interrumpido = false;
                } else {
                        log_info(worker_log,"ERROR ME MANDARON A EJECUTAR Y YA ESTOY EJECUTANDO");
                }
        break;

    case INTERRUPT:
                    interrumpido = true;
                     log_info(worker_log, "Llego una interrupcion.");
        break;

    case INTERRUPT_DISCONNECT_QUERY:
                    interrumpido = true;
                    log_info(worker_log, "Llego una interrupcion. Se murió un query control.");
        break;

    default:
        break;
    }

    free(copia);
    return NULL;
}