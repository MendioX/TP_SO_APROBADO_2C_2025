#!/bin/bash

# Obtiene el path absoluto del directorio donde está este script
BASE_DIR="$(cd "$(dirname "$0")" && pwd)"

# Navegar hacia arriba hasta la raíz del proyecto y luego al módulo
PROJECT_ROOT="$(cd "$BASE_DIR/../../.." && pwd)"
MODULE_DIR="$PROJECT_ROOT/query_control"

# Validación
if [ ! -d "$MODULE_DIR" ]; then
    echo "❌ No se encontró el path: $MODULE_DIR"
    exit 1
fi

# Parámetros (con defaults)
QUERY=${1:-query}
INS=${2:-query1.ins}
PRIO=${3:-12}

echo "➡️ Ejecutando query_control con:"
echo "   QUERY: $QUERY"
echo "   INS:   $INS"
echo "   PRIO:   $PRIO"
echo ""

# Compila
cd "$MODULE_DIR" || exit 1
make || { echo "❌ Error al compilar query_control"; exit 1; }
cd "$MODULE_DIR"

# Ejecuta en la misma terminal
./bin/query_control "$QUERY" "$INS" "$PRIO"
