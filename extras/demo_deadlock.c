/*
 * extras/demo_deadlock.c  (NAO faz parte da entrega)
 *
 * Versao ERRADA do jantar dos filosofos, so para ver o deadlock acontecer.
 * Aqui todo filosofo pega primeiro o garfo da esquerda (n) e depois o da direita
 * ((n+1) % 5). Coloquei um sleep(1) entre os dois garfos para todo mundo pegar o
 * primeiro ao mesmo tempo, e ai ninguem consegue o segundo:
 *
 *     F0 tem o g0 e espera o g1 (que esta com o F1)
 *     F1 tem o g1 e espera o g2 (que esta com o F2)
 *     ...
 *     F4 tem o g4 e espera o g0 (que esta com o F0)  -> fechou o ciclo
 *
 * Estao as 4 condicoes do slide: exclusao mutua (o garfo e de um por vez), posse
 * e espera (ninguem solta o garfo que ja tem), nao preempcao (ninguem tira o
 * garfo do outro) e espera circular.
 *
 * Para nao ficar travado para sempre, o pai espera 3 segundos e, se ninguem
 * comeu, mata os filosofos com kill (e a "deteccao e recuperacao" do slide).
 * No filosofos.c isso nao acontece porque o filosofo 4 pega os garfos na ordem
 * contraria (first/second).
 *
 * Compilar e rodar:
 *     gcc -Wall demo_deadlock.c -o demo_deadlock -pthread
 *     ./demo_deadlock
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <pthread.h>

#define FILOSOFOS 5

struct mesa {
    sem_t chopstick[FILOSOFOS];
    pthread_mutex_t table;
    int comeram;                // quantos conseguiram comer
};

key_t key;
int shmid;
struct mesa *mesa;

void p(sem_t *s) { sem_wait(s); }
void v(sem_t *s) { sem_post(s); }

int philosopher(int n)
{
    int esquerda = n;
    int direita = (n + 1) % FILOSOFOS;

    p(&mesa->chopstick[esquerda]);
    printf("Philosopher %d pegou o garfo %d, agora quer o %d\n", n, esquerda, direita);

    sleep(1);                       // da tempo de todo mundo pegar o primeiro garfo

    p(&mesa->chopstick[direita]);   // todos ficam presos aqui
    printf("Philosopher %d eating ...\n", n);

    pthread_mutex_lock(&mesa->table);
    mesa->comeram++;
    pthread_mutex_unlock(&mesa->table);

    v(&mesa->chopstick[direita]);
    v(&mesa->chopstick[esquerda]);
    return n;
}

int main()
{
    setbuf(stdout, NULL);   // sem buffer: o kill mata o filho antes dele esvaziar o printf
    printf("Jantar dos filosofos SEM tratar o deadlock\n\n");

    key = ftok("/home", 'D');
    shmid = shmget(key, sizeof(struct mesa), 0644 | IPC_CREAT);
    if (shmid == -1) {
        perror("shmget");
        exit(1);
    }
    mesa = shmat(shmid, (void *)0, 0);
    if (mesa == (void *)-1) {
        perror("shmat");
        exit(1);
    }

    for (int i = 0; i < FILOSOFOS; i++)
        sem_init(&mesa->chopstick[i], 1, 1);
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&mesa->table, &attr);
    mesa->comeram = 0;

    int pid[FILOSOFOS];
    for (int i = 0; i < FILOSOFOS; i++) {
        pid[i] = fork();
        if (pid[i] == 0) {
            int ret = philosopher(i);
            shmdt(mesa);
            exit(ret);
        }
    }

    // espera 3 s e olha se alguem comeu
    sleep(3);
    pthread_mutex_lock(&mesa->table);
    int comeram = mesa->comeram;
    pthread_mutex_unlock(&mesa->table);

    if (comeram == 0) {
        printf("\nDEADLOCK: cada um tem um garfo e espera o do vizinho, ninguem come.\n");
        printf("O pai vai matar os filosofos (kill) para o programa terminar.\n\n");
        for (int i = 0; i < FILOSOFOS; i++)
            kill(pid[i], SIGKILL);
    }

    int status;
    for (int i = 0; i < FILOSOFOS; i++) {
        waitpid(pid[i], &status, 0);
        if (WIFSIGNALED(status))
            printf("Philosopher %d foi morto pelo sinal %d\n", i, WTERMSIG(status));
        else
            printf("Philosopher %d terminou normal\n", i);
    }

    for (int i = 0; i < FILOSOFOS; i++)
        sem_destroy(&mesa->chopstick[i]);
    pthread_mutex_destroy(&mesa->table);
    shmdt(mesa);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}
