#include <query.h>

int main(int argc, char* argv[]) {
    
     if (argc < 4) {
        fprintf(stderr, "Uso: %s <archivo_config> <archivo_query> <prioridad>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *archivo_config = argv[1];
    char *archivo_query = argv[2];
    int prioridad = atoi(argv[3]);

    inicializar_query(archivo_config, archivo_query, prioridad);
    

    return 0;
}
