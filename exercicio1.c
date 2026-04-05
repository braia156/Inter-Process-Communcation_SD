#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // Contém as chamadas de sistema: pipe, fork, close [cite: 11, 16]
#include <string.h>
#include <stdbool.h>
#include <time.h>


bool eh_primo(int n) {
    if (n <= 1) return false;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Erro: Informe a quantidade de números (ex: %s 1000)\n", argv[0]);
        return 1;
    }

    int total_numeros = atoi(argv[1]); // Converte o texto do argumento para inteiro
    int pipe_fds[2];                  // Array para os descritores do Pipe (0=leitura, 1=escrita) [cite: 16]
    char buffer[20];                  // Buffer de tamanho fixo para as mensagens [cite: 18]

    if (pipe(pipe_fds) == -1) {
        perror("Falha ao criar o pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("Falha no fork");
        return 1;
    }

    if (pid > 0) { 

        close(pipe_fds[0]); 
        
        int n_atual = 1; 
        srand(time(NULL));

        printf("[PRODUTOR] Iniciando produção de %d números...\n", total_numeros);

        for (int i = 0; i < total_numeros; i++) {
            int delta = (rand() % 100) + 1;
            n_atual += delta;

            // snprintf: Converte o número para uma string de exatos 20 bytes 
            snprintf(buffer, 20, "%d", n_atual);
            write(pipe_fds[1], buffer, 20);
        }

        // FIM: Envia o número 0 para sinalizar o término ao consumidor
        snprintf(buffer, 20, "0");
        write(pipe_fds[1], buffer, 20);

        close(pipe_fds[1]); 
        printf("[PRODUTOR] Finalizado.\n");

    } else { 
        close(pipe_fds[1]); 
        printf("[CONSUMIDOR] Aguardando dados...\n");

        while (read(pipe_fds[0], buffer, 20) > 0) {
            
            int num_recebido = atoi(buffer); 
            if (num_recebido == 0) {
                break;
            }

            if (eh_primo(num_recebido)) {
                printf("[CONSUMIDOR] Recebido: %d -> É PRIMO!\n", num_recebido);
            } else {
                printf("[CONSUMIDOR] Recebido: %d -> Não é primo.\n", num_recebido);
            }
        }

        close(pipe_fds[0]); 
        printf("[CONSUMIDOR] Finalizado.\n");
    }

    return 0;
}