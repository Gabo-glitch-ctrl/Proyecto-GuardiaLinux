#!/bin/bash

ORIGEN="./datos_importantes"
DESTINO="./respaldos"
LOG="./registro.log"
FECHA=$(date +"%Y-%m-%d_%H-%M-%S")
USUARIO=$(whoami)

# 1. Si no existe la carpeta de origen, crea una de prueba
if [ ! -d "$ORIGEN" ]; then
    mkdir -p "$ORIGEN"
    echo "Archivo critico del servidor - GuardiaLinux" > "$ORIGEN/datos_servidor.txt"
fi

# 2. Crea la carpeta de respaldos con permisos restringidos (solo dueño)
mkdir -p "$DESTINO"
chmod 700 "$DESTINO"

# 3. Comprime los archivos importantes con fecha y hora
ARCHIVO_BACKUP="$DESTINO/respaldo_$FECHA.tar.gz"
tar -czf "$ARCHIVO_BACKUP" "$ORIGEN" 2>/dev/null

# 4. Registra el incidente en la bitácora (log)
echo "[$FECHA] ALERTA | Usuario: $USUARIO | Respaldo creado: $ARCHIVO_BACKUP" >> "$LOG"
