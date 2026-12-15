#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

void consumir_cpu() {
    double x = 0.0001;
    while (1) {
        x += 0.0001;
        if (x > 1000000.0) x = 0.0001;
    }
}

int main() {
    int num_procesos = 16;
    pid_t pids[16];

    printf("=== SIMULADOR DE CARGA (GUARDIA LINUX) ===\n");
    printf("Proceso Padre PID: %d\n\n", getpid());

    for (int i = 0; i < num_procesos; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("Error al crear proceso");
            exit(1);
        } else if (pid == 0) {
            printf("[HIJO %d] Iniciado con PID: %d (Consumiendo CPU...)\n", i + 1, getpid());
            consumir_cpu();
            exit(0);
        } else {
            pids[i] = pid;
        }
    }

    printf("\nCarga generada. Presiona ENTER para detener todos los procesos hijos...\n");
    getchar();

    for (int i = 0; i < num_procesos; i++) {
        kill(pids[i], SIGTERM);
        printf("Señal SIGTERM enviada al proceso PID: %d\n", pids[i]);
    }

    for (int i = 0; i < num_procesos; i++) {
        wait(NULL);
    }

    printf("\nTodos los procesos detenidos. Sistema estabilizado.\n");
    return 0;
}
