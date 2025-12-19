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
sem_t semaforoEspera;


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

   sem_init(&semaforoEspera, 0 , 1);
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
            struct MyStructureMessage* copia = recibir_struct(fd_master);

            if (copia->modulo_name == MASTER)
            {
                if(copia->request == INIT_QUERY){
                    
                  
                    sem_wait(&semaforoEspera);
                    if(ejecutando == false){
                        programCounter = copia->query_pc;
                        loguearIDQuery = copia->query_id;
                        pthread_t hiloEjecucion;
                        
                        ejecutando = true;
                        
                        pthread_create(&hiloEjecucion, NULL, queryControl, (void*)copia);
                        pthread_detach(hiloEjecucion);
                    
                    }
                }
                if(copia->request == INTERRUPT || copia->request == INTERRUPT_DISCONNECT_QUERY) interrumpido = true;
            }

        
            
        break;



        default:
            break;
        }
    }

    log_destroy(worker_log);
    sem_destroy(&semaforoEspera);
    finalizarMemoriaInterna();
}

void flushearPagina(pagina* pagina){
    //Las paginas se las mando a storage en un paquete la pagina que tengo en memoria para que guarde los cambios

    struct MyStructureMessage* msg = crear_mensaje();
    
    msg->message_code = COD_2;
    msg->query_id = loguearIDQuery;
    msg->INFOWorkerStorage.instruccion = WRITE; //Con esto storage sabe que tiene que flushear el contenido y tamaño X de este file:tag
    msg->query_name = string_duplicate(pagina->file);
    msg->INFOWorkerStorage.tag = string_duplicate(pagina->tag);
    msg->INFOWorkerStorage.tamanio = MEMORIA->tamanioPagina;
    msg->INFOWorkerStorage.direccion = pagina->numPagina;
    //Tengo que hacer aritmetica de punteros, a la pagina le saco el marco, lo multiplico por tam pagina. Esa es la base
    //Todo el recorrido va a ser tamaño de pagina, que esta guardado en msg->info->tamanio

    char* origen = MEMORIA->Memoria + (pagina->marco * MEMORIA->tamanioPagina);

        msg->INFOWorkerStorage.contenido = malloc(MEMORIA->tamanioPagina +1);  // +1 para '\0'

        memcpy(msg->INFOWorkerStorage.contenido, origen, MEMORIA->tamanioPagina);
       
        msg->INFOWorkerStorage.contenido[MEMORIA->tamanioPagina] = '\0';

            // msg->INFOWorkerStorage.contenido = MEMORIA->Memoria + (pagina->marco * MEMORIA->tamanioPagina);

    enviar_struct(msg, fd_storage); //Lo mandamos
    pagina->modificada = false; //ya lo flusheamos, cambiamos el bit de modificado

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
        destruir_struct(recibido);
        return;
    }
    destruir_struct(recibido);

    free(msg->query_name);
    free(msg->INFOWorkerStorage.tag);
    free(msg);

}

void flushearArchivo(file_en_memoria* archivo){
    //Recorro todas las paginas del archivo y las mando a flushear
    pagina* paginaLeida = NULL;
    

    for(int i = 0; i < list_size(archivo->paginas) ; i++){
        paginaLeida = list_get(archivo->paginas, i);
        if(paginaLeida->presente == true && paginaLeida->modificada == true){
            if(errorDeQuery) return;
            flushearPagina(paginaLeida);
        }
    }
}

//-----------------------------------------------------Instrucciones--------------------------------------------------------

