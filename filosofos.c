/*
 * Projeto de Sistemas Operacionais 2026/2 - Prof. Andre D'Amato
 * Exercicio 2: Jantar dos Filosofos com processos
 *
 * Alunos: Joao Vitor Prissao Oliveira e Joao Victor Silva de Lima
 * Video: https://youtu.be/hSMgGdatXO0
 *
 * Enunciado: 5 filosofos numa mesa redonda, com um garfo entre cada dois. Cada
 * um alterna entre pensar e comer, e para comer precisa dos dois garfos do lado.
 * Cada filosofo e um PROCESSO. Dois filosofos nao podem usar o mesmo garfo ao
 * mesmo tempo, nao pode ter condicao de corrida e tem que tratar o deadlock.
 * Usar memoria compartilhada, mutex e semaforos compartilhados.
 *
 * Partimos do philosophers.cpp da aula (11/11). La cada filosofo era uma Thread,
 * aqui virou um processo criado com fork:
 *     Semaphore chopstick[5]   ->  sem_t chopstick[5] na memoria compartilhada
 *     Mutex table              ->  pthread_mutex_t table na memoria compartilhada
 *     chopstick[i].p() / .v()  ->  p(&chopstick[i]) / v(&chopstick[i])
 *     phil[i]->join(&status)   ->  waitpid(pid[i], &status, 0)
 *
 * A mesa (o filosofo n usa os garfos n e n+1, o garfo 0 fica entre F4 e F0):
 *
 *                 F0
 *            g0        g1
 *         F4              F1
 *           g4          g2
 *             F3   g3   F2
 *
 * Deadlock: se todo mundo pegar primeiro o garfo da esquerda ao mesmo tempo, cada
 * um fica com um garfo na mao esperando o do vizinho para sempre (espera
 * circular). A solucao e a mesma do codigo da aula: o first/second faz cada um
 * pegar primeiro o garfo de MENOR numero. Os filosofos 0 a 3 pegam n e depois
 * n+1, mas o 4 pega o garfo 0 antes do 4. Assim o 4 e o 0 disputam primeiro o
 * garfo 0, quem perde fica esperando sem nenhum garfo na mao e o ciclo nao fecha.
 *
 * Compilar e rodar (Linux ou WSL):
 *     gcc -Wall filosofos.c -o filosofos -pthread
 *     ./filosofos
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <pthread.h>

#define FILOSOFOS 5

const int ITERATIONS = 5;      // quantas vezes cada filosofo come (igual a aula)

// o que fica na memoria compartilhada
struct mesa {
    sem_t chopstick[FILOSOFOS];   // um semaforo por garfo: 1 = na mesa, 0 = em uso
    pthread_mutex_t table;        // protege o estado e o comeu, e o printf
    char estado[FILOSOFOS + 1];   // P = pensando, F = com fome, C = comendo
    int comeu[FILOSOFOS];         // quantas vezes cada um ja comeu
};

key_t key;
int shmid;
struct mesa *mesa;

// mesmos nomes das classes Semaphore e Mutex da aula
void p(sem_t *s) { sem_wait(s); }
void v(sem_t *s) { sem_post(s); }
void lock(pthread_mutex_t *m) { pthread_mutex_lock(m); }
void unlock(pthread_mutex_t *m) { pthread_mutex_unlock(m); }

// muda o estado do filosofo n e mostra a mesa toda.
// o vetor estado e de todo mundo, entao so mexe nele com o table travado
// (senao da condicao de corrida e as linhas da tela saem misturadas)
void mostra(int n, char novo, const char *msg)
{
    lock(&mesa->table);
    mesa->estado[n] = novo;
    if (novo == 'C')
        mesa->comeu[n]++;
    printf("Philosopher %d %-15s mesa: %s\n", n, msg, mesa->estado);
    unlock(&mesa->table);
}

// pensar e comer so gastam tempo. Na aula era sleep(1), aqui sorteia um pouco
// para cada execucao sair numa ordem diferente
void pensar()
{
    usleep(300000 + rand() % 700000);
}

void comer(int n)
{
    mostra(n, 'C', "eating ...");
    usleep(300000 + rand() % 500000);
}

int philosopher(int n)
{
    int first = (n < 4) ? n : 0;       // igual a aula: 0..3 pegam primeiro o garfo n, o 4 pega o 0
    int second = (n < 4) ? n + 1 : 4;  // depois: 0..3 pegam o n+1, o 4 pega o 4

    for (int i = 0; i < ITERATIONS; i++) {
        pensar();

        mostra(n, 'F', "is hungry");
        p(&mesa->chopstick[first]);    // se o garfo estiver com o vizinho, dorme aqui
        p(&mesa->chopstick[second]);   // ate ele fazer o v()

        comer(n);

        // muda para P antes de soltar os garfos. Se fosse depois, o vizinho podia
        // pegar o garfo e aparecer comendo enquanto este ainda estava como C
        mostra(n, 'P', "release forks!");
        v(&mesa->chopstick[first]);
        v(&mesa->chopstick[second]);
    }

    return n;
}

int main()
{
    setbuf(stdout, NULL);   // printf sem buffer, para as linhas sairem na hora em que acontecem

    printf("The Dining-Philosophers Problem (com processos)\n");
    printf("P = pensando, F = com fome, C = comendo\n\n");

    // memoria compartilhada: chave, segmento e shmat
    key = ftok("/home", 'F');
    if (key == -1) {
        perror("ftok");
        exit(1);
    }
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

    // garfos: semaforos binarios que comecam em 1 (garfo na mesa).
    // pshared = 1 para valer entre processos (na classe Semaphore da aula era 0)
    for (int i = 0; i < FILOSOFOS; i++)
        sem_init(&mesa->chopstick[i], 1, 1);

    // mutex table, com o atributo para funcionar entre processos
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&mesa->table, &attr);

    // todo mundo comeca pensando
    for (int i = 0; i < FILOSOFOS; i++) {
        mesa->estado[i] = 'P';
        mesa->comeu[i] = 0;
    }
    mesa->estado[FILOSOFOS] = '\0';

    // um processo para cada filosofo
    int pid[FILOSOFOS];
    for (int i = 0; i < FILOSOFOS; i++) {
        pid[i] = fork();
        if (pid[i] == -1) {
            perror("fork");
            exit(1);
        }
        if (pid[i] == 0) {
            srand(getpid());
            int ret = philosopher(i);
            shmdt(mesa);
            exit(ret);     // devolve o proprio numero, como o "return n" da aula
        }
    }

    // o pai espera cada filosofo (no lugar do phil[i]->join(&status))
    int status;
    for (int i = 0; i < FILOSOFOS; i++) {
        waitpid(pid[i], &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) == i)
            printf("Philosopher %d went to heaven! (comeu %d vezes)\n", i, mesa->comeu[i]);
        else
            printf("Philosopher %d went to hell!\n", i);
    }

    // limpa e apaga o segmento
    for (int i = 0; i < FILOSOFOS; i++)
        sem_destroy(&mesa->chopstick[i]);
    pthread_mutex_destroy(&mesa->table);
    pthread_mutexattr_destroy(&attr);
    if (shmdt(mesa) == -1) {
        perror("shmdt");
        exit(1);
    }
    shmctl(shmid, IPC_RMID, NULL);

    return 0;
}
