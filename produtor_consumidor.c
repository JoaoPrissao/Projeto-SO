/*
 * Projeto de Sistemas Operacionais 2026/2 - Prof. Andre D'Amato
 * Exercicio 1: Produtor-Consumidor com processos
 *
 * Alunos: Joao Vitor Prissao Oliveira e Joao Victor Silva de Lima
 * Video: https://youtu.be/hSMgGdatXO0
 *
 * Enunciado: os produtores e os consumidores sao PROCESSOS que dividem um buffer
 * de tamanho limitado. O produtor nao pode colocar com o buffer cheio, o
 * consumidor nao pode tirar com o buffer vazio e so um processo por vez pode
 * mexer no buffer. Usar memoria compartilhada, mutex e semaforos compartilhados.
 *
 * Partimos do produtor/consumidor do slide (o mesmo do exercicio 4 da lista 2):
 *
 *     produtor                      consumidor
 *     while (counter == N);         while (counter == 0);
 *     buf[in] = produce();          consume(buf[out]);
 *     in = ++in % N;                out = ++out % N;
 *     counter++;                    counter--;
 *
 * O problema do slide e o counter: o counter++ e o counter-- nao sao atomicos
 * (load, inc, store), entao da condicao de corrida, e o while(counter == N); fica
 * gastando CPU so esperando (espera ocupada). Trocamos o counter por dois
 * semaforos e colocamos um mutex no buffer:
 *     vagas -> lugares livres no buffer, comeca em N
 *     itens -> itens prontos no buffer, comeca em 0
 *     mutex -> so um processo por vez na secao critica
 *
 * Como sao processos, depois do fork cada um tem a sua propria memoria. Por isso
 * o buffer, o in, o out, os semaforos e o mutex ficam num segmento de memoria
 * compartilhada que o pai cria antes de fazer os fork.
 *
 * Compilar e rodar (Linux ou WSL):
 *     gcc -Wall produtor_consumidor.c -o produtor_consumidor -pthread
 *     ./produtor_consumidor
 * Se parar no meio com Ctrl+C e o segmento sobrar: ipcs -m e ipcrm -m <id>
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

#define N 5              // tamanho do buffer, igual ao slide
#define PRODUTORES 2
#define CONSUMIDORES 2

const int REP = 6;       // quantos itens cada produtor faz

// tudo que os processos precisam enxergar juntos fica nessa struct,
// e a struct inteira fica dentro da memoria compartilhada
struct compartilhado {
    char buf[N + 1];     // o buffer (o +1 e para o '\0', assim da para imprimir com %s)
    int in;              // onde o proximo produtor coloca
    int out;             // de onde o proximo consumidor tira
    sem_t vagas;
    sem_t itens;
    pthread_mutex_t mutex;
    int produzidos;      // so para conferir no final
    int consumidos;
};

key_t key;
int shmid;
struct compartilhado *shm;

// mesmos nomes das classes Semaphore (p/v) e Mutex (lock/unlock) da aula
void p(sem_t *s) { sem_wait(s); }
void v(sem_t *s) { sem_post(s); }
void lock(pthread_mutex_t *m) { pthread_mutex_lock(m); }
void unlock(pthread_mutex_t *m) { pthread_mutex_unlock(m); }

void producer(int n)
{
    printf("Producer %d was born! (pid %d)\n", n, getpid());

    for (int i = 0; i < REP; i++) {
        char item = 'a' + (n - 1) * REP + i;   // produtor 1 faz de 'a' a 'f', o 2 de 'g' a 'l'
        usleep(rand() % 200000);               // tempo para "produzir"

        // so para aparecer na tela quando o buffer enche
        // (o operator int() da classe Semaphore da aula tambem usa o sem_getvalue)
        int valor;
        sem_getvalue(&shm->vagas, &valor);
        if (valor == 0)
            printf("Producer %d: buffer cheio, vai dormir no p(vagas)\n", n);

        p(&shm->vagas);         // espera uma vaga. no slide: while (counter == N);

        lock(&shm->mutex);      // entra na secao critica
        shm->buf[shm->in] = item;
        printf("Producer %d stored... %c\tbuffer [%s]\n", n, item, shm->buf);
        shm->in = (shm->in + 1) % N;   // o "in = ++in % N" do slide da warning no gcc
        shm->produzidos++;
        unlock(&shm->mutex);    // sai da secao critica

        v(&shm->itens);         // tem mais um item. no slide: counter++;
    }
}

void consumer(int n)
{
    printf("Consumer %d was born! (pid %d)\n", n, getpid());

    // cada consumidor tira a mesma quantidade, entao a conta tem que dar certinho
    // (se sobrasse item, algum consumidor ia ficar esperando para sempre)
    int quantos = PRODUTORES * REP / CONSUMIDORES;

    for (int i = 0; i < quantos; i++) {
        int valor;
        sem_getvalue(&shm->itens, &valor);
        if (valor == 0)
            printf("Consumer %d: buffer vazio, vai dormir no p(itens)\n", n);

        p(&shm->itens);         // espera ter item. no slide: while (counter == 0);

        lock(&shm->mutex);
        char dado = shm->buf[shm->out];
        shm->buf[shm->out] = '-';
        printf("Consumer %d consumed... %c\tbuffer [%s]\n", n, dado, shm->buf);
        shm->out = (shm->out + 1) % N;
        shm->consumidos++;
        unlock(&shm->mutex);

        v(&shm->vagas);         // abriu uma vaga. no slide: counter--;

        // consumir demora mais que produzir, assim o buffer chega a encher
        usleep(200000 + rand() % 600000);
    }
}

int main()
{
    // tira o buffer do printf: cada printf vai direto para a tela. Sem isso, com a
    // saida num arquivo ou pipe, cada filho so escrevia tudo quando terminava
    setbuf(stdout, NULL);

    printf("The Producer x Consumer Problem (com processos)\n");
    printf("%d produtores, %d consumidores, buffer de %d posicoes\n\n",
           PRODUTORES, CONSUMIDORES, N);

    // 1) chave, segmento e shmat, igual ao exercicio de memoria compartilhada da lista 2
    key = ftok("/home", 'P');
    if (key == -1) {
        perror("ftok");
        exit(1);
    }
    shmid = shmget(key, sizeof(struct compartilhado), 0644 | IPC_CREAT);
    if (shmid == -1) {
        perror("shmget");
        exit(1);
    }
    shm = shmat(shmid, (void *)0, 0);
    if (shm == (void *)-1) {
        perror("shmat");
        exit(1);
    }

    // 2) buffer comeca vazio ('-' = lugar livre)
    for (int i = 0; i < N; i++)
        shm->buf[i] = '-';
    shm->buf[N] = '\0';
    shm->in = 0;
    shm->out = 0;
    shm->produzidos = 0;
    shm->consumidos = 0;

    // 3) semaforos. O segundo argumento (pshared) = 1 faz o semaforo valer entre
    //    PROCESSOS. Na classe Semaphore da aula ele e 0, que so serve para threads.
    sem_init(&shm->vagas, 1, N);   // N lugares livres
    sem_init(&shm->itens, 1, 0);   // nenhum item ainda

    // 4) mutex. Normalmente o pthread_mutex so vale entre threads, com o atributo
    //    PTHREAD_PROCESS_SHARED ele funciona entre processos (por isso esta na shm)
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&shm->mutex, &attr);

    // 5) cria os filhos
    for (int i = 1; i <= PRODUTORES; i++) {
        int pid = fork();
        if (pid == -1) {
            perror("fork");
            exit(1);
        }
        if (pid == 0) {          // filho vira produtor
            srand(getpid());     // cada processo com um sorteio diferente
            producer(i);
            shmdt(shm);
            exit(0);             // sem esse exit o filho voltava para o for e criava mais processos
        }
    }

    for (int i = 1; i <= CONSUMIDORES; i++) {
        int pid = fork();
        if (pid == -1) {
            perror("fork");
            exit(1);
        }
        if (pid == 0) {          // filho vira consumidor
            srand(getpid());
            consumer(i);
            shmdt(shm);
            exit(0);
        }
    }

    // 6) o pai espera todos os filhos
    for (int i = 0; i < PRODUTORES + CONSUMIDORES; i++)
        wait(NULL);

    printf("\nProduzidos: %d  Consumidos: %d  Buffer no final: [%s]\n",
           shm->produzidos, shm->consumidos, shm->buf);

    // 7) so o pai limpa, e so depois que nenhum filho usa mais nada
    sem_destroy(&shm->vagas);
    sem_destroy(&shm->itens);
    pthread_mutex_destroy(&shm->mutex);
    pthread_mutexattr_destroy(&attr);
    if (shmdt(shm) == -1) {
        perror("shmdt");
        exit(1);
    }
    shmctl(shmid, IPC_RMID, NULL);   // apaga o segmento

    return 0;
}
