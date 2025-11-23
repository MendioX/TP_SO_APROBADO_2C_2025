// #include "worker.h"
// sem_t semaforo_memoria;

// //Defini unos structs en el worker.h para la memoria
// //Capaz conviene o armar una lista con cada file:tag para saber cantidad de paginas o directamente agregarlo al struct

// void inicializarMemoriaInterna (){
//     memoriaInterna* MEMORIA;
//     sem_init(&semaforo_memoria, 0, 1);
//     MEMORIA = malloc(sizeof(memoriaInterna)); //Se libera cuando termina QueryControl
//     MEMORIA->Memoria = malloc(TAM_MEMORIA); //Se libera cuando termina QueryControl

//     //Cuando crea la conexión con storage recibe el tamaño de página.
//     //MEMORIA->tamanioPagina = *info*

//     MEMORIA->clockParaFile = 0;
//     MEMORIA->clockParaPagina = 0;
//     MEMORIA->retardo = RETARDO_MEMORIA;
//     MEMORIA->cantMarcos = TAM_MEMORIA / MEMORIA->tamanioPagina;
//     MEMORIA->bitmap = malloc(MEMORIA->cantMarcos * sizeof(int)); //No puede ser un array sin malloc porque se perdería despues de iniciar la memint
//     for (int i = 0; i < MEMORIA->cantMarcos; i++) {
//         MEMORIA->bitmap[i] = 0;  // inicializo todo el bitmap en 0
//     }

//     MEMORIA->filesActivos = list_create();
// }

// void finalizarMemoriaInterna() {
    
//     // Liberamos todas las tablas de páginas
//     for (int i = 0; i < list_size(MEMORIA->filesActivos); i++) {
//         file_en_memoria* archivo = list_get(MEMORIA->filesActivos, i);
        
//         // Liberar todas las páginas de esta tabla
//         for (int j = 0; j < list_size(archivo->paginas); j++) {
//             pagina* pag = list_get(archivo->paginas, j);
//             free(pag);
//         }
//         list_destroy(archivo->paginas);
//         free(archivo->file);
//         free(archivo->tag);
//         free(archivo);
//     }
//     list_destroy(MEMORIA->filesActivos);
    
//     // Liberar el resto
//     free(MEMORIA->bitmap);
//     free(MEMORIA->Memoria);
//     free(MEMORIA);
//     sem_destroy(&semaforo_memoria);
// }

// //-------------------------------------------------------------FUNCIONES DE PAGINACIÓN----------------------------------------------------------------------------
// int buscar00(){
//     pagina* paginaAuxiliar = NULL; //Necesito liberar la pagina a lo ultimo asi que creo este para guardar si encuentro victima
//     int clockFileAUX = MEMORIA->clockParaFile;
//     int clockPaginaAUX = MEMORIA->clockParaPagina;
//     int marcoLiberado = -1;
//     int encontrado = 0; //Porque sino aumento dos veces el puntero si encuentra y me arruina el algoritmo

//     for(int i = 0; i < list_size(MEMORIA->filesActivos); i++){
//         file_en_memoria* archivo = list_get(MEMORIA->filesActivos, clockFileAUX); //
//         for(clockPaginaAUX ; clockPaginaAUX < list_size(archivo->paginas); clockPaginaAUX++){
//             pagina* pag = list_get(archivo->paginas, clockPaginaAUX);
            
//             if(pag->presente && pag->modificada == false && pag->bitUso == 0){
//                 marcoLiberado = pag->marco;
//                 encontrado = 1;
//                 clockPaginaAUX++;  // Para que proxima busqueda empiece desde la siguiente pagina
//                 paginaAuxiliar = pag;
//                 fileVictima = archivo->file;
//                 tagVictima = archivo->tag;
//                 pagVictima = pag->numPagina;
//                 break;
//             }
//         }
//         //No encontro ninguna victima en toda la tabla de paginas (por lo tanto estoy en el final), tengo que reiniciar el punteropagina y aumentar el punterfile
//         if(encontrado == 0){ 
//             clockPaginaAUX = 0;
//         }
//         MEMORIA->clockParaPagina = clockPaginaAUX;

//         if(encontrado == 1){ 
//             break; //Si habia encontrado corta porque sino me va a correr el puntero de archivos
//         }

//         // Pasar al siguiente archivo si no encontro, y si llego al final vuelve a arrancar desde el inicio de la lista
//         clockFileAUX++;
//         if(clockFileAUX >= list_size(MEMORIA->filesActivos)){
//             clockFileAUX = 0;
//         }
//         MEMORIA->clockParaFile = clockFileAUX;
//     }
    
