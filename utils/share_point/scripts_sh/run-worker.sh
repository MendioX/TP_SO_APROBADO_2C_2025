#!/bin/bash

# Obtiene el path absoluto del directorio donde está este script
BASE_DIR="$(cd "$(dirname "$0")" && pwd)"

# Carpeta del módulo
# Navegar hacia arriba hasta la raíz del proyecto y luego al módulo
PROJECT_ROOT="$(cd "$BASE_DIR/../../.." && pwd)"
MODULE_DIR="$PROJECT_ROOT/worker"

# Validación
if [ ! -d "$MODULE_DIR" ]; then
    echo "❌ No se encontró el path: $MODULE_DIR"
    exit 1
fi

# Parámetros (con defaults)
CONFIG=${1:-worker1}
WORKERID=${2:-1}


echo "➡️ Ejecutando worker con:"
echo "   CONFIG:   $CONFIG"
echo "   WORKERID: $WORKERID"
echo ""

# Compila
cd "$MODULE_DIR" || exit 1
make || { echo "❌ Error al compilar WORKER"; exit 1; }
cd "$MODULE_DIR"

# Ejecuta en la misma terminal
./bin/worker "$CONFIG" "$WORKERID"

