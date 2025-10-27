#include "worker.h"


//Defini unos structs en el worker.h para la memoria
//Capaz conviene o armar una lista con cada file:tag para saber cantidad de paginas o directamente agregarlo al struct

void inicializarMemoriaInterna (){
    memoriaInterna* MEMORIA;
    MEMORIA = malloc(sizeof(memoriaInterna)); //Se libera cuando termina QueryControl
    MEMORIA->Memoria = malloc(TAM_MEMORIA); //Se libera cuando termina QueryControl

    //Cuando crea la conexión con storage recibe el tamaño de página.
    //MEMORIA->tamanioPagina = *info*

    MEMORIA->retardo = RETARDO_MEMORIA;
    MEMORIA->cant_marcos = TAM_MEMORIA / MEMORIA->tamanioPagina;
    MEMORIA->marcos_ocupados = malloc(MEMORIA->cant_marcos * sizeof(int));
    for (int i = 0; i < MEMORIA->cant_marcos; i++) {
        MEMORIA->marcos_ocupados[i] = 0;  // inicializo todo el bitmap en 0
    }

    
}