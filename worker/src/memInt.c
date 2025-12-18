#include "worker.h"

//Defini unos structs en el worker.h para la memoria
//Capaz conviene o armar una lista con cada file:tag para saber cantidad de paginas o directamente agregarlo al struct

void inicializarMemoriaInterna (){
    
    // MEMORIA = malloc(sizeof(memoriaInterna)); //Se libera cuando termina QueryControl
    MEMORIA->Memoria = malloc(TAM_MEMORIA); //Se libera cuando termina QueryControl

    memset(MEMORIA->Memoria, ' ', MEMORIA->tamanioMemoria); //LLeno toda la memoria con " " sino me la llena de basura

    MEMORIA->clockParaFile = 0;
    MEMORIA->clockParaPagina = 0;
    MEMORIA->retardo = RETARDO_MEMORIA;
    MEMORIA->cantMarcos = TAM_MEMORIA / MEMORIA->tamanioPagina;
    MEMORIA->bitmap = malloc(MEMORIA->cantMarcos * sizeof(int)); //No puede ser un array sin malloc porque se perdería despues de iniciar la memint
    for (int i = 0; i < MEMORIA->cantMarcos; i++) {
        MEMORIA->bitmap[i] = 0;  // inicializo todo el bitmap en 0
    }

    MEMORIA->filesActivos = list_create();
    MEMORIA->listaPaginasPresentes = list_create();
}

void finalizarMemoriaInterna() {
    
    // Liberamos todas las tablas de páginas
    for (int i = 0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo = list_get(MEMORIA->filesActivos, i);
        
        // Liberar todas las páginas de esta tabla
        for (int j = 0; j < list_size(archivo->paginas); j++){
            pagina* pag = list_get(archivo->paginas, j);
            free(pag->file);
            free(pag->tag);
            free(pag);
        }
        list_destroy(archivo->paginas);
        free(archivo->file);
        free(archivo->tag);
        free(archivo);
    }
    list_destroy(MEMORIA->filesActivos);
    
    // Liberar el resto
    free(MEMORIA->bitmap);
    free(MEMORIA->listaPaginasPresentes);
    free(MEMORIA->Memoria);
    free(MEMORIA);
}

