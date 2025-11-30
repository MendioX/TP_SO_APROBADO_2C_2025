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

# Datos estáticos
QUERY="query"
PRIO=20
INSTANCES=("AGING_1" "AGING_2" "AGING_3" "AGING_4")
NUM_PROCESSES=25

echo "➡️ Compilando query_control..."
cd "$MODULE_DIR" || exit 1
make || { echo "❌ Error al compilar query_control"; exit 1; }

echo ""
echo "🚀 Iniciando ejecución de $((NUM_PROCESSES * ${#INSTANCES[@]})) procesos en segundo plano..."
echo "   QUERY: $QUERY"
echo "   PRIO:  $PRIO"
echo "   Instancias: ${INSTANCES[*]}"
echo "   Procesos por instancia: $NUM_PROCESSES"
echo ""

# Contador total de procesos
TOTAL_PROCESSES=0

# Ejecutar procesos en segundo plano
for INS in "${INSTANCES[@]}"; do
    echo "▶️  Iniciando $NUM_PROCESSES procesos para $INS..."
    
    for ((i=1; i<=NUM_PROCESSES; i++)); do
        ./bin/query_control "$QUERY" "$INS" "$PRIO" &
        ((TOTAL_PROCESSES++))
    done
    
    echo "   ✅ $NUM_PROCESSES procesos de $INS lanzados en segundo plano"
    echo ""
done

echo "🎉 Todos los procesos han sido lanzados:"
echo "   Total: $TOTAL_PROCESSES procesos en ejecución"
echo ""
echo "💡 Los procesos se están ejecutando en segundo plano."
echo "   Puedes verlos con: ps aux | grep query_control"
echo "   O esperar a que terminen con: wait"
echo ""

# Opcional: Esperar a que todos los procesos terminen
# echo "⏳ Esperando a que todos los procesos terminen..."
# wait
# echo "✅ Todos los procesos han finalizado"

# Ver todos los procesos de query_control
#ps aux | grep query_control

# Contar cuántos procesos están ejecutándose
#ps aux | grep query_control | grep -v grep | wc -l

# Esperar a que todos los procesos en segundo plano terminen
#wait