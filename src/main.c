#include <stdio.h>

int main(void) {
    printf("SysPulse v0.1.0\n\n");

    int horas, minutos, segundos;
    double value;

    FILE *file = fopen("/proc/uptime", "r");

    if (file == NULL) {
        perror("Erro ao abrir /proc/uptime");
        return 1;
    }

    if (fscanf(file, "%lf", &value) != 1) {
        fprintf(stderr, "Erro ao ler o uptime.\n");
        fclose(file);
        return 1;
    }

    fclose(file);

    long total = (long) value;

    horas = total / 3600;
    minutos = (total / 60) % 60;
    segundos = total % 60;

    printf("System uptime: %02dh %02dm %02ds\n",
           horas, minutos, segundos);

    return 0;
}