//     //Si encontre algun (0,0) no tengo que flushear nada porque no esta modificado
//     if (paginaAuxiliar){
//         // Limpio la página
//         paginaAuxiliar->presente = false;
//         MEMORIA->bitmap[marcoLiberado] = 0;
//         log_info(worker_log, "Query <%s>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearNombreQuery, marcoLiberado, fileVictima, tagVictima);
//         return marcoLiberado;
//     }
//     return marcoLiberado;
// }

// int buscar01(){
//     //Misma logica que buscar01, solamente que tengo que cambiar el bit de uso si el que recorro tiene bitUSO==1
//     //Y ahora buesco modificado = true y BitUSO = 1
//     pagina* paginaAuxiliar = NULL; //Necesito flushear y liberar la pagina a lo ultimo asi que creo este para guardar si encuentro victima
//     file_en_memoria* archivoAuxiliar = NULL; //Ademas flushearPagina me pide el archivo asi que tengo que crear este tambien para guardar la info
//     int clockFileAUX = MEMORIA->clockParaFile;
//     int clockPaginaAUX = MEMORIA->clockParaPagina;
//     int marcoLiberado = -1;
//     int encontrado = 0; //Porque sino aumento dos veces el puntero si encuentra y me arruina el algoritmo

//     for(int i=0; i< list_size(MEMORIA->filesActivos); i++){
//         file_en_memoria* archivo = list_get(MEMORIA->filesActivos, clockFileAUX); //
//         for(clockPaginaAUX ; clockPaginaAUX < list_size(archivo->paginas); clockPaginaAUX++){
//             pagina* pag = list_get(archivo->paginas, clockPaginaAUX);
//             if(pag->presente && pag->modificada==true && pag->bitUso==0){
//                 marcoLiberado = pag->marco;
//                 encontrado = 1;
//                 clockPaginaAUX++;  // Para que proxima busqueda empiece desde la siguiente pagina
//                 paginaAuxiliar = pag;
//                 archivoAuxiliar = archivo;
//                 fileVictima = archivo->file;
//                 tagVictima = archivo->tag;
//                 pagVictima = pag->numPagina;
//                 break;
//             }
//             if(pag->bitUso == 1) pag->bitUso = 0;
//         }
//         //No encontro ninguna victima en toda la tabla de paginas (por lo tanto estoy en el final), tengo que reiniciar el punteropagina y aumentar el punterfile
//         if(encontrado==0){ 
//             clockPaginaAUX = 0;
//         }
//         MEMORIA->clockParaPagina = clockPaginaAUX;

//         if(encontrado==1){ 
//             break; //Si habia encontrado corta porque sino me va a correr el puntero de archivos
//         }

//         // Pasar al siguiente archivo si no encontro, y si llego al final vuelve a arrancar desde el inicio de la lista
//         clockFileAUX++;
//         if(clockFileAUX >= list_size(MEMORIA->filesActivos)){
//             clockFileAUX = 0;
//         }
//         MEMORIA->clockParaFile = clockFileAUX;
//     }
    
//     //Si encontre algun (0,1) tengo que flushear porque esta modificado
//     if (paginaAuxiliar){

//         //Flusheo
//         flushearPagina(paginaAuxiliar, archivoAuxiliar);
        
//         // Limpio la página
//         paginaAuxiliar->presente = false;
//         MEMORIA->bitmap[marcoLiberado] = 0;
//         log_info(worker_log, "Query <%s>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearNombreQuery, marcoLiberado, fileVictima, tagVictima);
//         return marcoLiberado;
//     }

//     //Si no encontre marcoLiberado queda en -1 porque se tiene que volver a ejecutar el buscar00
//     return marcoLiberado;
// }


// int aplicarAlgoritmoReemplazo(){ //No llega parametro porque ALGORITMO_REEMPLAZO es extern

//     int marcoLiberado = -1; //Es el que se va a retornar despues de que se aplica el algoritmo, si queda en -1 algo salio mal
//     file_en_memoria* archivoAuxiliar = NULL; //Para guardar el archivo q contiene la pag que va a ser reemplazada 
//     pagina* paginaAuxiliar = NULL; //Para guardar la pagina que va a ser reemplazada (Por ser la mas vieja o la que tiene modificado=false)
//     int indiceAuxiliar = 0;

