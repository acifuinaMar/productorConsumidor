# Sistema Productor-Consumidor con gestión de dispositivos

## Índice
1. [Introducción](#1-introducción)  
2. [Requisitos del sistema](#2-requisitos-del-sistema)  
3. [Compilación y ejecución](#3-compilación-y-ejecución)  
4. [Arquitectura](#4-arquitectura)  
5. [Configuraciones Típicas](#5-configuraciones-típicas)  
6. [Análisis de comportamiento](#6-análisis-de-comportamiento)  
7. [Solución de problemas](#7-solución-de-problemas)

---

## 1. Introducción
Este proyecto es una aplicación concurrente que simula productores generando elementos y consumidores procesándolos usando dispositivos compartidos, con registro en bitácora.

Características principales:

- Patrón productor-consumidor con buffer circular.
- Gestión de recursos (dispositivos) con semáfores contadores.
- Bitácora registrada en un archivo txt.
- Sincronización completa con pthreads y semáforor POSIX.
- Configuración interactiva flexible.
- Mecanismos de terminación.
---

## 2. Requisitos del sistema

- Compilador GCC
- Biblioteca pthreads
- Sistema linux/Unix o MinGw en Windows

---

## 3. Compilación y ejecución
1. Comando de compilación
```
bash
gcc -Wall -Wextra -pthread -o productorBitacora productorConsumidor_bitacora.c
```

2. Ejecucución
```
./productorBitacora
```
El programa solicitará interactivamente:
+ Número de consumidores (P>=1)
+ Número de consumidores (C ≥ 1)
+ Tamaño del buffer (B ≥ 1)
+ Tipos de dispositivos (T ≥ 1)
+ Unidades por dispositivo (≥ 0)
+ Total de elementos (0 = ejecución indefinida)
---

## 4. Arquitectura
### 4.1 Componentes principales
#### Componentes principales
- Productores: Generan elementos aleatorios
- Buffer Circular: Almacenamiento temporal sincronizado
- Consumidores: Procesan elementos usando dispositivos
- Dispositivos: Recursos compartidos con unidades limitadas
- Bitácora: Sistema de registro de eventos

#### Sincronización
- Semáforos para espacios vacíos/llenos en buffer
- Mutex para acceso a índices y contadores
- Semáforos contadores para gestión de dispositivos

#### Archivo de bitácora
- Se genera automáticamente `bitacora.txt` en el directorio de ejecución.
---

## 5. Configuraciones típicas
### Prueba de carga
```
# Múltiples productores/consumidores, buffer pequeño
P=5, C=5, B=3, T=2, Units=[1,1], Total=20
```
---

### Cuello de botella en dispositivos
```
# Dispositivos limitados como restricción
P=2, C=4, B=10, T=1, Units=[1], Total=15
```

---
### Ejecución continua
```
# Sin límite de elementos
P=3, C=3, B=8, T=3, Units=[2,2,2], Total=0
```
---
## 6. Análisis de comportamiento
### Patrones observables
+ Bloqueo por buffer lleno: Productores esperan espacio
+ Bloqueo por dispositivos: Consumidores esperan recursos
+ Procesamiento paralelo: Múltiples elementos procesados simultáneamente
+ Terminación ordenada: Uso de "poison pills" para finalización limpia

### Métricas de rendimiento
+ Elementos producidos/consumidos
+ Tiempos de espera en dispositivos
+ Utilización del buffer
+ Throughput del sistema

---
## 7. Solución de problemas
### Error de compilación
```
# Si falta pthreads en Windows/MingW
gcc -pthread -o productorBitacora productorConsumidor_bitacora.c
```

### Permisos de archivo
```
# Si no se puede crear bitacora.txt
chmod +w ./
```

### Ejecución bloqueada
- Verificar que no haya otros procesos usando el archivo de bitácora
- Usar Ctrl+C para interrumpir ejecución indefinida