//-------------------------------------------------------------FUNCIONES DE PAGINACIÓN----------------------------------------------------------------------------
int buscar00(){
    pagina* paginaAuxiliar = NULL; //Necesito liberar la pagina a lo ultimo asi que creo este para guardar si encuentro victima
    int clockFileAUX = MEMORIA->clockParaFile;
    int clockPaginaAUX = MEMORIA->clockParaPagina;
    int marcoLiberado = -1;
    int encontrado = 0; //Porque sino aumento dos veces el puntero si encuentra y me arruina el algoritmo

    for(int i = 0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo = list_get(MEMORIA->filesActivos, clockFileAUX); //
        for(clockPaginaAUX ; clockPaginaAUX < list_size(archivo->paginas); clockPaginaAUX++){
            pagina* pag = list_get(archivo->paginas, clockPaginaAUX);
            
            if(pag->presente && pag->modificada == false && pag->bitUso == 0){
                marcoLiberado = pag->marco;
                encontrado = 1;
                clockPaginaAUX++;  // Para que proxima busqueda empiece desde la siguiente pagina
                paginaAuxiliar = pag;
                fileVictima = archivo->file;
                tagVictima = archivo->tag;
                pagVictima = pag->numPagina;
                bool funciona = list_remove_element(MEMORIA->listaPaginasPresentes, pag);
                if(!funciona) printf("NO FUNCIONA ARREGLAR LA FUNCION DE CLOCK AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!");
        
                break;
            }
        }
        //No encontro ninguna victima en toda la tabla de paginas (por lo tanto estoy en el final), tengo que reiniciar el punteropagina y aumentar el punterfile
        if(encontrado == 0){ 
            clockPaginaAUX = 0;
        }
        MEMORIA->clockParaPagina = clockPaginaAUX;

        if(encontrado == 1){ 
            break; //Si habia encontrado corta porque sino me va a correr el puntero de archivos
        }

        // Pasar al siguiente archivo si no encontro, y si llego al final vuelve a arrancar desde el inicio de la lista
        clockFileAUX++;
        if(clockFileAUX >= list_size(MEMORIA->filesActivos)){
            clockFileAUX = 0;
        }
        MEMORIA->clockParaFile = clockFileAUX;
    }
    
    //Si encontre algun (0,0) no tengo que flushear nada porque no esta modificado
    if (paginaAuxiliar){
        // Limpio la página
        paginaAuxiliar->presente = false;
        MEMORIA->bitmap[marcoLiberado] = 0;
        log_info(worker_log, "Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, marcoLiberado, fileVictima, tagVictima);
        return marcoLiberado;
    }
    return marcoLiberado;
}

int buscar01(){
    //Misma logica que buscar01, solamente que tengo que cambiar el bit de uso si el que recorro tiene bitUSO==1
    //Y ahora buesco modificado = true y BitUSO = 1
    pagina* paginaAuxiliar = NULL; //Necesito flushear y liberar la pagina a lo ultimo asi que creo este para guardar si encuentro victima
    file_en_memoria* archivoAuxiliar = NULL; //Ademas flushearPagina me pide el archivo asi que tengo que crear este tambien para guardar la info
    int clockFileAUX = MEMORIA->clockParaFile;
    int clockPaginaAUX = MEMORIA->clockParaPagina;
    int marcoLiberado = -1;
    int encontrado = 0; //Porque sino aumento dos veces el puntero si encuentra y me arruina el algoritmo

    for(int i=0; i< list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo = list_get(MEMORIA->filesActivos, clockFileAUX); //
        for(clockPaginaAUX ; clockPaginaAUX < list_size(archivo->paginas); clockPaginaAUX++){
            pagina* pag = list_get(archivo->paginas, clockPaginaAUX);
            if(pag->presente && pag->modificada==true && pag->bitUso==0){
                marcoLiberado = pag->marco;
                encontrado = 1;
                clockPaginaAUX++;  // Para que proxima busqueda empiece desde la siguiente pagina
                paginaAuxiliar = pag;
                archivoAuxiliar = archivo;
                fileVictima = archivo->file;
                tagVictima = archivo->tag;
                pagVictima = pag->numPagina;
                bool funciona = list_remove_element(MEMORIA->listaPaginasPresentes, pag);
                if(!funciona) printf("NO FUNCIONA ARREGLAR LA FUNCION DE CLOCK AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!");
                break;
            }
            if(pag->bitUso == 1) pag->bitUso = 0;
        }
        //No encontro ninguna victima en toda la tabla de paginas (por lo tanto estoy en el final), tengo que reiniciar el punteropagina y aumentar el punterfile
        if(encontrado==0){ 
            clockPaginaAUX = 0;
        }
        MEMORIA->clockParaPagina = clockPaginaAUX;

        if(encontrado==1){ 
            break; //Si habia encontrado corta porque sino me va a correr el puntero de archivos
        }

        // Pasar al siguiente archivo si no encontro, y si llego al final vuelve a arrancar desde el inicio de la lista
        clockFileAUX++;
        if(clockFileAUX >= list_size(MEMORIA->filesActivos)){
            clockFileAUX = 0;
        }
        MEMORIA->clockParaFile = clockFileAUX;
    }
    
    //Si encontre algun (0,1) tengo que flushear porque esta modificado
    if (paginaAuxiliar){

        //Flusheo
        flushearPagina(paginaAuxiliar);
        
        // Limpio la página
        paginaAuxiliar->presente = false;
        MEMORIA->bitmap[marcoLiberado] = 0;
        log_info(worker_log, "Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, marcoLiberado, fileVictima, tagVictima);
        return marcoLiberado;
    }

    //Si no encontre marcoLiberado queda en -1 porque se tiene que volver a ejecutar el buscar00
    return marcoLiberado;
}


int aplicarAlgoritmoReemplazo(){ //No llega parametro porque ALGORITMO_REEMPLAZO es extern. Si retorna -1 algo esta mal

    int marcoLiberado = -1; //Es el que se va a retornar despues de que se aplica el algoritmo. Retorna -1 => mal
    file_en_memoria* archivoAuxiliar = NULL; //Para guardar el archivo q contiene la pag que va a ser reemplazada 
    pagina* paginaAuxiliar = NULL; //Para guardar la pagina que va a ser reemplazada (Por ser la mas vieja o la que tiene modificado=false)

    //-------------------------LRU---------------------------------------------
    if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "LRU")){ //Se aplica LRU
        
        /*NOTAS: REIMPLEMENTACION DE LRU:
        ->Tengo que acordarme de usar las victimas (file,tag,pag(numero de pagina))(o sea cambiarles su valor) ✓
        ->La que se uso hace mas tiempo va a ser la que este en la posicion 0, eliminarla de la lista y chau. ✓
        ->Hay que chequear si la que se elimina esta modificada para flushearla. ✓ 
        ->Hay que devolver el marcoLiberado (el que tenia esa pagina) ✓
        ->Hay que loguear que se libera ese marco ✓
        ->Hay que marcar presente como false. ✓ */
        paginaAuxiliar = list_get(MEMORIA->listaPaginasPresentes, 0);
        paginaAuxiliar = list_remove(MEMORIA->listaPaginasPresentes, 0);
        archivoAuxiliar = buscarFileTagEnMemoria(paginaAuxiliar->file, paginaAuxiliar->tag);

        fileVictima = paginaAuxiliar->file;
        tagVictima = paginaAuxiliar->tag;
        pagVictima = paginaAuxiliar->numPagina;

        // Hago FLUSH si fue modificada
        if (paginaAuxiliar->modificada){
            flushearPagina(paginaAuxiliar);
        }
        MEMORIA->bitmap[paginaAuxiliar->marco] = 0;
        log_info(worker_log, "Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, paginaAuxiliar->marco, fileVictima, tagVictima);
        paginaAuxiliar->presente = false;
        paginaAuxiliar->bitUso = 0;
        marcoLiberado = paginaAuxiliar->marco;

        //cuando termina retorna el marco libre
        return marcoLiberado;
    }




    //--------------------------------CLOCK-M-----------------------------------------
    if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "CLOCK-M")){ //Se aplica CLOCK-M
        //CLOCK: Basado en fifo, requiere un bit de uso para las paginas. Se mira ese bit en una cola circular (Capaz aplicable con un for anidado que recorra todos los files y todas las pags de c/u)
        //CLOCK-M: Requiere bit de uso y tambien de modificado para las paginas. Ahora si tiene sentido aplicarse sin que se convierta en fifo. EL BIT DE MODIFICADO NO PUEDE CAMBIARSE POR USAR CLOCK-M
        //Cada vez que agregue una pagina por primera vez a memoria inicio el bitU en 1, y cuando hago write y read a esa pag la vuelvo a setear en 1.

        for(int i = 0; i<2 ; i++){ //Como mucho se va a repetir 2 veces, si no devuelve nada esta mal hecho
            marcoLiberado = buscar00();
            if (marcoLiberado >= 0 ) return marcoLiberado;
            marcoLiberado = buscar01();
            if (marcoLiberado >= 0 ) return marcoLiberado;
        }
        
    }

    return marcoLiberado;
}


