# Vídeo, parte 1: abertura e Produtor-Consumidor

Quem grava: João Vitor (e depois junta as partes, edita e entrega). Duração: uns 2:30.

| Parte | Quem | Conteúdo | Tempo |
|---|---|---|---|
| 1 | João Vitor | abertura, a base (memória compartilhada, semáforo, mutex) e o produtor-consumidor | 0:00 a 2:30 |
| 2 | João Victor | jantar dos filósofos e o fechamento | 2:30 a 5:05 |

O professor aceita passar um pouco dos 5 minutos. O alvo é fechar entre 5:00 e 5:20.

## Antes de gravar

1. Rodar no WSL, dentro da pasta do projeto:
   ```bash
   gcc -Wall produtor_consumidor.c -o produtor_consumidor -pthread
   ./produtor_consumidor
   ```
   Se der `gcc: command not found`: `sudo apt update && sudo apt install build-essential`.
   Roda em uns 4 segundos. Confira se aparecem `buffer vazio, vai dormir`, `buffer cheio, vai dormir` e, no fim, `Produzidos: 12  Consumidos: 12  Buffer no final: [-----]`.
2. Ensaiar duas vezes com cronômetro. Passou de 2:45, pula as frases *(opcional)*.
3. Tela: só o `produtor_consumidor.c` aberto, Ctrl+B esconde a barra lateral, Ctrl + = duas vezes aumenta a fonte, terminal embaixo já no WSL com o programa compilado. Ctrl+G vai direto para uma linha.
4. Gravar com a Xbox Game Bar (Win+G liga o microfone, Win+Alt+R começa e para) ou o OBS. Pode gravar por blocos.

## Roteiro

### A. Abertura (0:00 a 0:20)

Tela: `produtor_consumidor.c`, linhas 1 a 11 (nomes e enunciado).

> Olá, professor. Eu sou o João Vitor Prissão Oliveira e, junto com o João Victor Silva de Lima, vamos apresentar o Produtor-Consumidor e o Jantar dos Filósofos em C, usando processos em vez de threads. Eu explico a base comum e o primeiro exercício, e o João Victor o segundo.

### B. A base: memória compartilhada, semáforo e mutex (0:20 a 0:50)

Tela: o `main`, linhas 147 a 183 (segmento, semáforos e mutex). Vá descendo enquanto fala.

> Com processos, cada fork faz uma cópia da memória, então uma variável de um processo não aparece nos outros. Por isso, antes dos forks, o pai cria um segmento de memória compartilhada, igual ao exercício da lista: ftok gera a chave, shmget cria o segmento e shmat conecta. Os filhos já nascem conectados. Lá dentro ficam o buffer, os semáforos, criados com pshared igual a um para valer entre processos, e o mutex, com o atributo PTHREAD_PROCESS_SHARED.

### C. As abstrações (0:50 a 1:20)

Tela: comentário do topo, linhas 13 a 27 (o código do slide e o que mudou). Depois a `struct compartilhado`, linhas 57 a 66.

> Os produtores e os consumidores são processos filhos, dois de cada. O buffer é um vetor circular de cinco posições com os índices in e out, como no slide. Só que o slide usava um counter com espera ocupada, que gasta processador e ainda tem condição de corrida no counter mais mais. Trocamos o counter por dois semáforos: vagas, que começa em cinco e conta os lugares livres, e itens, que começa em zero e conta os itens prontos. E o mutex deixa só um processo por vez no buffer.

### D. A sincronização (1:20 a 1:55)

Tela: `producer`, linhas 82 a 103. Quando chegar no consumidor, desça para as linhas 114 a 134.

> O produtor faz p de vagas. Se o buffer está cheio, vagas é zero e ele dorme ali, sem gastar processador. Depois faz lock, coloca o item na posição in, avança o in de forma circular, faz unlock e v de itens, que acorda um consumidor. O consumidor é o contrário: p de itens, lock, tira da posição out, unlock e v de vagas. *(opcional)* E o p vem antes do lock de propósito: se fosse depois, o produtor dormiria segurando o mutex, e ninguém conseguiria liberar uma vaga. Seria um deadlock.

### E. Execução (1:55 a 2:30)

Tela: terminal. Rode `./produtor_consumidor` e depois suba a saída apontando com o mouse.

> Rodando: aqui o consumidor achou o buffer vazio e dormiu. Aqui o buffer encheu e o produtor dormiu até alguém tirar um item. E o buffer é circular: depois da posição quatro volta para a zero. No fim o pai espera os filhos com wait, confere que os doze itens produzidos foram consumidos e o buffer terminou vazio, e apaga a memória compartilhada. Agora o João Victor explica o Jantar dos Filósofos.

## Depois: juntar, publicar e entregar

1. Pegar a parte 2 com o João Victor (como documento no WhatsApp ou pelo Drive, para não perder qualidade).
2. Montar parte 1 + parte 2, cortar erros e silêncios. Onde só o terminal roda sem fala, acelerar 1,5x a 2x.
3. Duração final entre 5:00 e 5:20. Exportar em 1080p, MP4.
4. Publicar no YouTube como **Não listado** (ou no Drive com "qualquer pessoa com o link"). Testar o link numa aba anônima.
5. Colar o link na linha 6 (`Video:`) dos dois `.c`, na pasta do projeto e no GitHub (e no `README.md`).
6. Moodle: enviar `produtor_consumidor.c` e `filosofos.c` já com o link. O `extras/demo_deadlock.c` não vai.
7. Antes de enviar: nomes no topo, link funcionando, os dois compilando.