void ejecutarCREATE(struct MyStructureMessage* msg){
    if(msg->INFOWorkerStorage.instruccion == CREATE){
        //Le mando a storage que se tiene que crear un file con nombre y tag:
        enviar_struct(msg, fd_storage);
        
        int cod_op = recibir_operacion(fd_storage);
        struct MyStructureMessage* recibido = recibir_struct(fd_storage);
        if(recibido->response == ERROR){
            errorDeQuery = true;
            log_info(worker_log, "%s", recibido->text);
            ejecutarEND();
            destruir_struct(recibido);
            return;
        }
        destruir_struct(recibido);
    }
    //Creo una tabla de paginas vacía para ese file:tag
    file_en_memoria* archivo = malloc(sizeof(file_en_memoria));
    archivo->file = string_duplicate(msg->query_name);
    archivo->tag = string_duplicate(msg->INFOWorkerStorage.tag);
    archivo->paginas = list_create(); //Todo esto se destruye al invocar la funcion de fin de memint
    archivo->tamanio = 0;  //0 porque hasta ahora esta vacío
    list_add(MEMORIA->filesActivos, archivo);

    if(msg->INFOWorkerStorage.instruccion == CREATE) log_info(worker_log, "## Query <%d>: - Instrucción realizada: <CREATE>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarTRUNCATE(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
    if(msg->INFOWorkerStorage.instruccion == TRUNCATE){
        //Nuevamente se le manda un msg a storage, no se aclara que sucede si el tamaño no es multiplo del bloque (worker no se encarga de eso supongo)
        enviar_struct(msg, fd_storage);
        
        int cod_op = recibir_operacion(fd_storage);
        struct MyStructureMessage* recibido = recibir_struct(fd_storage);
        if(recibido->response == ERROR){
            errorDeQuery = true;
            log_info(worker_log, "%s", recibido->text);
            ejecutarEND();
            destruir_struct(recibido);
            return;
        }
        destruir_struct(recibido);
    }

    //Le creo la tabla de paginas al FILE:TAG (O si el nuevo tamaño es mas chico que el anterior, le elimino paginas)
    file_en_memoria* ArchivoAlQueLeCreoLaTabla = buscarFileTagEnMemoria(msg->query_name, msg->INFOWorkerStorage.tag);

    if(msg->INFOWorkerStorage.tamanio > ArchivoAlQueLeCreoLaTabla->tamanio){ //AGREGO paginas (Crece la tabla)

        int cantEntradasAAgregar = (msg->INFOWorkerStorage.tamanio - ArchivoAlQueLeCreoLaTabla->tamanio) / MEMORIA->tamanioPagina;

        int base = list_size(ArchivoAlQueLeCreoLaTabla->paginas);

        for (int i = 0; i < cantEntradasAAgregar ; i++){
            pagina* agregarPaginaVacia = malloc(sizeof(pagina));
            agregarPaginaVacia->bitUso = 0;
            agregarPaginaVacia->marco = -1;
            agregarPaginaVacia->modificada = false;
            agregarPaginaVacia->presente = false;
            agregarPaginaVacia->numPagina = base + i;
            agregarPaginaVacia->file = string_duplicate(msg->query_name);
            agregarPaginaVacia->tag = string_duplicate(msg->INFOWorkerStorage.tag);

            list_add(ArchivoAlQueLeCreoLaTabla->paginas, agregarPaginaVacia);
        }
        ArchivoAlQueLeCreoLaTabla->tamanio = msg->INFOWorkerStorage.tamanio;

    }  else if(msg->INFOWorkerStorage.tamanio < ArchivoAlQueLeCreoLaTabla->tamanio){ //ELIMINO paginas (Se achico la tabla)
        int paginasAEliminar = (ArchivoAlQueLeCreoLaTabla->tamanio - msg->INFOWorkerStorage.tamanio) / MEMORIA->tamanioPagina;
        for(int i = paginasAEliminar ; i>0 ; i--){
            int ultimaPagina = list_size (ArchivoAlQueLeCreoLaTabla ->paginas) - 1;
            pagina* paginaEliminada = list_remove(ArchivoAlQueLeCreoLaTabla->paginas, ultimaPagina);
            if(paginaEliminada->presente){
                MEMORIA->bitmap[paginaEliminada->marco] = 0;
            }
            free(paginaEliminada->file);
            free(paginaEliminada->tag);
            free(paginaEliminada);
        }
        ArchivoAlQueLeCreoLaTabla->tamanio = msg->INFOWorkerStorage.tamanio;
    }

    if(msg->INFOWorkerStorage.instruccion == TRUNCATE) log_info(worker_log, "## Query <%d>: - Instrucción realizada: <TRUNCATE>", loguearIDQuery);

    
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarWRITE(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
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
        if(errorDeQuery == true) return;

        
        //Escribir la memoria--------------------------------------------------------------------
        int cantidadAEscribir;
        //Uso memcpy por ahora (No se si puede haber conflicto segun lo que haya en archivoQuery)
        if(primeraIteracion){
            cantidadAEscribir = MEMORIA->tamanioPagina - offsetpagina;
        }else if(tamañoRestanteDelTexto > MEMORIA->tamanioPagina){
            cantidadAEscribir = MEMORIA->tamanioPagina;
        }else cantidadAEscribir = tamañoRestanteDelTexto;
        
        memcpy((char*)MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina)+offsetpagina, msg->INFOWorkerStorage.contenido + offsetTexto, cantidadAEscribir);
        

        //Para loguear esto voy a tener que hacer un string sino el %s y %d rompen (No son memoria dinamica asi que se liberan solos cuando termina la funcion)
        char contenidoEscrito[cantidadAEscribir + 1];
        memcpy(contenidoEscrito, (char*)MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina) + offsetpagina, cantidadAEscribir);
        contenidoEscrito[cantidadAEscribir] = '\0';
        int direccionFisica = pag->marco * MEMORIA->tamanioPagina +offsetpagina;
        
        log_info(worker_log, "## Query <%d>: Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>", loguearIDQuery, direccionFisica, contenidoEscrito);

        //Aplicar retardo de memoria
        usleep(RETARDO_MEMORIA*1000);

        //Tengo que cambiar el bit de modificado para que se tenga en cuenta para el flush y el bitUSO para el CLOCK, y la pagina fue usada recientemente => la muevo al final de la lista de usadas
        pag->modificada = true;
        pag->bitUso = 1;

        if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "LRU")){
            bool funciona = list_remove_element(MEMORIA->listaPaginasPresentes, pag);
            if(!funciona) printf("NO FUNCIONA ARREGLAR LA FUNCION DE LISTAPAGINASPRESENTES AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!");
            list_add(MEMORIA->listaPaginasPresentes, pag);
        }

        //Si se llego hasta aca y sobra texto a copiar quedan pags por llenar, pasan las siguientes cosas:
        //el offset en la pag pasa a ser 0, el numero de pagina aumenta, aparece un offset en el texto a copiar 
        numPagina++;
        primeraIteracion = false;
        offsetTexto = offsetTexto + cantidadAEscribir;
        offsetpagina = 0;
        tamañoRestanteDelTexto = tamañoRestanteDelTexto-cantidadAEscribir;//Este solamente por si llega a la ultima pagina y quedo un cachito de texto      
    }

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <WRITE>", loguearIDQuery);
    imprimirMemoriaEnPantalla();
    imprimirBitmapYListaPresentes();
    
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarREAD(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
    imprimirMemoriaEnPantalla();
    imprimirBitmapYListaPresentes();
    int numPagina = msg->INFOWorkerStorage.direccion / MEMORIA->tamanioPagina;
    int offsetpagina = msg->INFOWorkerStorage.direccion % MEMORIA->tamanioPagina;
    int offsetLectura = 0;
    bool primeraIteracion = true;
    int LecturaRestante = msg->INFOWorkerStorage.tamanio;
    
    char* MemoriaLeida = malloc(msg->INFOWorkerStorage.tamanio+1);
    memset(MemoriaLeida, ' ', msg->INFOWorkerStorage.tamanio + 1);

    while(LecturaRestante>0){
        // Tiene que buscar el archivo en la lista de filesactivos para saber si esta las paginas que quiero leer, si no esta va a tirar pagefault
        
        pagina* pag = obtenerPagina(msg->query_name, msg->INFOWorkerStorage.tag, numPagina);
        if (!pag){
            printf("Error al cargar página %d", numPagina);
        }
        if(errorDeQuery == true){
            free(MemoriaLeida);
            return;
        }

        imprimirMemoriaEnPantalla();

        //Como se leyó, fue usada, cambio el bitUSO
        pag->bitUso = 1;

        if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "LRU")){
            bool funciona = list_remove_element(MEMORIA->listaPaginasPresentes, pag);
            if(!funciona) printf("NO FUNCIONA ARREGLAR LA FUNCION DE LISTAPAGINASPRESENTES AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!");
            list_add(MEMORIA->listaPaginasPresentes, pag);
        }
        

        int cantidadALeer;
        if(primeraIteracion){
            cantidadALeer = MEMORIA->tamanioPagina - offsetpagina;
            if(cantidadALeer > msg->INFOWorkerStorage.tamanio) cantidadALeer = LecturaRestante;
        }else if(LecturaRestante > MEMORIA->tamanioPagina){
            cantidadALeer = MEMORIA->tamanioPagina;
        }else cantidadALeer = LecturaRestante;

        // Leer de la memoria
        char* contenidoLeido = malloc(cantidadALeer+ 1);
        memcpy(contenidoLeido, (char*)MEMORIA->Memoria + (pag->marco * MEMORIA->tamanioPagina) + offsetpagina, cantidadALeer);
        contenidoLeido[cantidadALeer] = '\0';
        memcpy(MemoriaLeida + offsetLectura, contenidoLeido, cantidadALeer);

        int direccionFisica = pag->marco * MEMORIA->tamanioPagina +offsetpagina;
        log_info(worker_log,"Query <%d>: Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>", loguearIDQuery, direccionFisica, contenidoLeido);
        
        free(contenidoLeido);
        offsetLectura = offsetLectura + cantidadALeer;
        
            

        // Aplicar retardo de memoria
        usleep(RETARDO_MEMORIA*1000);

        //Si se llego hasta aca y sobra texto a copiar quedan pags por llenar, pasan las siguientes cosas:
        //el offset en la pag pasa a ser 0, el numero de pagina aumenta, aparece un offset en el texto a copiar 
        numPagina++;
        primeraIteracion = false;
        offsetpagina = 0;
        LecturaRestante = LecturaRestante - cantidadALeer;//Este solamente por si llega a la ultima pagina y quedo un cachito de texto 
        
    
    }

    //Creo el msj para master
    struct MyStructureMessage* msg1 = crear_mensaje(); //Para enviarle a master lo leido
    msg1->request = DATA_READ;

    MemoriaLeida[msg->INFOWorkerStorage.tamanio] = '\0';
    msg1->text = MemoriaLeida;
    
    //Enviar los datos al Master
    enviar_struct(msg1, fd_master);

    free(MemoriaLeida);

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <READ>", loguearIDQuery);

    free(msg1);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarTAG(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
    //Mandamos a storage para que sepa que tiene que crear ese nuevo file:tag
    enviar_struct(msg, fd_storage);

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
        destruir_struct(recibido);
        return;
    }
    destruir_struct(recibido);

    //===================================================================================================================================
    // Busco en memoria los que son origen -> CREO los destino con create -> trunco los destino con truncate (Mismo tamaño para q tengan = cant paginas (Pero no las lleno con nada))
    file_en_memoria* ArchivoAClonar = buscarFileTagEnMemoria(msg->query_name, msg->INFOWorkerStorage.tag);
    int cantEntradasAAgregar = list_size(ArchivoAClonar->paginas);
    file_en_memoria* archivoClon;
    archivoClon = malloc(sizeof(file_en_memoria));
    //Obtuve el mismo archivo, necesito el mismo tamaño. Cambiarle el nombre, vaciar sus paginas y añadirlo a la memoria;
    archivoClon->file = string_duplicate(msg->text);
    archivoClon->tag = string_duplicate(msg->INFOWorkerStorage.tagdestino);
    archivoClon->tamanio = ArchivoAClonar->tamanio;
    archivoClon->paginas = list_create();
    for (int i = 0; i < cantEntradasAAgregar ; i++){
        pagina* agregarPaginaVacia = malloc(sizeof(pagina));
        agregarPaginaVacia->bitUso = 0;
        agregarPaginaVacia->marco = -1;
        agregarPaginaVacia->modificada = false;
        agregarPaginaVacia->presente = false;
        agregarPaginaVacia->numPagina = i;
        agregarPaginaVacia->file = string_duplicate(msg->text);
        agregarPaginaVacia->tag = string_duplicate(msg->INFOWorkerStorage.tagdestino);

        list_add(archivoClon->paginas, agregarPaginaVacia);
    }
    list_add(MEMORIA->filesActivos, archivoClon);
    //====================================================================================================================================




    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <TAG>", loguearIDQuery);

    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarCOMMIT(struct MyStructureMessage* msg){

    //Primero tenemos que flushear (Solo si tengo al file en memoria, sino no tiene sentido y hago pagefault)
    //ejecutarFLUSH(msg);
        //Busco donde esta ese file y tag en memoria (Extraído de la funcion buscarPaginaEnMemoria de memint)
        file_en_memoria* archivoAFlushear;
        archivoAFlushear = buscarFileTagEnMemoria(msg->query_name, msg->INFOWorkerStorage.tag);
        if(archivoAFlushear){
            flushearArchivo(archivoAFlushear); //mando todo el archivo, flushear se encarga de leer todas las pags de ese archivo
           
            if(errorDeQuery == true) {
                return;
            }
            log_info(worker_log, "## Query <%d>: - Instrucción realizada: <FLUSH>", loguearIDQuery);
        }
    //

    //Le enviamos a storage el mensaje de que se comittea
    enviar_struct(msg, fd_storage);

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);
    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
        destruir_struct(recibido);
        return;
    }
    destruir_struct(recibido);

    //Como no se haran mas cambios podemos eliminar el file:tag de memoria

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <COMMIT>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarFLUSH(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
    //Agarro solamente el File:Tag recibido y le hago flush a toda la tabla de ese file:tag que tengo en memoria

    //Busco donde esta ese file y tag en memoria (Extraído de la funcion buscarPaginaEnMemoria de memint)
    file_en_memoria* archivoAFlushear;
    archivoAFlushear = buscarFileTagEnMemoria(msg->query_name, msg->INFOWorkerStorage.tag);
    flushearArchivo(archivoAFlushear); //mando todo el archivo, flushear se encarga de leer todas las pags de ese archivo
    if(errorDeQuery) return;

    log_info(worker_log, "## Query <%d>: - Instrucción realizada: <FLUSH>", loguearIDQuery);
    if(interrumpido == true || errorDeQuery == true) ejecutarEND();
}