//     //-------------------------LRU---------------------------------------------
//     if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "LRU")){ //Se aplica LRU
//         //Se puede implementar creando una pila que vaya guardando los numeros de pagina (Me parece que lo tendría que hacer con marcos en vez de nPag)
//         //O tambien guardando el instante de última referencia de cada pagina (Me parece mejor)

//         time_t masAntiguo = time(NULL);
        
//         // Recorro todos los files activos en memoria, y a cada file le recorro todas las paginas
//         for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
//             file_en_memoria* archivo = list_get(MEMORIA->filesActivos, i);
//             for (int j=0; j < list_size(archivo->paginas); j++){
//                 pagina* pag = list_get(archivo->paginas, j); //Para ir leyendo todas las paginas y encontrar la mas vieja
//                 if (pag->presente == true && pag->ultimo_acceso <= masAntiguo){
//                     masAntiguo = pag->ultimo_acceso;
//                     marcoLiberado = pag->marco;
//                     paginaAuxiliar = pag;
//                     archivoAuxiliar = archivo;
//                     indiceAuxiliar = j;
//                     fileVictima = archivo->file;
//                     tagVictima = archivo->tag;
//                     pagVictima = pag->numPagina;
//                 }
//             }
//         }
        
//         if (paginaAuxiliar){
//             // Hago FLUSH si fue modificada
//             if (paginaAuxiliar->modificada){
//                 flushearPagina(paginaAuxiliar, archivoAuxiliar);
//             }
//             MEMORIA->bitmap[paginaAuxiliar->marco] = 0;
//             log_info(worker_log, "Query <%s>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearNombreQuery, paginaAuxiliar->marco, fileVictima, tagVictima);
//             paginaAuxiliar->presente = false;
//         }
//         //cuando termina retorna el marco libre
//         return marcoLiberado;
//     }




//     //--------------------------------CLOCK-M-----------------------------------------
//     if(string_equals_ignore_case(ALGORITMO_REEMPLAZO , "CLOCK-M")){ //Se aplica CLOCK-M
//         //CLOCK: Basado en fifo, requiere un bit de uso para las paginas. Se mira ese bit en una cola circular (Capaz aplicable con un for anidado que recorra todos los files y todas las pags de c/u)
//         //CLOCK-M: Requiere bit de uso y tambien de modificado para las paginas. Ahora si tiene sentido aplicarse sin que se convierta en fifo. EL BIT DE MODIFICADO NO PUEDE CAMBIARSE POR USAR CLOCK-M
//         //Cada vez que agregue una pagina por primera vez a memoria inicio el bitU en 1, y cuando hago write y read a esa pag la vuelvo a setear en 1.

//         for(int i = 0; i<2 ; i++){ //Como mucho se va a repetir 2 veces, si no devuelve nada esta mal hecho
//             marcoLiberado = buscar00();
//             if (marcoLiberado >= 0 ) return marcoLiberado;
//             marcoLiberado = buscar01();
//             if (marcoLiberado >= 0 ) return marcoLiberado;
//         }
        
//     }
// }


// pagina* buscarPaginaEnMemoria (char* file, char* tag, int numeropagina){
//     file_en_memoria* archivo = NULL;
//     pagina* pag = NULL;
    
//     //Primero buscamos si esta el file y tag en memoria
//     for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
//         file_en_memoria* archivo_actual = list_get(MEMORIA->filesActivos, i); //Temporal para ir haciendo las comparaciones
//         if (string_equals_ignore_case(archivo_actual->file, file) && string_equals_ignore_case(archivo_actual->tag, tag)){
//             archivo = archivo_actual;  //El archivo buscado si esta en memoria
//         }
//     }

//     //Ahora que chequeamos si el archivo esta en memoria, buscamos si existe la pagina, y si está presente la retorna
//     if(archivo!=NULL){
//         for (int i=0; i < list_size(archivo->paginas); i++){
//             pag = list_get(archivo->paginas, i);
//             if (pag->numPagina == numeropagina && pag->presente){
//                 return pag;
//             }
//         }
//     }

//     //Si no existe el file:tag lo creo ahora y lo agrego a memoria, pagefault va a volver a buscar este filetag recien creado en memoria y le va a agregar la pagina
//     archivo = malloc(sizeof(file_en_memoria));
//     archivo->file =string_duplicate(file);
//     archivo->tag= string_duplicate(tag);
//     archivo->paginas= list_create();
//     list_add(MEMORIA->filesActivos, archivo);


//     return NULL; //Si no encontro devuelve NULL
// }

// pagina* obtenerPagina(char* file, char* tag, int numeropagina){ //FUNCION CLAVE. Va a buscar una pagina y la retorna si esta activa para el archivo indicado, si no está => pagefault
    