pagina* buscarPaginaEnMemoria (char* file, char* tag, int numeropagina){
    file_en_memoria* archivo = NULL;
    pagina* pag = NULL;
    
    //Primero buscamos si esta el file y tag en memoria
    for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo_actual = list_get(MEMORIA->filesActivos, i); //Temporal para ir haciendo las comparaciones
        if (string_equals_ignore_case(archivo_actual->file, file) && string_equals_ignore_case(archivo_actual->tag, tag)){
            archivo = archivo_actual;  //El archivo buscado si esta en memoria
            break;
        }
    }

    //Si no esta el archivo retorno asi no tira segfault
    if(!archivo || numeropagina < 0 || numeropagina >= list_size(archivo->paginas)){
        return NULL;
    }

    // return NULL; //Si pide una pagina mas grande que la tabla voy a segfault

    //Ahora que chequeamos si el archivo esta en memoria, vemos si está presente la pag y la retorna
    if(list_size(archivo->paginas) > 0){
        pag = list_get(archivo->paginas, numeropagina);
        if (pag->numPagina == numeropagina && pag->presente){
            return pag;
        }
    }

    return NULL; //Si no encontro devuelve NULL
}

file_en_memoria* buscarFileTagEnMemoria(char* file, char* tag) {
    for (int i = 0; i < list_size(MEMORIA->filesActivos); i++) {
        file_en_memoria* aux = list_get(MEMORIA->filesActivos, i);
        if (strcmp(aux->file, file) == 0 && strcmp(aux->tag, tag) == 0) return aux;
    }
    return NULL;
}

pagina* obtenerPagina(char* file, char* tag, int numeropagina){ //FUNCION CLAVE. Va a buscar una pagina y la retorna si esta activa para el archivo indicado, si no está => pagefault
    
    pagina* pag = buscarPaginaEnMemoria(file, tag, numeropagina);
    
    //La vamos a buscar a memoria, si está la retornamos (si no esta, la funcion retornó NULL)
    if (pag && pag->presente) return pag; 

    //Si no existe la pagina o no está presente PAGE FAULT
    log_info(worker_log, "Query <%d>: - Memoria Miss - File: <%s> - Tag: <%s> - Pagina: <%d>", loguearIDQuery, file, tag, numeropagina);
    pageFault(file, tag, numeropagina);
    
    //Después del page fault, la página tiene que estar en memoria asi q la buscamos de vuelta
    pag = buscarPaginaEnMemoria(file, tag, numeropagina);
    return pag;
}

