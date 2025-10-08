/* productorConsumidor_bitacora.c
 * Siempre pide parámetros por consola e imprime logs en pantalla y en "bitacora.txt".
 *
 * Compilar (MinGW/Dev-C++ con pthreads):
 * gcc -Wall -Wextra -pthread -o productorBitacora productorConsumidor_bitacora.c
 *
 * Ejecutar:
 * ./productorBitacora
 *
 * Nota: el archivo "bitacora.txt" se crea en el directorio desde donde ejecutes el programa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <string.h>
#include <stdarg.h>

/* --- Tipos --- */
//Elemento t
typedef struct {
    int id; //Identificador
    int tipo_dispositivo; //Tipo de dispositivo
    int dato; //Info del elemento
} elemento_t;
//Cola circular
typedef struct {
    elemento_t *vec; //Buffer circular
    int tam; //Tamaño del buffer
    int entrada; //Indice para insertar
    int salida; //Indice para extraer
    sem_t vacios; //Semaforo para espacios vacios
    sem_t llenos; //Semaforo para espacios llenos
    pthread_mutex_t mutex; //Controlo el acceso exclusivo
} cola_circular_t;

/* --- Globals --- */
cola_circular_t cola;
sem_t *dispositivos;
int *unidades_dispositivo;
int tipos_dispositivo = 0;
int P = 1, C = 1;
int total_items = 0; /* 0 => indefinido */
int producidos = 0;
int consumidos = 0;

pthread_mutex_t mutex_contadores = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_impresion = PTHREAD_MUTEX_INITIALIZER;

/* Bitácora */
FILE *bitacora = NULL;

/* Función para imprimir en pantalla y en bitácora de forma atómica */
void imprimir_seguro(const char *fmt, ...) {
    va_list ap;
    char buffer[1024];

    va_start(ap, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, ap);
    va_end(ap);

    pthread_mutex_lock(&mutex_impresion);
    /* imprimir en pantalla */
    fputs(buffer, stdout);
    fflush(stdout);

    /* también escribir en bitacora si está abierta */
    if (bitacora) {
        fputs(buffer, bitacora);
        fflush(bitacora);
    }
    pthread_mutex_unlock(&mutex_impresion);
}

/* Cola circular */
void cola_init(cola_circular_t *c, int tam) {
    c->vec = malloc(sizeof(elemento_t) * tam);
    if (!c->vec) { perror("malloc cola"); exit(EXIT_FAILURE); }
    c->tam = tam;
    c->entrada = 0;
    c->salida = 0;
    sem_init(&c->vacios, 0, tam);
    sem_init(&c->llenos, 0, 0);
    pthread_mutex_init(&c->mutex, NULL);
}

void cola_destruir(cola_circular_t *c) {
    sem_destroy(&c->vacios);
    sem_destroy(&c->llenos);
    pthread_mutex_destroy(&c->mutex);
    free(c->vec);
}

void insertar_en_cola(cola_circular_t *c, elemento_t el) {
    sem_wait(&c->vacios);
    pthread_mutex_lock(&c->mutex);
    c->vec[c->entrada] = el;
    c->entrada = (c->entrada + 1) % c->tam;
    pthread_mutex_unlock(&c->mutex);
    sem_post(&c->llenos);
}

elemento_t extraer_de_cola(cola_circular_t *c) {
    elemento_t el;
    sem_wait(&c->llenos);
    pthread_mutex_lock(&c->mutex);
    el = c->vec[c->salida];
    c->salida = (c->salida + 1) % c->tam;
    pthread_mutex_unlock(&c->mutex);
    sem_post(&c->vacios);
    return el;
}

