#include "worker.h"

int buscar00(){
    file_en_memoria* archivoAuxiliar = NULL; //Para guardar el archivo q contiene la pag que va a ser reemplazada 
    pagina* paginaAuxiliar = NULL; //Para guardar la pagina que va a ser reemplazada (Por ser la mas vieja o la que tiene modificado=false)
    int indiceAuxiliar = 0;
    int marcoLiberado = -1;
    // Recorro toda la memINT buscando un (0,0) pero sin cambiar el bit de uso
    for (int i=0; i < list_size(MEMORIA->filesActivos); i++){
        file_en_memoria* archivo = list_get(MEMORIA->filesActivos, MEMORIA->clockParaFile);
        for (MEMORIA->clockParaPagina; MEMORIA->clockParaPagina <= list_size(archivo->paginas); MEMORIA->clockParaPagina++)
            pagina* pag = list_get(archivo->paginas, MEMORIA->clockParaPagina); //Para ir leyendo todas las paginas y encontrar la mas vieja
            if (pag->modificada == false && pag->bitUso == 0){
                marcoLiberado = pag->marco;
                paginaAuxiliar = pag;
                archivoAuxiliar = archivo;
                indiceAuxiliar = j;
                if(lleguealfinaldelatabladepaginas){
                    break;
                }
            } 
        }
        MEMORIA->clockParaFile ++;
    }