void* pageFault (char* file, char* tag, int numeropagina){
    //Hay que llamar a storage para que me pase esas paginas faltantes
   
    //Primero chequeo si hay marcos libres
    bool seAplicoReemplazo = false;
    int marcolibre = -1;
    for(int i=0; i< MEMORIA->cantMarcos ; i++){
        if(MEMORIA->bitmap[i] == 0){
            marcolibre = i;
            break;
        }
    }

    //Si no hay es porque la memoria se llenó y tengo que aplicar algoritmo de sustitución (Y el frame quedó marcado como libre)
    if (marcolibre == -1) {
        marcolibre = aplicarAlgoritmoReemplazo();
        seAplicoReemplazo = true;
    }
    
    //Aplicado el algoritmo de sustitucion el frame que quedó libre se agrega a la memoria (queda ocupado ese frame) y puedo meter la info q me pasa el storage en ese marco
    //Primero le mando msj diciendole q necesito la pagina numero tanto del file tag
    struct MyStructureMessage* msg = crear_mensaje();
    msg->message_code = COD_2; //Voy a usar COD_2 para decirle que necesito una pagina
    msg->request = PAGE_FAULT;
    msg->INFOWorkerStorage.instruccion = READ; 
    msg->query_id = loguearIDQuery;
    msg->query_name = string_duplicate(file);
    msg->INFOWorkerStorage.tag = string_duplicate(tag);
    msg->INFOWorkerStorage.direccion = numeropagina;

    enviar_struct(msg, fd_storage);

    int cod_op = recibir_operacion(fd_storage);
    struct MyStructureMessage* recibido = recibir_struct(fd_storage);

    if(recibido->response == ERROR){
        errorDeQuery = true;
        log_info(worker_log, "%s", recibido->text);
        ejecutarEND();
        return;
    }

    //Ya recibi un struct con la pagina que necesitaba y su contenido, tengo que meter el contenido en el malloc de memoria y asociar la pagina al file
    memcpy(MEMORIA->Memoria+(marcolibre*MEMORIA->tamanioPagina), recibido->INFOWorkerStorage.contenido, MEMORIA->tamanioPagina);
    usleep(RETARDO_MEMORIA * 1000);

    //busco el filetag en memoria para asignarle marco a la pagina
    file_en_memoria* archivo = NULL;
    pagina* pag = NULL;
    msg->INFOWorkerStorage.tamanio = recibido->INFOWorkerStorage.tamanio * MEMORIA->tamanioPagina;
    archivo = buscarFileTagEnMemoria(file, tag);
    msg->INFOWorkerStorage.instruccion = FLUSH; //Cualquier cosa menos CREATE y TRUNCATE
    
    msg->INFOWorkerStorage.tamanio = recibido->INFOWorkerStorage.tamanio * MEMORIA->tamanioPagina;
        if(!archivo){ //Si no hay archivo es porque no lo tengo en memoria y esta en storage, sino habria mandado ERROR
            ejecutarCREATE(msg);
        }
    archivo = buscarFileTagEnMemoria(file, tag);
    ejecutarTRUNCATE(msg); //Si el tamaño estaba bien va a entrar pero no va a cambiar nada
    pag = list_get(archivo->paginas, numeropagina);
    pag->bitUso = 1;
    pag->modificada=false;
    pag->presente = true;
    pag->marco=marcolibre;
    if(pag->file != NULL) free(pag->file);
    if(pag->tag != NULL) free (pag->tag);
    pag->file = string_duplicate(file);
    pag->tag = string_duplicate(tag);
    list_add(MEMORIA->listaPaginasPresentes, pag);

    log_info(worker_log, "Query <%d>: - Memoria Add - File: <%s> - Tag: <%s> - Pagina: <%d> - Marco: <%d>", loguearIDQuery, file, tag, numeropagina, marcolibre);

    if(seAplicoReemplazo == false)log_info(worker_log, "Query <%d>: Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearIDQuery, marcolibre, pag->numPagina, archivo->file, archivo->tag);

    if(seAplicoReemplazo == true) log_info(worker_log, "## Query <%d>: Se reemplaza la página <%s:%s>/<%d> por la <%s:%s><%d>",loguearIDQuery, fileVictima,tagVictima,pagVictima, archivo->file, archivo->tag, pag->numPagina);
    
    //Una vez meti en el marco la pagina q me paso storage vuelvo a ocupar en el bitmap
    MEMORIA->bitmap[marcolibre] = 1;

    free(msg->query_name);
    free(msg->INFOWorkerStorage.tag);
    free(msg);
    destruirStruct(recibido);

    return NULL;
}


//Funcion para minimizar leaks dentro de lo q cabe
void destruirStruct(struct MyStructureMessage* msg) {
    if (!msg) return;
    if (msg->text) free(msg->text);
    if (msg->query_name) free(msg->query_name);
    if (msg->INFOWorkerStorage.tag) free(msg->INFOWorkerStorage.tag);
    if (msg->INFOWorkerStorage.tagdestino) free(msg->INFOWorkerStorage.tagdestino);
    if (msg->INFOWorkerStorage.contenido) free(msg->INFOWorkerStorage.contenido);
    free(msg);
}