//     pagina* pag = buscarPaginaEnMemoria(file, tag, numeropagina);
    
//     //La vamos a buscar a memoria, si está la retornamos (si no esta, la funcion retornó NULL)
//     if (pag && pag->presente) return pag; 

//     //Si no existe la pagina o no está presente PAGE FAULT
//     log_info(worker_log, "Query <%s>: - Memoria Miss - File: <%s> - Tag: <%s> - Pagina: <%d>", loguearNombreQuery, file, tag, numeropagina);
//     pageFault(file, tag, numeropagina);
    
//     //Después del page fault, la página tiene que estar en memoria asi q la buscamos de vuelta
//     pag = buscarPaginaEnMemoria(file, tag, numeropagina);
//     return pag;
// }

// void* pageFault (char* file, char* tag, int numeropagina){
//     //Hay que llamar a storage para que me pase esas paginas faltantes
//     //Primero chequeo si hay marcos libres

//     sem_wait(&semaforo_memoria);
//     bool seAplicoReemplazo = false;
//     int marcolibre = -1;
//     for(int i=0; i< MEMORIA->cantMarcos ; i++){
//         if(MEMORIA->bitmap[i] == 0){
//             marcolibre = i;
//             break;
//         }
//     }

//     //Si no hay es porque la memoria se llenó y tengo que aplicar algoritmo de sustitución (Y el frame quedó marcado como libre)
//     if (marcolibre == -1) {
//         marcolibre = aplicarAlgoritmoReemplazo();
//         seAplicoReemplazo = true;
//     }
    
//     //Aplicado el algoritmo de sustitucion el frame que quedó libre se agrega a la memoria (queda ocupado ese frame) y puedo meter la info q me pasa el storage en ese marco
//     //Primero le mando msj diciendole q necesito la pagina numero tanto del file tag
//     struct MyStructureMessage* msg = crear_mensaje();
//     msg->message_code = COD_2; //Voy a usar COD_2 para decirle que necesito una pagina
//     msg->query_name = file;
//     msg->INFOWorkerStorage.tag = tag;
//     msg->INFOWorkerStorage.direccion = numeropagina;

//     enviar_struct(msg, fd_storage);
// // recibir_struct(msg, fd_storage);

//     //Ya recibi un struct con la pagina que necesitaba y su contenido, tengo que meter el contenido en el malloc de memoria y asociar la pagina al file
//     memcpy(MEMORIA->Memoria+(marcolibre*MEMORIA->tamanioPagina), msg->INFOWorkerStorage.contenido, MEMORIA->tamanioPagina);
//     usleep(RETARDO_MEMORIA);

//     pagina* pag = malloc(sizeof(pagina));
//     pag->bitUso = 0;
//     pag->modificada=false;
//     pag->presente = true;
//     pag->marco=marcolibre;
//     pag->numPagina = numeropagina;
//     pag->ultimo_acceso = time(NULL);

//     //busco el filetag en memoria (Extraido de buscarpaginaenmemoria)
//     file_en_memoria* archivo = NULL;
//     for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
//         file_en_memoria* archivo_actual = list_get(MEMORIA->filesActivos, i); //Temporal para ir haciendo las comparaciones
//         if (string_equals_ignore_case(archivo_actual->file, file) && string_equals_ignore_case(archivo_actual->tag, tag)){
//             archivo = archivo_actual;
//         }
//     }

//     log_info(worker_log, "Query <%s>: - Memoria Add - File: <%s> - Tag: <%s> - Pagina: <%d> - Marco: <%d>", loguearNombreQuery, file, tag, numeropagina, marcolibre);

//     list_add(archivo->paginas, pag); //Le agrego al file la pagina que acabo de traer de storage
//     if(seAplicoReemplazo == false)log_info(worker_log, "Query <%s>: Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", loguearNombreQuery, marcolibre, pag->numPagina, archivo->file, archivo->tag);
//     if(seAplicoReemplazo == true) log_info(worker_log, "## Query <%s>: Se reemplaza la página <%s:%s>/<%d> por la <%s:%s><%d>",loguearNombreQuery, fileVictima,tagVictima,pagVictima, archivo->file, archivo->tag, pag->numPagina);
//     //Una vez meti en el marco la pagina q me paso storage vuelvo a ocupar en el bitmap
//     MEMORIA->bitmap[marcolibre] = 1;

//     free(msg);
    
//     sem_post(&semaforo_memoria);

//     return;
// }







