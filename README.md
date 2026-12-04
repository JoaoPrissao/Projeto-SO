# Projeto de SO 2026/2: programação concorrente com processos

Sistemas Operacionais (SOCO5A), UTFPR Apucarana, Prof. André D'Amato.
Dupla: João Vitor Prissão Oliveira e João Victor Silva de Lima.

Os dois problemas da lista do projeto, em C, usando processos (`fork`) no lugar de threads:

- `produtor_consumidor.c`: exercício 1. 2 produtores e 2 consumidores dividindo um buffer de 5 posições.
- `filosofos.c`: exercício 2. Jantar dos filósofos com 5 processos, sem deadlock.
- `extras/demo_deadlock.c`: não vai na entrega. É a versão errada dos filósofos, que trava, só para ver o deadlock.
- `video/`: roteiro de cada parte do vídeo.

Vídeo: (link quando publicar)

## Como rodar

Precisa de Linux. Serve o WSL (Ubuntu) ou o Codespaces do GitHub (botão verde **Code** > aba **Codespaces** > **Create codespace on main**, abre um VS Code com Linux no navegador).

```bash
gcc -Wall produtor_consumidor.c -o produtor_consumidor -pthread
./produtor_consumidor

gcc -Wall filosofos.c -o filosofos -pthread
./filosofos
```

O `-pthread` precisa estar lá porque `sem_init`, `sem_wait`, `sem_post` e `pthread_mutex_*` vêm da biblioteca pthread, mesmo sem nenhuma thread no programa. Se der `gcc: command not found` no Ubuntu: `sudo apt update && sudo apt install build-essential`.

Se parar um programa no meio com Ctrl+C, o segmento de memória compartilhada pode ficar sobrando: `ipcs -m` mostra e `ipcrm -m <shmid>` apaga.

## O que fizemos

Os dois partem do código da aula, como o enunciado pede.

**Produtor-consumidor.** Partimos do algoritmo do slide (buffer circular com `in`, `out` e um `counter`). O `counter` do slide tem condição de corrida e o `while (counter == N);` é espera ocupada, então trocamos ele por dois semáforos: `vagas` (começa em 5, lugares livres) e `itens` (começa em 0, itens prontos). Um mutex deixa só um processo por vez mexendo no buffer. O produtor faz `p(vagas)`, `lock`, coloca em `buf[in]`, `unlock`, `v(itens)`, e o consumidor faz o contrário. O `p()` vem antes do `lock()`: se fosse depois, o produtor dormiria com o buffer cheio segurando o mutex, e ninguém conseguiria tirar nada (deadlock).

**Filósofos.** Partimos do `philosophers.cpp` da aula (11/11). Cada `Thread` virou um processo, o `Semaphore chopstick[5]` virou `sem_t chopstick[5]` e o `Mutex table` virou um `pthread_mutex_t`. O mutex protege o vetor com o estado de cada filósofo e o `printf`. Para evitar o deadlock usamos o mesmo `first`/`second` da aula: cada um pega primeiro o garfo de menor número, então o filósofo 4 pega o garfo 0 antes do 4 e a espera circular não fecha.

Nos dois casos, como processos não enxergam a memória um do outro, tudo o que é dividido (buffer, índices, semáforos, mutex) fica numa `struct` dentro de um segmento de memória compartilhada (`ftok`, `shmget`, `shmat`), criado pelo pai antes dos `fork`. Os semáforos são criados com `pshared = 1` e o mutex com o atributo `PTHREAD_PROCESS_SHARED`, senão só valeriam entre threads.

## Vídeo (~5 min, em duas partes)

| Parte | Quem | O quê | Roteiro |
|---|---|---|---|
| 1 | João Vitor | abertura, a base (memória compartilhada, semáforo, mutex) e o produtor-consumidor | [video/PARTE_1_Joao_Vitor.md](video/PARTE_1_Joao_Vitor.md) |
| 2 | João Victor | jantar dos filósofos e o fechamento | [video/PARTE_2_Joao_Victor.md](video/PARTE_2_Joao_Victor.md) |

Cada um grava a sua parte e manda o arquivo para o João Vitor, que junta, edita e publica. Depois o link vai no topo dos dois `.c` (linha 6, `Video:`), aqui e no Moodle.
