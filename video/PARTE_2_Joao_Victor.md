# Vídeo, parte 2: Jantar dos Filósofos

Quem grava: João Victor. Duração: uns 2:30 (de 2:20 a 2:40 está ótimo).
Depois de gravar, manda o arquivo para o João Vitor, que junta com a parte 1, edita e entrega.

O professor pediu que o vídeo mostre três coisas: as construções usadas, as abstrações (aqui, filósofo e garfo) e como foram feitas a comunicação e a sincronização entre os processos. A parte 1 explica a base (memória compartilhada, semáforo e mutex) e o produtor-consumidor, e termina com o João Vitor dizendo "agora o João Victor explica o Jantar dos Filósofos". A sua começa daí. O vídeo inteiro pode passar um pouco dos 5 minutos, mas não muito.

## 1. Rodar o programa

Repositório: https://github.com/JoaoPrissao/Projeto-SO. O seu arquivo é o `filosofos.c`.

Se você tem WSL (Ubuntu), no terminal dele:

```bash
git clone https://github.com/JoaoPrissao/Projeto-SO.git
cd Projeto-SO
gcc -Wall filosofos.c -o filosofos -pthread
./filosofos
```

Se der `gcc: command not found`: `sudo apt update && sudo apt install build-essential`.

Sem WSL, dá para usar o Codespaces, que abre um VS Code com Linux no navegador (só precisa de conta no GitHub): na página do repositório, botão verde **Code** > aba **Codespaces** > **Create codespace on main**. No terminal de baixo, os mesmos `gcc` e `./filosofos`.

Ele roda por uns 10 segundos. Cada linha mostra quem fez o quê e a mesa inteira, por exemplo:

```
Philosopher 2 eating ...      mesa: PFCPF
```

P é pensando, F é com fome, C é comendo (a posição na palavra é o número do filósofo). No fim aparecem os cinco `went to heaven! (comeu 5 vezes)`.

## 2. Entender o código (uns 15 min)

1. O comentário do topo do `filosofos.c` (linhas 1 a 39): o enunciado, a tabela do que mudou em relação ao `philosophers.cpp` da aula, o desenho da mesa e como o deadlock foi evitado.
2. A função `philosopher` (linhas 99 a 121), que é o laço de cada filósofo.
3. A cola no fim deste arquivo.
4. Opcional, mas ajuda: rodar o `extras/demo_deadlock.c`, que é a versão errada. Ela trava de verdade; depois de 3 segundos o pai percebe e mata os filhos.
   ```bash
   gcc -Wall extras/demo_deadlock.c -o demo_deadlock -pthread
   ./demo_deadlock
   ```

## 3. Gravar

