#ifndef WORKER_H
#define WORKER_H


#include <utils/utils.h>

extern char* modulo_config;

extern int id_worker;

//Manejo de comunicación, interrupciones y de logs
extern int programCounter; //El contador de linea desde donde quiere master que arranque a ejecutar la query
extern int lineaActual; //Por si me desaloja master, le paso la linea en la q quede
extern bool interrumpido; //Para saber si master me interrumpe la query porque me desaloja
extern bool desalojado; //Para tener en cuenta antes de ejecutar instruccion
extern bool ejecutando; //Solamente puedo ejecutar una Query por worker
extern bool errorDeQuery;
//----Usados para loguear
extern int loguearIDQuery; //Usado por comodidad para los logs
extern char* fileVictima; 
extern char* tagVictima; //Necesario guardarlos para loguear
extern int pagVictima;

//Datos del archivo config
extern char* IP_MASTER;
extern char* PUERTO_MASTER;
extern char* IP_STORAGE;
extern char* PUERTO_STORAGE;
extern int TAM_MEMORIA;
extern int RETARDO_MEMORIA;
extern char*  ALGORITMO_REEMPLAZO;
extern char* PATH_SCRIPTS;
extern char* LOG_LEVEL;

//Log y sockets para master y storage
extern t_log* worker_log;
extern t_config* worker_config;
extern t_config* network_config;
extern int fd_master, fd_storage;
extern sem_t semaforoEspera;

void iniciar_config();


void * worker_main();



typedef struct 
{
    void* Memoria; //Para hacer el malloc (Contiene toda la info una tras otra)
    size_t tamanioMemoria; //Para saber de cuanto es esa memoria (capaz no sirve)
    size_t tamanioPagina; //Para guardar el tamaño de cada pagina
    int retardo; //Cuanto debe esperar antes de volver a leer o escribir
    int cantMarcos;
    int clockParaCLOCKM;
    int* bitmap;
    t_list* filesActivos;
    t_list* listaPaginasPresentes;
} memoriaInterna;

typedef struct {
    int numPagina; // número de página dentro del File:Tag
    int marco;
    int bitUso; //Para clock
    bool modificada; // para saber si hay que hacer flush y para clock
    bool presente; //Para saber si hay pagefault o no
    char* file;
    char* tag; 
} pagina;

typedef struct {
    char* file;
    char* tag;
    size_t tamanio;
    t_list* paginas;   // lista de paginas de ese file
} file_en_memoria;

//Defino estas variables que se van a compartir entre todas las funciones/.c
extern memoriaInterna* MEMORIA;


//FUNCIONES DE MEMORIA INTERNA Y PAGINACION (usadas por worker.c o definidas x comp error)
void inicializarMemoriaInterna();
void finalizarMemoriaInterna();
pagina* obtenerPagina(char* file, char* tag, int numeropagina);
void flushearPagina(pagina* pagina); //Para aplicar el algoritmo reemplazo
void* pageFault (char* file, char* tag, int numeropagina);
file_en_memoria* buscarFileTagEnMemoria(char* file, char* tag);
pagina* buscarPaginaEnMemoria (char* file, char* tag, int numeropagina);

// --- FUNCIONES DE EJECUCIÓN DE INSTRUCCIONES ---
void ejecutarCREATE(struct MyStructureMessage* msg);
void ejecutarTRUNCATE(struct MyStructureMessage* msg);
void ejecutarWRITE(struct MyStructureMessage* msg);
void ejecutarREAD(struct MyStructureMessage* msg);
void ejecutarTAG(struct MyStructureMessage* msg);
void ejecutarCOMMIT(struct MyStructureMessage* msg);
void ejecutarFLUSH(struct MyStructureMessage* msg);
void ejecutarDELETE(struct MyStructureMessage* msg);
// void ejecutarEND(void);
void ejecutarEND(char* motivo);
//Funciones de debug
void imprimirMemoriaEnPantalla();
void imprimirBitmapYListaPresentes();

void limpiar_todos_recursos();
void manejar_senal_terminacion(int signal_num);

#endif