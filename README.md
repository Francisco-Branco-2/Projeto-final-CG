# BikeTrail — Serra da Estrela

Simulação de downhill em C++17 e OpenGL. O ciclista segue o trilho automaticamente. O utilizador controla a velocidade, o sentido e a câmara. O relevo parte do mapa de altitudes da Torre e é adaptado em memória para criar a descida e as bermas.

## Dependências

É necessária uma sessão gráfica com OpenGL 3.3 ou superior. Os modelos, as texturas e o mapa de altitudes já estão convertidos.

No Fedora, instala as dependências uma vez.

```bash
sudo dnf install git make gcc-c++ glew-devel glfw-devel glm-devel libglvnd-devel
```

Em Ubuntu ou Debian, usa os pacotes equivalentes.

```bash
sudo apt update
sudo apt install git build-essential libglew-dev libglfw3-dev libglm-dev libgl-dev
```

## Compilar e jogar

Para obter uma nova cópia e abrir a simulação, executa estes comandos.

```bash
git clone https://github.com/Francisco-Branco-2/Projeto-final-CG.git
cd Projeto-final-CG
make
```

Se já tens o projeto, abre o terminal na pasta que contém o Makefile e executa apenas `make`. A janela abre em primeira pessoa com a bicicleta parada. Mantém W premido para arrancar.

```bash
make all     # Compilar sem abrir a janela
make run     # Compilar se necessário e executar
make clean   # Remover a pasta build
make -j4     # Compilar em paralelo e executar
```

## Teclado

| Tecla | Função |
| --- | --- |
| W ou ↑ | Acelerar para a frente ou travar durante o recuo; pedalar enquanto pressionada. |
| S ou ↓ | Travar durante o avanço ou recuar a partir da posição de repouso. |
| A ou ← / D ou → | Virar a roda dianteira e curvar para a esquerda/direita enquanto avança. |
| W e S em simultâneo | Travar até parar. |
| Espaço | Pausar ou retomar. |
| R | Voltar à partida, com velocidade zero e sem pausa. |
| C | Alternar entre primeira pessoa e terceira pessoa atrás do ciclista. Também sai da vista aérea. |
| M | Mostrar a vista aérea ou regressar à câmara anterior. |
| B | Ativar ou desativar a oscilação da cabeça em primeira pessoa. |
| N | Alternar entre o modo diurno e o modo noturno. |
| L | Ligar ou desligar a lanterna no modo noturno. |
| Esc | Fechar a simulação. |

Ao largar W e S, a bicicleta abranda gradualmente. Para inverter o sentido, trava até parar, larga a tecla e volta a premi-la.
Ao largar W/↑, os pedais param na posição atual, embora as rodas continuem a girar por inércia.
O movimento acelera progressivamente, abranda por resistência ao rolamento e trava mais depressa com S/↓. O limite é 6,5 unidades de mundo por segundo para a frente e 1,5 em recuo.
A direção desloca a bicicleta gradualmente, apenas enquanto se move, e permanece limitada à largura do trilho.
No modo noturno, N ativa uma lanterna posicionada aproximadamente no capacete do ciclista. A luz aponta para a frente da bicicleta, ilumina o terreno e os modelos dentro de um cone e perde intensidade com a distância.
No modo noturno, L liga ou desliga a lanterna independentemente do ambiente.
A descida começa numa cabine vermelha com rampa e termina na faixa axadrezada sob a tenda vermelha. Se a bicicleta parar ao tocar numa árvore ou num apoio, recua e ajusta a direção.
Ao carregar em W/↑ pela primeira vez, começa o cronómetro da corrida; o tempo aparece no terminal ao cruzar a chegada.
Na vista em terceira pessoa, o FOV aumenta gradualmente com a velocidade. A conversão adotada usa 1 unidade do mundo = 1 metro, pelo que 6,5 unidades/s correspondem a 23,4 km/h.

### Créditos

- [Full-Suspension Mountain Bike](https://vinish.dev/free-3d-models/premium-bicycles) por [vinish.dev](https://vinish.dev/free-3d-models/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Selim ajustado, animação de rodas e pedais adaptada, materiais convertidos e montagem com piloto.
- [Motocross Rider Character](https://mint.gg/free-3d-models/motocross-rider-character) da Mint, CC0 1.0. Esqueleto, pesos, luvas e animação criados para o projeto.
- Altimetria da Torre, MDT 10 m da Direção-Geral do Território. O trajeto é uma spline criada para a simulação.