/* Rutina productor
	Verifica si debe continuar
	Genera un elemento con datos aleatorios
	Inserta en cola
	Registra en bitácora
	Espera 
*/
void *rutina_productor(void *arg) {
    int *pi = (int *)arg;
    int id_hilo = *pi;
    while (1) {
        pthread_mutex_lock(&mutex_contadores);
        if (total_items > 0 && producidos >= total_items) {
            pthread_mutex_unlock(&mutex_contadores);
            break;
        }
        producidos++;
        {
            int mi_id = producidos;
            pthread_mutex_unlock(&mutex_contadores);

            elemento_t el;
            el.id = mi_id;
            el.tipo_dispositivo = (tipos_dispositivo > 0) ? rand() % tipos_dispositivo : 0;
            el.dato = rand() % 1000;

            insertar_en_cola(&cola, el);

            /* timestamp corto */
            time_t t = time(NULL);
            char ts[32];
            strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&t));
            imprimir_seguro("%s [Prod %d] produjo id=%d (disp=%d, dato=%d). total_producidos=%d\n",
                            ts, id_hilo, el.id, el.tipo_dispositivo, el.dato, mi_id);

            usleep((rand() % 500 + 200) * 1000); /* 0.2 - 0.7s */
        }
    }
    imprimir_seguro("[Prod %d] termina.\n", id_hilo);
    return NULL;
}

/*Rutina consumidor
	Extrae elemento de la cola
	Si es "poison pill" id=-1, se termina
	Esperar por el dispositivo específico
	Procesa el elemento
	Libera el dispositivo
*/
void *rutina_consumidor(void *arg) {
    int *pi = (int *)arg;
    int id_hilo = *pi;
    while (1) {
        elemento_t el = extraer_de_cola(&cola);

        if (el.id == -1) {
            imprimir_seguro("[Cons %d] recibió poison pill -> sale.\n", id_hilo);
            break;
        }

        time_t t1 = time(NULL);
        char ts1[32];
        strftime(ts1, sizeof(ts1), "%Y-%m-%d %H:%M:%S", localtime(&t1));
        imprimir_seguro("%s [Cons %d] extrajo id=%d (requiere disp=%d)\n",
                        ts1, id_hilo, el.id, el.tipo_dispositivo);

        imprimir_seguro("%s [Cons %d] esperando dispositivo %d...\n",
                        ts1, id_hilo, el.tipo_dispositivo);
        sem_wait(&dispositivos[el.tipo_dispositivo]);
        time_t t2 = time(NULL);
        char ts2[32];
        strftime(ts2, sizeof(ts2), "%Y-%m-%d %H:%M:%S", localtime(&t2));
        imprimir_seguro("%s [Cons %d] adquirió dispositivo %d para id=%d\n",
                        ts2, id_hilo, el.tipo_dispositivo, el.id);

        /* procesar (simulación) */
        usleep((rand() % 700 + 300) * 1000); /* 0.3 - 1.0s */

        sem_post(&dispositivos[el.tipo_dispositivo]);
        time_t t3 = time(NULL);
        char ts3[32];
        strftime(ts3, sizeof(ts3), "%Y-%m-%d %H:%M:%S", localtime(&t3));
        imprimir_seguro("%s [Cons %d] liberó dispositivo %d tras procesar id=%d\n",
                        ts3, id_hilo, el.tipo_dispositivo, el.id);

        pthread_mutex_lock(&mutex_contadores);
        consumidos++;
        pthread_mutex_unlock(&mutex_contadores);
    }
    imprimir_seguro("[Cons %d] termina.\n", id_hilo);
    return NULL;
}

/*Lectura de enteros (verificación)*/
int leer_entero(const char *mensaje, int minimo) {
    int v;
    int ch;
    while (1) {
        printf("%s", mensaje);
        if (scanf("%d", &v) == 1) {
            /* limpiar resto de línea */
            while ((ch = getchar()) != EOF && ch != '\n');
            if (v >= minimo) return v;
            printf("Valor debe ser al menos %d. Intente de nuevo.\n", minimo);
        } else {
            printf("Entrada inválida. Intente de nuevo.\n");
            while ((ch = getchar()) != EOF && ch != '\n');
        }
    }
}