void ejecutarDELETE(struct MyStructureMessage* msg){
    if(errorDeQuery == true) return;
    //Le decimos a storage que se debe eliminar el file:tag que se indicó

    if(msg->INFOWorkerStorage.instruccion == DELETE){ //Este if lo agregué para poder llamar a la funcion en ejecutarCOMMIT sin que le pida a storage borrarlo
        enviar_struct(msg, fd_storage);
    

        int cod_op = recibir_operacion(fd_storage);
        struct MyStructureMessage* recibido = recibir_struct(fd_storage);
        if(recibido->response == ERROR){
            errorDeQuery = true;
            log_info(worker_log, "%s", recibido->text);
            destruir_struct(recibido);
            ejecutarEND();
            return;
        }
        destruir_struct(recibido);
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
                    bool funciona = list_remove_element(MEMORIA->listaPaginasPresentes, pagleida);
                    if(!funciona) printf("NO FUNCIONA ARREGLAR LA FUNCION DELETE AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!");
        
                    pagleida->presente = false; //Para mi es redundante, total se va a eliminar, pero por las dudas

                    log_info(worker_log, "Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, pagleida->marco, archivoAEliminar->file, archivoAEliminar->tag);
                }
                free(pagleida->file);
                free(pagleida->tag);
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
    msg->INFOWorkerStorage.direccion = lineaActual; //No sabia donde guardar este dato, cambiarlo como prefiera, sea direccion u otra parte de msg
    msg->query_pc = lineaActual;
    desalojado = true;
    if(interrumpido == true){
        msg->message_code = COD_2; //Si termino porque fue desalojada le mando COD_2 (no se si sirve esta diferenciacion)
        msg->request = INTERRUPT;
        log_info(worker_log, "## Query <%d>: Desalojada por pedido del Master", loguearIDQuery);
    }else{
        msg->request = END_QUERY;
    }
    
    enviar_struct(msg, fd_master);
    free (msg);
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
    imprimirMemoriaEnPantalla();
    imprimirBitmapYListaPresentes();
    struct MyStructureMessage* msj_exec = (struct MyStructureMessage*)arg;
    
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

    free(msj_exec->query_name);

    struct MyStructureMessage* msg = NULL;

    while (fgets(buffer, sizeof(buffer), f)) {
        
         if(desalojado == true){
            desalojado = false;
            errorDeQuery = false;
            ejecutando = false;
            sem_post(&semaforoEspera);

            return NULL;
         } 
        
        msg = leerInstruccion(buffer); //devuelve msg para guardar la info que lee la funcion en algun lado y poder meterle todo al switch directo. Además como es posible que le mandemos esa info a storage puede servir
        //Ya esta toda la información necesaria guardada en la estructura msg.
        //RECORDAR: query_name es el nombre FILE, y text lo use para el FILEORIGEN que usa tag, para tag destino cree una nueva llamada tagdestino

        if(lineaActual < programCounter){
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
            continue;
        }

        
        /*/ existe la tabla sobre la que queremos trabajar?
        // si-> oramos normal
        //no ->pedir tamaño de tabla a storage y operamos
        if(msg->INFOWorkerStorage.instruccion != CREATE && msg->INFOWorkerStorage.instruccion != END && msg->INFOWorkerStorage.instruccion != COMMIT){
            int pag_aux = msg->INFOWorkerStorage.direccion / MEMORIA->tamanioPagina;
            obtenerPagina(msg->query_name ,msg->INFOWorkerStorage.tag, pag_aux);
        } //NOTA: Excluí COMMIT porque FLUSHEA solo si ya tengo el archivo en memoria, si no lo tengo no tengo que actualizar tabla de paginas ni nada (porque no voy a tener nada en memoria q flushear)
        */
        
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

    if(desalojado == true){
        desalojado = false;
        errorDeQuery = false;
        ejecutando = false;
        sem_post(&semaforoEspera);
    }
    
    fclose(f);
    free(nuevoPath);
    free(pcString);
    free(msj_exec);
    return NULL;
}

void imprimirMemoriaEnPantalla(){
    printf("\n=== MEMORIA (página = %d bytes) ===\n", MEMORIA->tamanioPagina);
    
    char* mem = (char*)MEMORIA->Memoria;
    
    for(int pag = 0; pag < MEMORIA->cantMarcos; pag++){
        printf("[");
        
        // Mostrar los 16 bytes de esta página
        for(int offset = 0; offset < MEMORIA->tamanioPagina; offset++){
            int pos = (pag * MEMORIA->tamanioPagina) + offset;
            char c = mem[pos];
            
            if(c >= 32 && c <= 126){
                printf("%c", c);      // Carácter normal
            } else if(c == ' '){
                printf(" ");          // Espacio normal
            } else if(c == 0){
                printf(" ");          // Null como espacio
            } else {
                printf("?");          // Otro como ?
            }
        }
        
        printf("] ");
        
        // Nueva línea cada 4 páginas
        if((pag + 1) % 4 == 0){
            printf("\n");
        }
    }
    printf("\n==================================\n");
}

void imprimirBitmapYListaPresentes(){
    printf("CANTIDAD DE ELEMENTOS PRESENTES EN MEMORIA: %d ",list_size(MEMORIA->listaPaginasPresentes));

    printf("Bitmap: ");
    for (int i = 0; i < MEMORIA->cantMarcos; i++) {
        printf("%d ", MEMORIA->bitmap[i]);  // imprime 0 o 1
    }
    printf("\n"); // salto de línea al final
}