- Ensaie lendo o roteiro em voz alta duas vezes, com cronômetro. Passou de 2:45? Pule as frases marcadas com *(opcional)*. Não precisa decorar, pode ler, desde que o código esteja na tela.
- Tela: só o `filosofos.c` aberto, barra lateral escondida (Ctrl+B), fonte maior (Ctrl + = duas vezes) e o terminal embaixo (Ctrl + ') já com o programa compilado. Ctrl+G leva direto a uma linha.
- Ligue o "Não incomodar" do Windows e feche o WhatsApp Web.
- Para gravar: Xbox Game Bar (Win+G, liga o microfone no painel Capturar; Win+Alt+R começa e para) ou o OBS. 1080p, lugar silencioso.
- Pode gravar por blocos. Se errar uma frase, pare e repita a frase inteira, que o erro sai na edição. Deixe uns 2 segundos de silêncio no começo e no fim.
- Mande o arquivo como **documento** no WhatsApp ou pelo Drive. Como vídeo, o WhatsApp comprime e o código fica ilegível. Nome: `parte2_filosofos.mp4` (ou `parte2_blocoA.mp4`, `parte2_blocoB.mp4`... se gravar separado).

## Roteiro

Os tempos contam do começo da sua parte.

### A. Apresentação (0:00 a 0:18)

Tela: `filosofos.c`, linhas 21 a 27 (o desenho da mesa).

> Eu sou o João Victor Silva de Lima e vou apresentar o Jantar dos Filósofos. São cinco filósofos numa mesa redonda, com um garfo entre cada dois. Cada um alterna entre pensar e comer, e para comer precisa dos dois garfos do lado.

### B. Abstrações: filósofo, garfo e mesa (0:18 a 0:48)

Tela: linhas 14 a 19 (o que mudou em relação à aula) e depois a `struct mesa`, linhas 56 a 61. No fim da fala, desça para as linhas 147 a 156 (os garfos e o mutex sendo criados).

> Partimos do código da aula, que usava threads. Cada filósofo virou um processo filho, criado com fork. Cada garfo é um semáforo binário: vale um quando está na mesa e zero quando está em uso, igual ao vetor chopstick da aula. Os cinco semáforos ficam na memória compartilhada, criados com pshared igual a um para valer entre processos. E o mutex table protege o vetor com o estado de cada filósofo, que todos leem e escrevem. Sem ele, haveria condição de corrida.

### C. O deadlock e como evitamos (0:48 a 1:30)

Tela: linhas 29 a 34 (comentário do deadlock). Quando falar do filósofo quatro, vá para as linhas 101 e 102 (`first` e `second`).

> O risco aqui é o deadlock. Se todos pegarem o garfo da esquerda ao mesmo tempo, cada um fica com um garfo na mão esperando o do vizinho, para sempre. É a espera circular, uma das quatro condições do deadlock, junto com exclusão mútua, posse e espera e não preempção. Para quebrar o ciclo usamos a mesma ideia do código da aula: cada filósofo pega primeiro o garfo de menor número. O filósofo quatro usa os garfos quatro e zero, então pega o zero primeiro. Assim ele disputa o garfo zero com o filósofo zero, e quem perde espera sem segurar nenhum garfo. O ciclo nunca fecha.

### D. O laço do filósofo (1:30 a 1:57)

Tela: linhas 104 a 120 (o `for` da `philosopher`). No fim, mostre a linha 177 (`exit(ret)`) e a 184 (`waitpid`).

> No laço, o filósofo pensa, fica com fome e faz p no primeiro garfo e depois no segundo. Se algum estiver com o vizinho, ele dorme ali até o vizinho devolver. Come, volta a pensar e devolve os garfos com v, o que acorda quem estava esperando. Toda mudança de estado passa pelo mutex. *(opcional)* No fim, o processo sai com exit do próprio número, e o pai confere no waitpid, como o "went to heaven" da aula.

### E. Execução e fechamento (1:57 a 2:35)

Tela: terminal. Rode `./filosofos` no começo do bloco e vá falando enquanto roda. Quando acabar, suba a saída até uma linha com vários F e depois volte para o fim.

> Rodando, cada linha mostra a mesa inteira. Aqui vários filósofos estão com fome ao mesmo tempo, que é justamente a situação perigosa, e ninguém trava. Nunca aparecem dois vizinhos comendo juntos, e no fim os cinco foram para o céu, com cinco refeições cada. Então, nos dois exercícios usamos processos, memória compartilhada e semáforos e mutex compartilhados, sem condição de corrida e sem deadlock. Obrigado.

## Cola

- **fork**: cria uma cópia do processo. Devolve 0 no filho e o PID do filho no pai. Depois dele, cada um tem as suas próprias variáveis.
- **Memória compartilhada**: como um processo não vê a memória do outro, o pai cria um segmento (`ftok`, `shmget`, `shmat`) antes dos `fork`, e os filhos já nascem conectados nele. No fim, `shmdt` desconecta e `shmctl(..., IPC_RMID, ...)` apaga.
- **Semáforo**: um contador com fila de espera. `p()` (`sem_wait`) pega uma ficha e, se não tiver, o processo dorme. `v()` (`sem_post`) devolve a ficha e acorda quem estava esperando. Os nomes `p` e `v` são os mesmos da classe `Semaphore` da aula.
- **Semáforo binário**: só vale 0 ou 1. É o garfo (1 na mesa, 0 em uso).
- **`sem_init(&s, 1, 1)`**: o segundo argumento (`pshared`) igual a 1 faz o semáforo valer entre processos. Na classe da aula ele era 0, que só serve para threads. O terceiro é o valor inicial.
- **Mutex**: a chave da sala, como no slide. `lock` pega (se estiver com outro, espera) e `unlock` devolve. Para funcionar entre processos, ele é criado com o atributo `PTHREAD_PROCESS_SHARED`.
- **Condição de corrida**: quando o resultado depende da ordem em que os processos rodam, porque dois mexem no mesmo dado ao mesmo tempo.
- **Deadlock**: processos bloqueados para sempre, cada um esperando algo que outro segura. Precisa das 4 condições juntas: exclusão mútua, posse e espera, não preempção e espera circular. A gente quebra a espera circular.

### Se o professor perguntar

- *Por que o filósofo 4 é diferente?* Os garfos dele são o 4 e o 0. Pela regra do menor primeiro, ele pega o 0 antes. Aí ele disputa o garfo 0 com o filósofo 0 logo de cara, e quem perde espera de mão vazia.
- *Por que muda o estado para P antes de soltar os garfos?* Se mudasse depois, o vizinho podia pegar o garfo e aparecer comendo enquanto este ainda estava marcado como comendo.
- *Algum filósofo pode ficar sem comer para sempre?* Em teoria pode (starvation). A solução evita deadlock, não garante justiça. Na prática todos comem as 5 vezes.
- *Tem outras soluções?* Sim. Um "garçom" (um semáforo começando em 4, assim só 4 tentam comer ao mesmo tempo) ou pegar os dois garfos de uma vez dentro de um mutex. Todas quebram uma das 4 condições.
- *O que é o `demo_deadlock.c`?* A versão errada, em que todos pegam a esquerda primeiro. Ela sempre trava; o pai espera 3 segundos, vê que ninguém comeu e mata os filhos com `kill`. Não vai na entrega.
