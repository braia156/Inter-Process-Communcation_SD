#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdbool.h>

#define M 100000 // Total de itens a serem consumidos [cite: 29]

int *buffer;
int N;
int in = 0, out = 0;
int itens_consumidos = 0;
volatile bool continuar = true; 

sem_t s_mutex, s_empty, s_full;

int *log_ocupacao;
int log_idx = 0;
pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;

bool eh_primo(int n) {
    if (n <= 1) return false;
    for (int i = 2; i * i <= n; i++)
        if (n % i == 0) return false;
    return true;
}

void* produtor(void* arg) {
    while (continuar) {
        int item = (rand() % 10000000) + 1; 

        sem_wait(&s_empty); // Espera posição livre [cite: 27, 149]
        sem_wait(&s_mutex); // Trava o buffer (Região Crítica) [cite: 150, 449]

        buffer[in] = item;
        in = (in + 1) % N;

        pthread_mutex_lock(&log_lock);
        if (log_idx < M * 2) {
            int ocupacao = (in >= out) ? (in - out) : (N - (out - in));
            log_ocupacao[log_idx++] = ocupacao;
        }
        pthread_mutex_unlock(&log_lock);

        sem_post(&s_mutex); // Libera o buffer
        sem_post(&s_full);  // Sinaliza item disponível 
    }
    return NULL;
}

void* consumidor(void* arg) {
    while (1) {
        sem_wait(&s_full);  // Espera item disponível 
        sem_wait(&s_mutex); // Trava o buffer

        int item = buffer[out];
        out = (out + 1) % N;
        
        itens_consumidos++;
        bool terminar = (itens_consumidos >= M); 

        sem_post(&s_mutex);
        sem_post(&s_empty); 

        eh_primo(item); 

        if (terminar) {
            printf("[Consumidor] Meta de %d atingida. Encerrando...\n", M);
           if (terminar) {
                printf("[Consumidor] Meta atingida. Finalizando...\n");
                continuar = false; // Avisa todo mundo para parar
                return NULL;       // Sai da thread atual
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        printf("Uso: %s <N_buffer> <Np_produtores> <Nc_consumidores>\n", argv[0]);
        return 1;
    }

    N = atoi(argv[1]);
    int Np = atoi(argv[2]);
    int Nc = atoi(argv[3]);

    buffer = malloc(N * sizeof(int));
    log_ocupacao = malloc(M * 2 * sizeof(int)); // Espaço para o log

    sem_init(&s_mutex, 0, 1);
    sem_init(&s_empty, 0, N);
    sem_init(&s_full, 0, 0);

    pthread_t threads_p[Np], threads_c[Nc];
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start); 

    for (int i = 0; i < Np; i++) pthread_create(&threads_p[i], NULL, produtor, NULL);
    for (int i = 0; i < Nc; i++) pthread_create(&threads_c[i], NULL, consumidor, NULL);

    for (int i = 0; i < Nc; i++) pthread_join(threads_c[i], NULL);

    FILE *f = fopen("ocupacao.csv", "w");
    for (int i = 0; i < log_idx; i++) {
        fprintf(f, "%d\n", log_ocupacao[i]);
    }
    fclose(f);
    printf("Log de ocupação salvo em ocupacao.csv\n");

    return 0;
}