/* --- main: siempre interactivo --- */
int main(int argc, char *argv[]) {
    int i;

    printf("=== Simulación Productor-Consumidor (modo interactivo) ===\n");
    P = leer_entero("Ingrese numero de productores (P) >=1: ", 1);
    C = leer_entero("Ingrese numero de consumidores (C) >=1: ", 1);
    {
        int B = leer_entero("Ingrese tamano del buffer (B) >=1: ", 1);
        tipos_dispositivo = leer_entero("Ingrese numero de tipos de dispositivo (T) >=1: ", 1);
        printf("Ingrese total_items (0 = ejecucion indefinida) >=0: ");
        if (scanf("%d", &total_items) != 1 || total_items < 0) total_items = 0;
        /* limpiar resto de línea */
        while ((i = getchar()) != EOF && i != '\n');

        unidades_dispositivo = malloc(sizeof(int) * tipos_dispositivo);
        dispositivos = malloc(sizeof(sem_t) * tipos_dispositivo);
        if (!unidades_dispositivo || !dispositivos) {
            perror("malloc");
            return 1;
        }

        for (i = 0; i < tipos_dispositivo; ++i) {
            char msg[120];
            snprintf(msg, sizeof(msg), "Unidades disponibles del dispositivo tipo %d (>=0): ", i);
            unidades_dispositivo[i] = leer_entero(msg, 0);
            sem_init(&dispositivos[i], 0, unidades_dispositivo[i]);
        }

        cola_init(&cola, B);
    }

    /* abrir bitacora */
    bitacora = fopen("bitacora.txt", "w");
    if (!bitacora) {
        perror("No se pudo crear bitacora.txt");
        /* continuamos sin bitacora, solo pantalla */
    } else {
        imprimir_seguro("=== Bitacora abierta: bitacora.txt ===\n");
    }

    /* crear hilos */
    srand((unsigned int)time(NULL));
    pthread_t *hilos_prod = malloc(sizeof(pthread_t) * P);
    pthread_t *hilos_cons = malloc(sizeof(pthread_t) * C);
    int *args_prod = malloc(sizeof(int) * P);
    int *args_cons = malloc(sizeof(int) * C);
    if (!hilos_prod || !hilos_cons || !args_prod || !args_cons) {
        perror("malloc hilos/args");
        return 1;
    }

    for (i = 0; i < C; ++i) {
        args_cons[i] = i + 1;
        if (pthread_create(&hilos_cons[i], NULL, rutina_consumidor, &args_cons[i]) != 0) {
            perror("pthread_create consumidor");
            return 1;
        }
    }
    for (i = 0; i < P; ++i) {
        args_prod[i] = i + 1;
        if (pthread_create(&hilos_prod[i], NULL, rutina_productor, &args_prod[i]) != 0) {
            perror("pthread_create productor");
            return 1;
        }
    }

    /* esperar productores */
    for (i = 0; i < P; ++i) pthread_join(hilos_prod[i], NULL);

    /* si modo finito, insertar poison pills */
    if (total_items > 0) {
        imprimir_seguro("[Main] productores terminaron. Insertando %d poison pills para consumidores.\n", C);
        for (i = 0; i < C; ++i) {
            elemento_t pill;
            pill.id = -1;
            pill.tipo_dispositivo = -1;
            pill.dato = 0;
            insertar_en_cola(&cola, pill);
        }
    }

    /* esperar consumidores */
    for (i = 0; i < C; ++i) pthread_join(hilos_cons[i], NULL);

    /* limpieza */
    for (i = 0; i < tipos_dispositivo; ++i) sem_destroy(&dispositivos[i]);
    free(dispositivos);
    free(unidades_dispositivo);
    cola_destruir(&cola);

    free(hilos_prod);
    free(hilos_cons);
    free(args_prod);
    free(args_cons);

    imprimir_seguro("[Main] terminado. producidos=%d, consumidos=%d\n", producidos, consumidos);

    if (bitacora) {
        fclose(bitacora);
        printf("Bitacora guardada en bitacora.txt\n");
    }

    return 0;
}

