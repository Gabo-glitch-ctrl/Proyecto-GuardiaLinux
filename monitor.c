#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

// Variables compartidas protegidas por Mutex
double uso_cpu = 0.0;
double uso_ram = 0.0;
int alerta_activa = 0;
pthread_mutex_t lock;

// Función para leer uso de CPU desde /proc/stat
double leer_cpu() {
    FILE *fp;
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
    unsigned long long total1, idle1, total2, idle2;

    fp = fopen("/proc/stat", "r");
    if (!fp) return 0.0;
    fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
           &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
    fclose(fp);
    idle1 = idle + iowait;
    total1 = user + nice + system + idle + iowait + irq + softirq + steal;

    usleep(500000); // Espera 0.5 segundos para comparar

    fp = fopen("/proc/stat", "r");
    if (!fp) return 0.0;
    fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
           &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
    fclose(fp);
    idle2 = idle + iowait;
    total2 = user + nice + system + idle + iowait + irq + softirq + steal;

    double total_diff = (double)(total2 - total1);
    double idle_diff = (double)(idle2 - idle1);

    if (total_diff == 0) return 0.0;
    return ((total_diff - idle_diff) / total_diff) * 100.0;
}

// Función para leer uso de RAM desde /proc/meminfo
double leer_ram() {
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) return 0.0;

    char etiqueta[64];
    unsigned long valor;
    unsigned long mem_total = 0, mem_disponible = 0;

    while (fscanf(fp, "%63s %lu kB", etiqueta, &valor) == 2) {
        if (strcmp(etiqueta, "MemTotal:") == 0) mem_total = valor;
        if (strcmp(etiqueta, "MemAvailable:") == 0) {
            mem_disponible = valor;
            break;
        }
    }
    fclose(fp);

    if (mem_total == 0) return 0.0;
    return ((double)(mem_total - mem_disponible) / mem_total) * 100.0;
}

// HILO 1: Recolecta métricas del Kernel
void* hilo_recolector(void* arg) {
    while (1) {
        double cpu = leer_cpu();
        double ram = leer_ram();

        pthread_mutex_lock(&lock);
        uso_cpu = cpu;
        uso_ram = ram;
        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}

// Función auxiliar para dibujar barras visuales
void dibujar_barra(double porcentaje) {
    int barras = (int)(porcentaje / 5.0); // 20 bloques = 100%
    printf("[");
    for (int i = 0; i < 20; i++) {
        if (i < barras) printf("#");
        else printf(" ");
    }
    printf("] %.1f%%\n", porcentaje);
}

// HILO 2: Interfaz visual y disparo de respaldo
void* hilo_interfaz(void* arg) {
    while (1) {
        pthread_mutex_lock(&lock);
        double cpu = uso_cpu;
        double ram = uso_ram;
        pthread_mutex_unlock(&lock);

        system("clear");
        printf("==============================================\n");
        printf("      🛡️  GUARDIA LINUX - MONITOR EN VIVO     \n");
        printf("==============================================\n\n");

        // Mostrar CPU con colores ANSI (Verde normal, Rojo >= 75%)
        if (cpu >= 75.0) printf("\033[1;31mCPU : ");
        else printf("\033[1;32mCPU : ");
        dibujar_barra(cpu);
        printf("\033[0m");

        // Mostrar RAM
        if (ram >= 80.0) printf("\033[1;31mRAM : ");
        else printf("\033[1;32mRAM : ");
        dibujar_barra(ram);
        printf("\033[0m\n");

        // Lógica de emergencia: dispara backup.sh si hay sobrecarga
        if (cpu >= 75.0 || ram >= 80.0) {
            printf("\033[1;31m[!] ALERTA CRITICA: Sobrecarga detectada.\033[0m\n");
            if (!alerta_activa) {
                printf("[*] Ejecutando respaldo de emergencia...\n");
                system("./backup.sh");
                alerta_activa = 1;
            } else {
                printf("[*] Respaldo de emergencia ya asegurado.\n");
            }
        } else {
            printf("\033[1;32m[OK] Sistema estable y operando con normalidad.\033[0m\n");
            alerta_activa = 0;
        }

        printf("\nPresiona Ctrl+C para salir del monitor.\n");
        sleep(1);
    }
    return NULL;
}

int main() {
    pthread_t t1, t2;
    pthread_mutex_init(&lock, NULL);

    pthread_create(&t1, NULL, hilo_recolector, NULL);
    pthread_create(&t2, NULL, hilo_interfaz, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_mutex_destroy(&lock);
    return 0;
}
