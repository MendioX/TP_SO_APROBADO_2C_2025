#include "worker.h"
sem_t semaforo_memoria;

//Defini unos structs en el worker.h para la memoria
//Capaz conviene o armar una lista con cada file:tag para saber cantidad de paginas o directamente agregarlo al struct

void inicializarMemoriaInterna (){
    memoriaInterna* MEMORIA;
    sem_init(&semaforo_memoria, 0, 1);
    MEMORIA = malloc(sizeof(memoriaInterna)); //Se libera cuando termina QueryControl
    MEMORIA->Memoria = malloc(TAM_MEMORIA); //Se libera cuando termina QueryControl

    //Cuando crea la conexión con storage recibe el tamaño de página.
    //MEMORIA->tamanioPagina = *info*

    MEMORIA->retardo = RETARDO_MEMORIA;
    MEMORIA->cantMarcos = TAM_MEMORIA / MEMORIA->tamanioPagina;
    MEMORIA->bitmap = malloc(MEMORIA->cantMarcos * sizeof(int)); //No puede ser un array sin malloc porque se perdería despues de iniciar la memint
    for (int i = 0; i < MEMORIA->cantMarcos; i++) {
        MEMORIA->bitmap[i] = 0;  // inicializo todo el bitmap en 0
    }

    MEMORIA->filesActivos = list_create();
}

void finalizarMemoriaInterna() {
    
    // Liberamos todas las tablas de páginas
    for (int i = 0; i < list_size(MEMORIA->filesActivos); i++) {
        file_en_memoria* archivo = list_get(MEMORIA->filesActivos, i);
        
        // Liberar todas las páginas de esta tabla
        for (int j = 0; j < list_size(archivo->paginas); j++) {
            pagina* pag = list_get(archivo->paginas, j);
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
    free(MEMORIA->Memoria);
    free(MEMORIA);
    sem_destroy(&semaforo_memoria);
}

//-------------------------------------------------------------FUNCIONES DE PAGINACIÓN----------------------------------------------------------------------------
pagina* buscarPaginaEnMemoria (char* file, char* tag, int numeropagina){
    file_en_memoria* archivo = NULL;
    pagina* pag = NULL;
    
    //Primero buscamos si esta el file y tag en memoria
    for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo_actual = list_get(MEMORIA->filesActivos, i); //Temporal para ir haciendo las comparaciones
        if (string_equals_ignore_case(archivo_actual->file, file) && string_equals_ignore_case(archivo_actual->tag, tag)){
            archivo = archivo_actual;  //El archivo buscado si esta en memoria
        }
    }

    //Ahora que chequeamos si el archivo esta en memoria, buscamos si existe la pagina, y si está presente la retorna
    for (int i=0; i < list_size(archivo->paginas); i++){
        pag = list_get(archivo->paginas, i);
        if (pag->numPagina == numeropagina && pag->presente){
            return pag;
        }
    }

    return NULL; //Si no encontro devuelve NULL
}

pagina* obtenerPagina(char* file, char* tag, int numeropagina){ //FUNCION CLAVE. Va a buscar una pagina y la retorna si esta activa para el archivo indicado, si no está => pagefault
    
    pagina* pag = buscarPaginaEnMemoria(file, tag, numeropagina);
    
    //La vamos a buscar a memoria, si está la retornamos (si no esta, la funcion retornó NULL)
    if (pag) return pag; 
    
    //Si no se encontro el file:tag en memoria, o no existe la pagina o no está presente PAGE FAULT
    pageFault(file, tag, numeropagina);
    
    //Después del page fault, la página tiene que estar en memoria asi q la buscamos de vuelta
    pag = buscarPaginaEnMemoria(file, tag, numeropagina);
    return pag;
}

void* pageFault (char* file, char* tag, int numeropagina){
    //Paso 1: Chequeo si el programa intentó a acceder a memoria que no le corresponde (En ese caso finalizo la query, no se especifica nada en el tp)
    
    //Para hacer esto tendría que conocer el tamaño del archivo




    //Paso 2: Si es valida hay que llamar a storage para que me pase esas paginas faltantes
    //Primero chequeo si hay marcos libres

    sem_wait(&semaforo_memoria);
    
    int marcolibre = -1;
    for(int i = 0; i < MEMORIA->cantMarcos ; i++){
        if(MEMORIA->bitmap[i] == 0){
            marcolibre = i;
            break;
        }
    }

    //Si no hay tengo que aplicar algoritmo de sustitución (Y el frame queda marcado como libre)
    if (marcolibre == -1) {
        marcolibre = aplicar_algoritmo_reemplazo(); //A esta funcion la haría un SWITCH, 0 si es LRU y 1 si es clock-m
    }
    
    //Aplicado el algoritmo de sustitucion el frame que quedó libre se agrega a la memoria (queda ocupado ese frame) y puede ejecutarse el READ
    MEMORIA->bitmap[marcolibre] = 1;
    
    sem_post(&semaforo_memoria);
    //return
}







