<div align="center">

<img src="docs/banner.png" alt="TamaPoke na tela redonda: relógio em repouso, ficha do bichinho, o pátio (tela principal), capa de região da Pokédex e loja" width="100%">

# TamaPoke with Chess

Um bichinho Pokémon tranquilo que vive de partidas reais no **chess.com**.<br>
Jogue xadrez, ganhe pontos e gaste-os em doces, ovos e poções para um companheiro que cresce ao longo dos dias<br>
num pequeno pátio de pixels, com amigos da sua fazenda, ovos que eclodem no seu próprio tempo e um lugar novo para visitar todas as manhãs.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#por-que-este-projeto)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=pt)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#em-números)
[![Quadros de animação](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#em-números)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[Pontos do chess.com](#por-que-este-projeto)** · **[Em números](#em-números)** · **[Diferenças](#diferenças-do-original)** · **[Hardware](#hardware)** · **[Caixa](#caixa-impressa-em-3d)** · **[Compilar e gravar](#compilar-e-gravar)** · **[Como jogar](#como-jogar)**

[English](README.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · **Português** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/?lang=pt#build"><img src="docs/demo.gif" alt="A placa real na sua caixa, sobre uma mesa: uma noite de Natal com neve no quintal, e o bichinho ganha um petisco" width="360"></a>

</div>

**[Site](https://mu-muu.github.io/TamaPoke/?lang=pt)**: choque um ovo, tente um problema de xadrez e dispute uma corrida no navegador, e veja um [vídeo da placa real](https://mu-muu.github.io/TamaPoke/?lang=pt#build). É novo no jogo? Leia o **[guia do jogador](https://mu-muu.github.io/TamaPoke/guide/?lang=pt)**.

**[Instale a partir do navegador](https://mu-muu.github.io/TamaPoke/web/?lang=pt)** (Chrome ou Edge num computador, sem precisar de Arduino).

Um bichinho virtual Pokémon para a **Waveshare ESP32-S3-Touch-AMOLED-1.75** (AMOLED
redondo de 466×466 com toque). Começou a partir de
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 e desde então
evoluiu de forma independente, como uma simulação de vida mais lenta e tranquila: todas as **1025** espécies, uma interface em **onze
idiomas**, sem batalhas, e um bichinho que cresce ao longo dos dias num pátio só
seu, onde amigos da sua fazenda vêm brincar, ovos eclodem e começam viagens.

> [!IMPORTANT]
> **Apenas para uso pessoal.** Pode montá-lo e jogar com ele. Não é permitido vendê-lo,
> vender placas ou kits que o executem, cobrar para instalá-lo nem distribuir
> versões modificadas. O código é CC BY-NC-ND 4.0; os sprites vêm
> do PMD SpriteCollab (CC BY-NC 4.0). Pokémon é © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; este projeto não é afiliado nem
> endossado por eles. Veja [Créditos](#créditos) e [Licença](#licença).

## Em números

| | |
|---|---|
| **1.025** | Pokémon na Pokédex, de nove regiões. 983 deles são animados e podem ser criados. |
| **97.162** | quadros de animação em 16.098 animações: andando, dormindo, comendo, pulando… Tudo desenhado pelos artistas do [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | formas brilhantes e formas Mega |
| **201** | lugares para viajar, em mapas originais de pixel art. Entardecer, noite, chuva e inverno dão a eles 1.275 visuais diferentes. |
| **72** | ginásios, mais uma Elite dos 4 e um Campeão em cada uma das nove regiões |
| **11** | provas esportivas, 13 feriados e 15 medalhas |
| **11** | idiomas, com 696 textos na tela em cada um |
| **1.325** | testes automatizados que verificam as regras do jogo |

Contado por script a partir dos arquivos da versão 2026.12.31. Os outros 42 Pokémon ainda não têm
sprites animados: só têm número e nome na Pokédex.

## Por que este projeto

Fiz isto para a minha filha. Ela adora xadrez, mas, como qualquer criança, às vezes
perde a vontade de treinar. Por isso este bichinho vive do xadrez: as partidas que ela joga no
chess.com valem pontos, e os pontos compram doces, poções, ovos e
acessórios para o seu companheiro.

**Jogue no chess.com → a placa sincroniza todas as noites → os pontos compram doces, ovos e
poções → na manhã seguinte o bichinho festeja as partidas de ontem.**

- Só contam partidas reais: partidas com 10+ minutos de tempo base, ou partidas diárias.
  Blitz, bullet e partidas contra bots não contam. Uma vitória dá 10 pontos, um empate 7
  e uma derrota 5 (uma partida perdida ensina tanto quanto uma ganha), e novos recordes
  pessoais (rating, táticas, Puzzle Rush) dão bônus, por isso treinar compensa.
- Todo o resto dá apenas alguns pontos (passos, uma pequena colheita
  da fazenda), por isso o xadrez é sempre a principal forma de ganhar.
- Os cuidados básicos (comida, brincadeira, banho, sono) são sempre grátis. Não jogar xadrez nunca
  prejudica o bichinho; jogar só torna a vida dele mais rica.
- A placa sincroniza uma vez por noite, e no dia seguinte o bichinho festeja as
  partidas de ontem ("Você ganhou 3 jogos!").
- Só lê os dados públicos do chess.com de uma única conta (a
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  sem login, sem senha, e nada é publicado no chess.com.
- O nome da conta vai na página de configuração Wi-Fi da placa (veja [Wi-Fi](#wi-fi)),
  por isso a versão do instalador web também ganha pontos de xadrez. Se compilar o firmware
  por conta própria, também pode definir um valor predefinido em `config_private.h` (veja
  [Configurações pessoais](#ajustes-pessoais)).

## Diferenças do original

| | Original v1.18 | TamaPoke with Chess |
|---|---|---|
| Espécies | Ger. 1 (151) | Ger. 1-9 (1025), uma página da Pokédex por região |
| Idiomas | 8 | 11: inglês, chinês simplificado, espanhol, francês, alemão, italiano, português, japonês, coreano, com os nomes oficiais dos Pokémon, líderes de ginásio e insígnias de cada um, mais russo e holandês (com os nomes em inglês) |
| Crescimento | +1 nível por hora, evolução por nível, atributos de batalha, minijogo da bola | evolução por idade com níveis que a acompanham, um dia de Megaevolução, naturezas, doenças, habilidades, sem batalhas |
| Torneio | — | onze provas contra dois Pokémon aleatórios (pista, piscina, saltos, pesos, escalada, mergulho, patinação, corrida da tocha, corrida de trilha), decididas por atributos e tipo, sem lutas |
| Ginásios | — | 8 ginásios por região (72), provas de equipe 3 contra 3 contra os líderes e os seus Pokémon do anime, insígnias, Elite dos 4 e Campeão |
| Lazer | — | pomar, pesca, mina e caça ao tesouro por tipo; custam pontos de xadrez e dão frutas que reforçam o treino, ovos e fragmentos de Megapedra |
| Amigos | — | ponha duas placas lado a lado para ficarem amigos: brincar juntos, presentes, troca de Pokémon da fazenda, fotos, corridas e ginásios juntos; à distância, visitas, cartas, presentes, mensagens de voz (com uma caixa postal própria) e convites para ficar um dia inteiro, uma noite fora ou um dia de trabalho (tudo cifrado) |
| Por conta própria | — | agenda de comportamentos, balões de fala, cuida de si quando está ligado ao carregador |
| Coleção | galeria da Pokédex, sequência, laço, medalhas | acrescenta fazenda, álbum, página de números, acessórios |
| Pontos | — | partidas do chess.com, passos (também de um iPhone), treino de hóquei, prêmios de região → loja e lazer |
| Tela principal | fundos de bioma e hora do dia | um pátio de pixels visto de cima (a antiga vista de perto continua nos ajustes) |
| Vida no pátio | — | três amigos da fazenda em casa com 29 cenas juntos, ovos que eclodem com o tempo, viagens a 201 lugares originais, um mapa com carimbos e cartões-postais |
| Mundo | — | meteorologia real, nascer/pôr do sol, estações, feriados, paisagens de cada região |
| Pais | — | um controle do tempo de jogo: joga-se por um tempo, depois a placa bloqueia para uma pausa; só o código dos pais a termina antes da hora |
| Extras | bateria, brilho reduzido, instalador web | acrescenta relógio em repouso, hora NTP, backup no SD (diário ou quando quiser), integração opcional com Stack-chan |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard ou -G; o original avisa que a versão "-B" vem numa caixa que
  não serve, e a "1.75C" é uma placa diferente).
- Um cartão microSD (FAT32) para os sprites, os mapas de viagem, a fazenda, o álbum e os backups.
- Opcional: uma bateria LiPo de 3.7 V com conector MX1.25 (confira a polaridade), e um pequeno
  alto-falante no conector de alto-falante MX1.25.
- Opcional: a caixa Poké Ball impressa em 3D do original
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  com 3 parafusos M2×4 mm e 4 ímãs de disco (6×2 mm). Veja
  [Caixa impressa em 3D](#caixa-impressa-em-3d).

### Caixa impressa em 3D

A caixa é a Poké Ball do projeto original no
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
um remix de [“Pokeball” de yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
A placa fica na metade vermelha de cima, com a tela inclinada na sua direção; a
bateria e o alto-falante opcionais vão na metade branca de baixo. Os arquivos e
as configurações de impressão estão na página do MakerWorld. Os passos de firmware de lá são do
projeto original: para este, use o [instalador web](#instalador-web).

Além das peças impressas (duas metades, um anel de dobradiça, a tampa do botão de ligar,
o botão e os 4 pinos de alinhamento), é preciso:

- 3 parafusos M2×4 mm e uma chave Phillips pequena
- 4 ímãs de disco, 6×2 mm
- um pouco de cola para o botão
- opcional: uma bateria LiPo de cerca de 42 × 25.5 × 11 mm e um alto-falante de cerca de
  30.5 × 20.5 × 6.7 mm (as medidas indicadas na página do MakerWorld); um cabo USB-C
  reto faz a carga pela abertura lateral, sem abrir a bola

Montagem:

1. **Grave a placa e prepare o cartão SD primeiro**, enquanto a placa está fácil de alcançar
   (veja [Compilar e gravar](#compilar-e-gravar)).
2. **Placa:** coloque-a na metade de cima com a tela virada para fora pela
   janela e fixe-a com os 3 parafusos M2×4 mm. Aperte só até a placa
   deixar de balançar. Encaixe-a com cuidado: nunca dobre nem puxe o cabo
   flexível da tela, senão o painel pode deixar de funcionar.
3. **Botão de ligar** (só na impressão "external power button"): encaixe a
   tampa impressa sobre o botão PWR da placa.
4. **Bateria e alto-falante** (opcionais): coloque-os nos seus encaixes na metade
   de baixo e ligue-os aos conectores BAT e SPK da placa.
5. **Pinos de alinhamento:** empurre os 4 pinos para dentro dos furos da borda, os dois de 8 mm
   atrás e os dois de 6 mm à frente.
6. **Ímãs:** pressione os 4 ímãs nos seus encaixes. Confirme que as duas
   metades se atraem antes de colar qualquer coisa.
7. **Dobradiça:** encaixe cada metade no anel da dobradiça. O anel impresso já montado é
   o mais fácil; se não girar livremente, imprima o outro anel e passe um
   pedaço curto de filamento de 1.75 mm por ele, como eixo da dobradiça. Agora a bola abre
   como uma concha e os ímãs mantêm-na fechada.
8. **Botão:** encaixe o botão interno no externo e cole-o numa das
   metades.

## Compilar e gravar

A forma mais fácil é o [instalador web](#instalador-web): basta um navegador.
Para compilar o firmware por conta própria, veja [Compilar com Arduino](#compilar-com-arduino).

### Instalador web

1. Num computador, abra o [instalador web](https://mu-muu.github.io/TamaPoke/web/?lang=pt)
   no **Chrome** ou no **Edge** (outros navegadores não conseguem falar com dispositivos USB).
2. Ligue a placa com um cabo USB-C, clique em **Instalar TamaPoke** e escolha a
   porta da placa. Demora cerca de um minuto.
3. **Erase device:** marque só numa placa nova ou numa que tinha outro
   firmware. **Ao atualizar, deixe desmarcado:** assim o instalador só
   grava o programa, e o bichinho, os pontos, os amigos e o Wi-Fi continuam lá. Marcar
   apaga a placa toda, bichinho incluído.
4. Não aparece nenhuma porta? Tente outro cabo (alguns só carregam) ou segure **BOOT**
   enquanto liga o cabo.
5. **Cartão SD:** clique em **Baixar os arquivos do SD** na mesma página (ou obtenha
   `tamapoke-sd.zip` na
   [versão mais recente](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   descompacte, copie a pasta `mons` para a raiz de um cartão microSD em FAT32, coloque
   o cartão na placa e reinicie-a. Veja [Cartão SD](#cartão-sd).
6. **Wi-Fi:** deslize para baixo até AJUSTES e toque em **WI-FI** (veja [Wi-Fi](#wi-fi)).

A versão do instalador vem com ajustes neutros: interface em inglês (mude o idioma
nos ajustes), hora e clima do local da sua conexão à internet (descoberto
quando a placa fica online) ou de uma cidade inserida na página do Wi-Fi, e
pontos do chess.com depois de inserir o seu nome no chess.com nessa mesma página.

### Compilar com Arduino

Núcleo Arduino **esp32 3.3.x** (testado com 3.3.10) e estas bibliotecas
(versões testadas):

| Biblioteca | Versão | Para quê |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | tela CO5300 via QSPI, framebuffer na PSRAM |
| SensorLib | 0.5.1 | toque CST9217, RTC PCF85063, IMU QMI8658 |
| XPowersLib | 0.3.3 | gestão de energia AXP2101 e botão PWR |
| U8g2 | 2.36.19 | suporte a fontes |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Configurações da placa: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partição **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

Os primeiros 76 mapas de viagem são mais um arquivo, [`web/firmware/places.bin`](web/firmware/places.bin), gravado uma vez na
partição `ffat` (uma atualização de firmware mantém-no lá; o instalador web também o grava). Os mapas de todos os
201 lugares ficam no [cartão SD](#cartão-sd). Para gravar o arquivo:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Ajustes pessoais

O nome do dono, o nome no chess.com, as coordenadas do clima e o fuso horário ficam em
`config_private.h`, que o git ignora (uma cidade ou um nome inserido na
página do Wi-Fi tem prioridade). Copie
[`config_private.example.h`](config_private.example.h) para `config_private.h`
e preencha-o. Sem ele, o firmware compila com valores de exemplo neutros de
[`config.h`](config.h) (local descoberto pela conexão, nome no chess.com
só pela página do Wi-Fi).

| Ajuste | O que faz |
|---|---|
| `OWNER_NAME` | nome usado em algumas frases ("Te amo, …!", aniversário); máximo de 16 bytes |
| `CHESS_USER` | nome padrão no chess.com; um nome inserido na página do Wi-Fi tem prioridade; vazio = só pela página do Wi-Fi |
| `WX_LAT`, `WX_LON`, `WX_TZ` | local do clima e fuso horário IANA (`/` escrito como `%2F`); sem eles (e sem cidade na página do Wi-Fi) a placa descobre o local pela conexão à internet |
| `LOCAL_TZ` | string de fuso horário POSIX para o NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | diferença padrão em horas em relação ao UTC, e se vale a regra de horário de verão dos EUA/Canadá (não é usado quando o local vem da página do Wi-Fi ou da conexão: aí o relógio usa a diferença atual desse local dada pelo Open-Meteo, horário de verão incluído) |
| `MAILBOX_URL`, `MAILBOX_KEY` | caixa de correio para cartas com amigos; ntfy.sh por padrão, nada a configurar. Para o seu próprio Cloudflare Worker, o endereço e a chave dele (veja "Amigos" abaixo) |

### Cartão SD

Faça o download de `tamapoke-sd.zip` na
[versão mais recente](https://github.com/Mu-Muu/TamaPoke/releases/latest), descompacte e copie a pasta `mons`
para a raiz do cartão, para os arquivos ficarem em `/mons/` (cerca de 320 MB: sprites, sprites shiny,
miniaturas da Pokédex, as 9 paisagens das regiões e os mapas de viagem). A pasta
[`tools/sdcard/mons`](tools/sdcard/mons) deste repositório tem as mesmas imagens, mas não os
7 arquivos dos mapas de viagem. `python3 tools/send_sd.py` também pode enviar arquivos por USB, mas é lento para o conjunto completo.

**Já está jogando? Adicione os novos mapas de viagem** sem começar do zero. Primeiro, atualize o programa
(passo 3 acima, com "Erase device" desmarcado). Depois escolha um dos dois jeitos:

- **Com o cabo:** deixe o cartão no aparelho, abra o
  [instalador web](https://mu-muu.github.io/TamaPoke/web/?lang=pt) e aperte **Enviar os mapas novos**. Leva cerca de um minuto e,
  enquanto isso, a tela fica parada. Não é preciso reiniciar. Se o envio for interrompido, aperte o botão de novo: ele
  continua com o que falta.
- **Com um leitor de cartões:** baixe `tamapoke-maps.zip` da
  [versão mais recente](https://github.com/Mu-Muu/TamaPoke/releases/latest) e descompacte o arquivo. Desligue o
  aparelho, tire o cartão e copie os 7 arquivos **para dentro** da pasta `mons` do cartão. Não substitua a
  pasta: as imagens dos Pokémon estão nela. Coloque o cartão de volta e ligue o aparelho.

**O cartão deve ser FAT32.** Se a placa não conseguir lê-lo, continua sem o
cartão e não mexe nele: formate-o em FAT32 num computador (isso apaga tudo o que está no cartão SD), copie os arquivos
de novo e reinicie.

**Se a tela mostrar Verifica o cartão SD enquanto você joga,** a placa não conseguiu ler os mapas de viagem. Empurre o cartão
até o fim no encaixe: a placa tenta de novo sozinha e continua. Se mostrar **Coloca o SD e reinicia**, coloque
o cartão SD e reinicie a placa.

### Wi-Fi

Nos ajustes, toque em **Wi-Fi**. O aparelho abre um ponto de acesso chamado
`TamaPoke`; conecte-se a ele com um celular e abra `192.168.4.1` (a página fica no
idioma do aparelho). Coloque até três redes (por exemplo casa, escola e
hotspot do celular: o aparelho conecta-se à mais forte que encontrar; só 2.4 GHz, então
num hotspot de iPhone ative Maximizar Compatibilidade; Wi-Fi público com página de login,
como em aeroportos e hotéis, não funciona porque o aparelho não consegue aceitá-la, por isso use um
hotspot do celular nesses lugares) e, se quiser,
a sua cidade e o seu nome no chess.com. A cidade define o fuso horário do relógio
(com horário de verão) e o tempo; se vários lugares tiverem o mesmo nome, acrescente
o estado ou o país depois de uma vírgula (`Springfield, IL`, `Lyon, France`). O
aparelho procura a cidade no [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
da próxima vez que estiver online, mostra "Cidade salva" (ou "Cidade nao achada") e a
página passa a mostrar o lugar encontrado. Sem cidade, um aparelho sem localização
própria em `config_private.h` (como a versão do instalador web) descobre a localização pela
conexão à internet com [ipapi.co](https://ipapi.co/) assim que estiver online
(esse serviço vê o endereço IP público do aparelho, como todos os sites com que ele
fala). O relógio segue o fuso horário do celular que salvou esta página (a
página lê esse dado nos ajustes do celular), porque a saída da operadora de internet
pode ficar longe, até noutro fuso horário; nesse caso, o tempo vem
da cidade que dá nome ao fuso do celular (`America/Chicago` → Chicago). Com
VPN ou alguns hotspots de celular, o lugar pode sair errado, e aí uma cidade escrita
aqui tem prioridade. A caixa **Regiões fáceis** é para um jogo mais rápido: uma região
abre a seguinte assim que 10 Pokémon quaisquer dela estiverem registrados, em vez de todos
os comuns e raros (as regiões já abertas continuam abertas se a desmarcar). O último campo, **Comando de voz Stack-chan**, é só
para um Stack-chan ou outro assistente de voz xiaozhi (veja
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-opcional)); caso contrário, deixe-o
vazio. Tudo fica guardado só no aparelho e nunca volta a aparecer (a página
só marca quais redes estão salvas e mostra a cidade encontrada). Deixe um campo vazio para manter o que foi
salvo antes, ou escreva `-` para apagar uma rede (no nome dela), a cidade (volta ao
padrão, ou ao lugar descoberto pela conexão), o nome no chess.com ou o endereço do comando de voz. Depois de um nome novo, a próxima sincronização
só guarda as marcas atuais dessa conta.

## Como jogar

### Telas

A tela principal é o **pátio**, visto de cima: o seu parceiro anda por todo lado, à frente e atrás
das coisas, com os amigos da fazenda, os ovos que colocou e uma placa para [viajar](#viagens). O pátio
acompanha a luz, o tempo, as estações e os feriados. Se só quiser cuidar de um
Pokémon, nos ajustes mude para **VISTA**: a antiga vista de perto do seu parceiro sozinho diante da paisagem
da sua região. Enquanto houver ovos no pátio ou o seu parceiro estiver viajando, você continua vendo o pátio ou o mapa de viagem,
e o aparelho avisa quando a VISTA volta. (Chocar, evoluir e as despedidas usam sempre essa vista de perto.)

Na tela principal:

| Gesto | Abre |
|---|---|
| deslize para a **direita** | Pokédex: uma capa por região, deslize de novo para a região seguinte, toque numa capa para abrir a grade (para cima/baixo muda a página, toque num Pokémon para ver detalhes) |
| deslize para a **esquerda** | atividades: a fazenda (botão do álbum embaixo), o torneio, os ginásios, o lazer, os amigos e o mapa |
| deslize para **cima** | a ficha do bichinho: perfil, habilidades, medalhas (deslize para os lados para mudar de página) |
| deslize para **baixo** | ajustes: relógio (24 horas, ou 12 horas com AM/PM), unidade de temperatura (°C/°F), tela principal (**PATIO**, ou **VISTA** para a vista de perto do seu parceiro sozinho), porcentagem da bateria sempre visível no pátio (desligada no início), som (alto, médio, baixo ou desligado), Wi-Fi, idioma, backup (salvar um agora ou restaurá-lo), números, brilho da tela (três níveis), atualizar o xadrez agora, e um cadeado para o [controle do tempo de jogo](#controle-do-tempo-de-jogo-para-os-pais) dos pais |
| toque nos **pontos** no topo | loja (itens, ovos, acessórios) |
| **toque longo** no bichinho | mandá-lo para a fazenda, ou soltá-lo |

Botões embaixo: **Comida** (fruta, doce, remédio), **Brincar**,
**Luz** (dormir / acordar) e **Banho** (limpa os cocôs). O anel à volta de cada
botão mostra a necessidade. Enquanto o seu parceiro dorme, Comida, Brincar e Banho ficam cinza.

Toque no seu parceiro para ver o nome, como se sente e a **bateria**. No pátio, a linha de cima
só mostra a hora e os seus pontos; a bateria aparece sozinha enquanto carrega ou abaixo de 20%.
Para ver a porcentagem o tempo todo, ligue o botão da bateria (**%**) debaixo do relógio nos ajustes.
(O modo VISTA sempre mostra a bateria.)

Tocar no bichinho: toque para fazer carinho, passe o dedo para lá e para cá, toque duas vezes para ele
saltar, dê um toque na cabeça ou na barriga, faça cócegas (demais e ele fica irritado), arraste-o
para andar, desenhe um círculo para ele girar. Se inclinar o aparelho, ele anda ladeira abaixo;
com a tela virada para baixo, ele dorme; e com uma sacudida forte fica tonto.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Toque no seu parceiro: nome, humor e bateria"><br>Toque no seu parceiro: nome, humor e bateria</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Tela principal (dormindo à noite)"><br>Tela principal (dormindo à noite)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Ficha do bichinho"><br>Ficha do bichinho</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Ajustes"><br>Ajustes</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="O modo VISTA (ajustes)"><br>O modo VISTA (ajustes)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Números"><br>Números</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Relógio em espera"><br>Relógio em espera</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Atividades (deslize para a esquerda)"><br>Atividades (deslize para a esquerda)</td></tr></table>

### Cuidados

- Quatro necessidades de 0 a 100: comida, alegria, energia e higiene. Elas baixam a cada
  minuto quando está acordado e bem mais devagar quando dorme. Os cocôs baixam a higiene.
- Uma necessidade em 10 ou menos conta como **descuido** (no máximo um por hora).
  Dois ou mais cocôs, excesso de peso ou uma necessidade em 20 ou menos podem deixá-lo
  **doente**: dê remédio, ou cada 2 horas doente contam como um descuido. Se continuar
  doente e acordado por 10 minutos, ele toma sozinho um remédio da
  bolsa. Nunca gasta os seus pontos: sem remédio na bolsa, continua
  doente até você lhe dar um.
- Se as quatro necessidades ficarem em 0 durante uma hora, aparece um botão de fuga.
- **Noite:** se a luz ainda estiver acesa, ele adormece sozinho às 23:00 e
  acorda às 07:00. Desligar a tela com PWR também o faz dormir, e
  só outro toque em PWR volta a ligá-la: os toques na tela são ignorados nesse caso, para
  não acordar no bolso (se o deixou com a tela para baixo, virá-lo para cima
  também funciona).
- **Na bateria:** depois de 5 minutos sem ninguém tocar nele, a tela
  desliga sozinha e ele vai dormir, exatamente como se tivesse pressionado PWR, por isso as
  necessidades quase não baixam enquanto você está fora. Pressione PWR para acordá-lo. Ligado na tomada, a
  tela fica acesa e mostra o relógio em espera.
- **Autocuidado:** ligado na tomada e sem ninguém tocar nele durante 10 minutos,
  ele sobe qualquer necessidade abaixo de 40 de volta para 50, uma por minuto, e não
  fica doente. Faz isso em silêncio: sem animação, sem som, e o relógio em espera
  continua aceso. Isso não conta como cuidado seu.
- **Naturezas** (sorteadas ao chocar; uma menta da loja sorteia outra): tranquilo,
  guloso, brincalhão, limpo, molenga. Uma necessidade baixa um pouco mais rápido e o cuidado
  preferido rende mais.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Dar de comer"><br>Dar de comer</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Banho"><br>Banho</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Carinho na cabeça"><br>Carinho na cabeça</td></tr></table>

### Crescimento

- A evolução é por **idade**, igual para todas as linhas evolutivas: a primeira aos 3 dias, a
  segunda aos 5 dias. Cada descuido atrasa a evolução 2 horas, e todas as necessidades devem
  estar em 40 ou mais. Quando estiver pronto, um botão deixa evoluir ou manter a
  forma atual.
- O **nível** acompanha a evolução: em cada fase, chega ao nível em que essa
  espécie evolui nos jogos (Bulbasaur 16, Ivysaur 32) no momento em que deve
  evoluir. Na forma final, ou enquanto espera para evoluir, ganha um nível
  a cada 4 horas, até 100. Medalhas de nível aos 10, 20 e 30.
- Na forma final, depois de **7 dias**, pede para ir à fazenda (também podem ficar
  juntos mais um tempo). Então vai morar na **fazenda**, de onde pode voltar
  a qualquer momento; o álbum guarda a página, e chega um ovo novo para chocar.
- **Habilidades** (0-100, sem batalhas): a força (poção de força) reduz a perda de energia
  em até 50%, a velocidade (poção de velocidade) reduz a perda de alegria em até 50%, e
  a resistência sobe 1 a cada 3 horas de bons cuidados (a tela apagada conta durante o
  dia; o sono da noite e a luz apagada pausam a contagem) e diminui a probabilidade de
  adoecer em até 60%. A poção de resistência não se vende: aparece na
  grama da tela principal e nas caças ao tesouro do **Lazer**, e fica à espera na
  página da colheita da bolsa. No torneio e nos ginásios, cada uma ajuda onde
  os seus atributos contam: força com Ataque, velocidade com Velocidade, resistência com PS e
  Defesa.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Habilidades"><br>Habilidades</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medalhas"><br>Medalhas</td></tr></table>

### Pontos e loja

No início há 10 pontos. Os cuidados básicos são grátis.

- **chess.com** (depois de pôr o nome do chess.com na página Wi-Fi ou em
  `CHESS_USER`): sincroniza uma vez por dia à meia-noite, na
  próxima vez que o aparelho liga, ou com **ATUALIZAR**. Uma partida com 10+ minutos de tempo base ou uma
  partida diária dá 10 pontos por vitória, 7 por empate e 5 por derrota; as partidas
  sem relógio (bots) não contam. Um novo melhor rating em rápidas ou diárias dá 20, cada nova centena em rápidas
  50, um novo recorde em táticas ou Puzzle Rush 10. A primeira sincronização, e a primeira depois
  de mudar o nome, só guarda as marcas atuais.
- **Passos** pelo acelerômetro, também com a tela apagada (mas não com o
  aparelho desligado por um toque longo): 1 ponto por cada 1000 passos (5 por dia no
  máximo), e mais 10 no dia em que chegar aos 10.000. Um iPhone pode enviar a própria contagem
  (ver [Passos de um iPhone](#passos-do-iphone)); vale a maior das duas.
- Completar a Pokédex de uma região: 200 pontos, uma coroa e um ovo lendário shiny
  dessa região.
- Uma pequena colheita diária da fazenda depois das 07:00.
- **Prêmios de casa**: o iPhone de um dos pais pode dar pontos por qualquer coisa (tarefas,
  leitura, um bom dia), quantos os pais quiserem (ver [Prêmios pelo iPhone dos pais](#prêmios-do-iphone-dos-pais)).

| Item | Pontos |
|---|---|
| Doce (alegria e comida, mas engorda) | 2 |
| Remédio | 3 |
| Poção de força / poção de velocidade | 5 cada |
| Poção ovo (um ovo no pátio espera um dia a menos; uma por dia em cada ovo) | 20 |
| Megapedra (também com um ouro no torneio, uma por dia) | 150 |
| Menta (dá ao seu parceiro uma nova natureza ao acaso) | 50 |
| Amuleto shiny | 50 |
| Doce brilhante (deixa o seu parceiro shiny na hora) | 500 |
| Ovo comum / raro / lendário (1 / 3 / 7 dias para chocar) | 10 / 50 / 300 |
| Acessórios (laço, flor, boné, chapéu bruxa, cartola, coroa) | 15-80 |

Toque num ovo da bolsa para colocá-lo no pátio, até três de cada vez. As luas
ao lado são os dias que faltam; os dias mudam às 07:00. Um ovo pronto salta e nunca
se estraga: toque nele para chocar. O bebê passa a ser o seu parceiro, e o antigo brinca com
ele um pouco e depois vai para a fazenda. (Sem parceiro e sem ninguém na fazenda, o ovo
abre logo com três toques.) Na primeira vez que o aparelho é ligado em cada dia,
aparece um ovo comum.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Ovos no pátio"><br>Ovos no pátio</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Chocando"><br>Chocando</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="O bebê conhece o parceiro antigo"><br>O bebê conhece o parceiro antigo</td></tr></table>

Deslize para a esquerda na loja para ver a bolsa, depois a **colheita** (o que se ganha no [Lazer](#lazer)), depois os acessórios e por fim o livro de pontos.

Antes de comprar, o aparelho pergunta (SIM / NAO), e o mesmo acontece com tudo no [Lazer](#lazer) que custa pontos.

O **livro de pontos** é a última página da loja (ou toque nos pontos no alto da loja): esta semana
dia a dia, os pontos ganhos (verde) e gastos (laranja), de onde vieram (xadrez, passos, hóquei, prêmios de casa, outros) e
para onde foram (loja, lazer), e a semana passada. Toda segunda-feira a tela principal mostra um pequeno resumo da
semana passada.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Loja"><br>Loja</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Bolsa"><br>Bolsa</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Acessórios"><br>Acessórios</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Confirmar antes de comprar"><br>Confirmar antes de comprar</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Livro de pontos"><br>Livro de pontos</td></tr></table>

### Surpresas na grama

De vez em quando, um tufo de grama balança no chão da tela principal: toque nele para
descobrir o que está escondido. Um por dia (dois doces, um remédio, uma poção ou um
ovo comum), um por semana a partir de segunda (um ovo raro, um amuleto shiny ou duas poções: resistência mais força ou velocidade,
com brilhos azuis) e um por mês (um ovo lendário, uma Megapedra ou
cinco poções ovo, com brilhos dourados). O mais valioso aparece primeiro. Eles
nunca dão pontos.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Um tufo de grama que balança"><br>Um tufo de grama que balança</td></tr></table>

### Viagens

Toque na **placa** no canto inferior direito do pátio para
partir. Todos os dias às 07:00 o seu parceiro chega a outro de 201 lugares: cidades, praias,
florestas, cavernas, desertos e picos nevados, cada um com o seu próprio marco. Só se
visitam lugares das regiões já abertas.

- Um cartão mostra onde chegaram. Toque no **marco** para ganhar o carimbo do lugar.
- **Mapa:** a sexta linha em Atividades (deslize para a esquerda) tem uma página para cada região
  de viagem. Um ponto vermelho é um lugar com o seu carimbo, um anel branco um que já visitou e um
  ponto cinza um que ainda falta conhecer. Uma bandeirinha mostra onde o seu companheiro está hoje,
  e uma nuvem cobre as regiões que ainda não abriram. Toque no mapa para ver os cartões-postais
  dos lugares que já visitou. Os carimbos são só para colecionar: não dão pontos.
- Cada lugar tem o seu próprio clima, e a luz, as estações e as datas festivas também mudam lá.
  (Numa caverna nunca chove.)
- Os seus ovos, as visitas diárias da fazenda, a comida, as brincadeiras e as cartas viajam junto.
- Um ovo lembra onde foi colocado: os Pokémon que combinam com esse lugar e, em menor
  medida, com o clima e a hora do dia, têm mais probabilidade de nascer.
- Para voltar para casa, toque no botão da **casa**. Leva um dia: o aparelho pergunta antes, e
  estarão de volta na manhã seguinte às 07:00. Até lá, ainda dá para mudar de ideia.

Os mapas são pixel art original e ficam no [cartão SD](#cartão-sd). Os primeiros 76 também estão
guardados no próprio aparelho, então um cartão sem os mapas de viagem ainda leva você a esses lugares.
A última linha da página de ajustes mostra se o cartão tem todos: **Mapas de viagem 6/6**. Se algum faltar ou estiver desatualizado, essa linha diz o nome do arquivo:
adicione os mapas de novo como explicado em [cartão SD](#cartão-sd).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Chegada a um lugar novo"><br>Chegada a um lugar novo</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Um mapa de viagem e o seu marco"><br>Um mapa de viagem e o seu marco</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Mapa"><br>Mapa</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Um cartão-postal com o seu carimbo"><br>Um cartão-postal com o seu carimbo</td></tr></table>

### Pokédex, fazenda e álbum

- As 9 regiões abrem em ordem: a seguinte abre quando todas as espécies comuns
  e raras da anterior estiverem registradas. Os ovos só trazem espécies
  de regiões abertas. Com **Regiões fáceis** marcado na página Wi-Fi, quaisquer 10
  espécies registradas de uma região abrem a seguinte; se for desligado depois,
  as regiões já abertas continuam abertas.
- A **fazenda** guarda no cartão SD os companheiros enviados para lá. Eles ainda
  crescem devagar (a um terço da velocidade até terem idade para evoluir,
  depois a um décimo, e sem evoluir), voltam saudáveis e
  às vezes atravessam a tela principal. Espécies que estão na fazenda não saem de
  ovos nem de evoluções. A fazenda guarda um de cada espécie: se já houver um
  lá, outro da mesma espécie não pode entrar (em vez disso, dá para soltá-lo).
  Toque no coração na página de um Pokémon da fazenda para torná-lo favorito: os favoritos
  aparecem primeiro na página da Fazenda (os demais seguem na ordem da Pokédex) e na hora de
  escolher Pokémon para os ginásios e o Lazer.
- **Amigos em casa:** no pátio, três Pokémon da fazenda
  se revezam para fazer companhia ao seu companheiro. São escolhidos todos os dias às 07:00.
  Juntos brincam, dividem frutas e cultivam legumes, um passo por dia. De vez em
  quando brigam, mas sempre fazem as pazes em menos de um minuto, mais rápido se tocar
  na nuvem de chuva ou fizer carinho nos dois. Quando já se conhecem um pouco, fazer carinho três vezes seguidas no mesmo
  pode deixar o outro com ciúmes: faça carinho nele também. Quanto mais tempo passam juntos, mais amigos
  ficam: toque no visitante para ver os corações dele. Bons amigos ficam mais perto, comem
  juntos e dormem lado a lado. As amizades ficam guardadas no cartão SD.
- O **álbum** guarda uma página para cada companheiro que partiu, com datas, nível,
  medalhas e como terminou.
- Um **backup** do jogo é gravado no SD uma vez por dia (os dados do Wi-Fi não
  são incluídos). Nos ajustes, abra **BACKUP** e toque em **SALVAR JA** para guardar
  uma cópia nova. **RESTAURAR** leva o jogo de volta a esse backup, companheiro incluído.
  Os dois botões pedem confirmação. Se o companheiro atual não for o do backup
  (outra espécie, ou outro Pokémon da mesma espécie) e a fazenda não tiver nenhum
  da mesma espécie, ele vai primeiro para a fazenda, para não se perder.
- **Mudar para outro aparelho:** toque em **SALVAR JA** no aparelho antigo. Grave o novo
  aparelho e depois coloque nele o cartão SD do antigo (ele também guarda a fazenda, o álbum
  e as fotos dos amigos). Quando o cartão tem um backup, a tela de escolha do inicial mostra
  **RESTAURAR** com a data. Toque nele e confirme sem escolher um inicial.
  Depois configure o Wi-Fi para o relógio ficar certo. Quando o aparelho novo estiver bem,
  apague o antigo com o instalador web, para que dois aparelhos não usem o mesmo jogo.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Capa da região"><br>Capa da região</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Região bloqueada"><br>Região bloqueada</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Grade da região"><br>Grade da região</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Ficha da Pokédex"><br>Ficha da Pokédex</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Fazenda"><br>Fazenda</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Álbum"><br>Álbum</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Amigos em casa: jardinagem"><br>Amigos em casa: jardinagem</td></tr></table>

### Torneio

Deslize para a esquerda na tela principal e toque em **Torneio**, depois escolha uma das onze provas. O seu
companheiro compete contra dois Pokémon sorteados, cada prova no seu próprio
local. Ninguém toca e ninguém luta: tudo acontece sozinho.

Quem se sai bem depende do que cada Pokémon é: os atributos da espécie (cada prova
os pesa à sua maneira), os genes e o treino, o estágio de evolução, a Mega
Evolução (+15%) e o tipo. Os rivais recebem genes e treino aleatórios, e toda
prova tem um pouco de sorte, por isso o mais forte nem sempre ganha.

| Prova | O que conta | Bônus de tipo | Local |
|---|---|---|---|
| 100m rasos | velocidade | Elétrico +15%, Lutador +10% (Pedra, Metálico -10%) | pista de atletismo com bancadas |
| Barreiras | velocidade e pulo | Lutador +15%, Inseto +10% (Pedra, Metálico -10%) | pista com barreiras |
| 50m nado | velocidade e fôlego | Água +25%, Gelo +10% (Fogo, Pedra -15%) | piscina com raias |
| Salto longo | força e velocidade | Lutador, Voador +15% (Pedra, Metálico -10%) | corredor, tábua e caixa de areia |
| Salto altura | força | Voador +25%, Psíquico +15% (Pedra, Metálico -15%) | barra e colchão |
| Pesos | força e firmeza | Lutador +20%, Metálico, Pedra +15% (Voador, Fada, Inseto -10%) | palco com holofotes |
| Escalada | força e velocidade | Pedra +20%, Terrestre +15%, Inseto +10% (Água, Metálico -10%) | parede de escalada |
| Mergulho | técnica | Água +20%, Psíquico, Voador, Fada +10% (Fogo, Pedra -15%) | plataforma e piscina |
| Patinação | velocidade | Gelo +25%, Fada +10% (Fogo -15%) | pista de gelo |
| Tocha | fôlego | Fogo +25%, Dragão +10% (Água, Gelo -10%) | rua da cidade |
| Trilha | um pouco de tudo | Sombrio, Fantasma +15%, Venenoso, Planta +10% (Metálico, Pedra -10%) | trilha na floresta com troncos |

Uma medalha de ouro alegra o companheiro e, a primeira de cada dia, dá uma **Megapedra**.
Competir cansa um pouco; não pode participar dormindo, doente ou muito cansado.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Torneio"><br>Torneio</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Tocha"><br>Tocha</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Pódio"><br>Pódio</td></tr></table>

### Ginásios

Deslize para a esquerda na tela principal e toque em **Ginásio**. Cada região tem 8 ginásios (72 no
total) com os líderes e as insígnias dos jogos, e três Pokémon que cada líder
usou no anime. Continua a ser uma competição, não batalhas: cada ginásio escolhe as três
provas que mais combinam com o seu tipo, e é uma disputa de equipes de 3 contra 3.

- A sua equipe é o seu companheiro mais dois Pokémon escolhidos da fazenda (é preciso
  ter pelo menos dois lá). Antes de começar, dá para trocar quem faz cada prova; o
  líder coloca cada um dos seus onde se sai melhor.
- Cada prova é um contra um: vença duas das três e a insígnia é sua.
- Os ginásios abrem com a sua região e seguem em ordem: é preciso a insígnia do
  anterior. Uma tentativa por ginásio por dia.
- Cada ginásio é mais difícil que o anterior: os Pokémon dos líderes têm genes melhores e
  mais treino. Algumas equipes que eram fortes demais nas suas próprias provas (a do Leon,
  por exemplo) foram suavizadas, para que uma fazenda bem criada possa vencer todas as ligas.
- As insígnias 2, 4 e 6 de uma região também dão um ovo raro, a insígnia 8 um ovo lendário.
- Com as 8 insígnias abre a **Liga** da região: a Elite dos 4 e depois o
  Campeão, um após o outro (uma tentativa por dia). A primeira vitória dá um
  ovo lendário e um Amuleto Brilhante.

A lista de ginásios também é o estojo de insígnias: deslize para a esquerda/direita para mudar de região.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Ginásios e insígnias"><br>Ginásios e insígnias</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Um ginásio"><br>Um ginásio</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Equipe"><br>Equipe</td></tr></table>

### Lazer

Deslize para a esquerda na tela principal e toque em **Lazer**. Há quatro atividades e
cada tipo tem uma. O seu parceiro vai se for do tipo certo (acordado, saudável
e não muito cansado); senão, escolha um do tipo certo na fazenda, por isso
vale a pena juntar tipos diferentes.

| Atividade | Tipos | Custo | Como | O que ganha |
|---|---|---|---|---|
| Pomar | Planta, Inseto, Terrestre, Venenoso, Fada | 8 por canteiro | 3 canteiros em tempo real: plantar, regar uma vez (madura em 12 h, 24 h sem rega), colher | 2-3 frutas |
| Pesca | Água, Gelo, Dragão | 5 | lançar e tocar quando a boia afundar | peixes, pérolas, de vez em quando um ovo de tipo Água |
| Mina | Pedra, Metálico, Lutador, Fogo | 10 | tocar na pedra até ela quebrar | fragmentos de Megapedra (10 fazem uma pedra), às vezes um ovo fóssil |
| Tesouro | Normal, Voador, Elétrico, Psíquico, Fantasma, Sombrio | 8 | parte durante uma hora e depois é só pegar | doces, remédio, poções, um acessório, raramente um amuleto shiny |

O Lazer **custa pontos e nunca dá pontos**: os pontos continuam a vir do xadrez. O xadrez
também traz sorte no mesmo dia: se jogou, ganha mais uma coisa em cada
atividade; se venceu, os achados raros ficam duas vezes mais prováveis.

- As **frutas** sobem o treino: fruta de força, fruta de resistência e fruta de velocidade
  dão +3 cada, a fruta de ouro dá +3 nas três e alegria cheia. Até 3 por dia por
  Pokémon sobem algo (depois disso são só um lanche). O treino ajuda no
  torneio e nos ginásios, e os Pokémon da fazenda também podem comer frutas (toque numa no
  topo da página deles na fazenda), já que os colegas de equipe no ginásio usam o próprio treino.
- O **peixe** enche a barriga, uma **pérola** deixa-o muito feliz. Peixes e frutas também estão no menu
  **Alimentar** (numa segunda linha, quando houver).
- Enquanto o parceiro está fora numa caça ao tesouro, a tela principal mostra uma placa
  com os minutos que faltam.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Lazer"><br>Lazer</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Pomar"><br>Pomar</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Pesca"><br>Pesca</td></tr></table>

### Amigos: juntos e cartas

Quando um amigo também tem um aparelho, os dois podem ficar amigos. Deslize para a esquerda na tela principal e toque em **AMIGOS**: **JUNTOS** fica no
topo e seus amigos aparecem logo abaixo. Os dois aparelhos precisam deste firmware ou mais recente.

**Juntos (aparelhos lado a lado)**: os dois abrem **JUNTOS** e cada aparelho encontra o outro quando estão perto.
Toque no outro aparelho e diga sim nos dois; as duas telas mostram o mesmo código de 4 dígitos e, se for igual, vocês
ficam amigos. Com a página aberta, os aparelhos falam direto por rádio (ESP-NOW) e o Wi-Fi de casa pausa; ele
volta quando a página fecha ou após 3 minutos sem uso.

**Nomes**: os amigos veem você com o nome da etiqueta branca no topo da página **AMIGOS**. Toque nela para
escolher o seu, com até 11 letras. Os amigos recebem o nome no próximo encontro ou na próxima sincronização,
quando o aparelho deles também tiver uma versão com esta função. Dois amigos com o mesmo nome? Abra um deles e
toque no nome no topo para dar um apelido; só o seu aparelho mostra. Para voltar ao nome original, apague todo o
texto e toque em **OK**.

Com um amigo por perto:

- **Brincar**: os dois Pokémon correm, apanham e dançam juntos; quando as duas crianças tocam no seu Pokémon ao mesmo tempo, eles batem as mãos.
- **Mimo**: escolha algo da bolsa; só vai se o amigo aceitar, senão volta.
- **Trocar**: cada criança escolhe um Pokémon da sua fazenda, as duas veem o par e, quando as duas dizem sim, eles trocam. Só Pokémon da fazenda (nunca o parceiro), duas espécies diferentes, e nunca uma espécie que o outro aparelho já tenha: na fazenda, como parceiro, no ovo ou fora de visita (aparece "<amigo> já tem esse"). Pokémon que estão caçando tesouros ficam em cinza. Uma mensagem perdida ou um amigo que se afasta nunca faz perder um Pokémon: no pior caso, os dois ficam com uma cópia.
- **Corrida e Líder juntos**: uma corrida do torneio com um terceiro rival ao acaso; no ginásio, quem convida leva dois e o parceiro do amigo é o terceiro. Se vencerem juntos, os dois aparelhos ganham um presente da equipe (um ovo, até 3 por dia; se nenhum tinha vencido ali antes, um ovo raro, ou lendário na Liga, mais uma FRUTA OURO), e cada aparelho também leva a insígnia se esse ginásio estiver aberto nele. Empates dividem o lugar no pódio, para os dois aparelhos mostrarem a mesma ordem.
- **Fotos**: uma por amigo por dia, na primeira vez que se encontram, guardada no cartão SD e mostrada na página do amigo. A Pokédex também marca espécies que um amigo criou (não contam como criadas por você).

**Cartas (à distância)**: depois de se encontrarem uma vez, os dois aparelhos conhecem a caixa de correio um do outro. Na lista **AMIGOS**, um
amigo para quem você pode escrever mostra "Visita, carta, mimo"; um que mostra "Encontrem-se 1 vez" (por exemplo, um amigo feito
antes de existirem as cartas) precisa de mais um **JUNTOS** antes. Toque no amigo e escolha:

- **VISITAR**: seu parceiro vai para a tela dele. O aparelho dele mostra de quem é o Pokémon que veio visitar, e seu
  parceiro fica lá 3 minutos. Você precisa de um parceiro (não um ovo) e pode visitar cada amigo até 3 vezes por dia.
- **CARTA**: escolha um mensageiro (seu parceiro ou qualquer Pokémon da sua fazenda; ele só leva a carta e
  não sai da sua fazenda), depois uma de 12 frases e uma de 8 figurinhas. As frases: Olá! · Saudades! ·
  Vamos brincar! · Até amanha! · Bom dia! · Bons sonhos! · Obrigado! · Você consegue! · Feliz
  aniversário! · Tive um dia ótimo! · Ganhei no xadrez hoje! · Meu Pokémon evoluiu!
- **MIMO**: escolha um mensageiro e depois um item da bolsa. Ele sai da sua bolsa quando você o envia.
- **Convidar**: convide o Pokémon do amigo para ficar com você um dia inteiro, uma noite fora ou um dia de trabalho (veja abaixo).
- **VOZ**: segure o botão e fale, por até 10 segundos. Ao soltar, você ouve a gravação: toque em **Enviar**, ou em **Refazer** para gravar de novo. Um mensageiro leva a mensagem como se fosse uma carta. Esta linha só aparece quando o aparelho do seu amigo tem a versão 2026.12.25 ou mais nova e uma caixa postal própria (veja abaixo): o ntfy.sh gratuito é pequeno demais para mensagens de voz. Os dois aparelhos precisam de um cartão microSD.

O aparelho pergunta antes de enviar qualquer coisa e depois mostra "Enviado! Chega na próxima conexao". Os dois aparelhos precisam de Wi-Fi. As cartas
saem e chegam na próxima sincronização: a cada 15 minutos no USB, junto com o clima na bateria, ou antes com
**ATUALIZAR** no fim da página de amigos. A linha do amigo mostra quantas cartas e mimos ainda
estão a caminho; com muitos à espera, o aparelho pede para esperar um pouco.

No aparelho do amigo, o mensageiro entra na tela principal e espera com um envelope ou uma caixa de presente até
alguém tocar nele ("Toque p/ abrir"). Ele mostra a carta ou o mimo, fica 3 minutos e vai embora; um mimo vai
para a bolsa. Cartas e mimos são reenviados a cada 4 horas até o aparelho do amigo confirmar; uma visita é
enviada só uma vez. Um mimo que não for confirmado em 14 dias volta para a sua bolsa ("Um presente voltou à
bolsa"). Você pode ter até 4 amigos. Encontros e cartas **não dão pontos**.

**Convidar (uma estadia mais longa)**: toque em **Convidar** na página do amigo e escolha uma de três estadias. Cada uma
só pode ser enviada em certos horários (fora deles aparece "A partir das 7:00"), e o botão mostra quando o convidado
voltaria para casa. Os horários arredondam para a próxima hora cheia.

| Estadia | Convidar entre | O amigo responde até | Volta para casa |
| --- | --- | --- | --- |
| Um dia inteiro | 7:00 e 20:00 | 12 horas depois | 24 horas depois de dizer sim |
| Uma noite fora | 12:00 e 21:30 | 22:00 | 9:00 da manhã seguinte |
| Dia de trabalho | 6:00 e 14:00 | 15:00 | 17:00, ou 2 horas depois de dizer sim, se for mais tarde |

O convite viaja como uma carta. No aparelho do amigo, um mensageiro traz o convite ("<amigo> convida seu
Pokémon!"); o amigo toca em **Escolher** e decide quem vai (o parceiro ou qualquer Pokémon da fazenda), ou toca em **Outro dia**.
Pokémon que estão caçando tesouros não podem ir. Se o parceiro for, o aparelho pede outro (**Escolha outro
parceiro**), então a fazenda precisa de outro Pokémon para ocupar o lugar. Enquanto está fora, ele fica na sua própria fazenda
(ao tocar nele aparece "<Pokémon> está com <amigo>") e não pode ser trocado. Quando a estadia acaba, ele volta para a
fazenda, entra na tela principal e diz "Voltei!" e o que fez.

Na sua casa, o convidado chega na próxima sincronização ("De <amigo> chegou <Pokémon> para ficar!") e passeia pela
tela principal com seu parceiro. Toque nele para brincarem juntos: um jogo de bola no dia inteiro (toque na bola para chutá-la),
construir um muro no dia de trabalho (toque na pilha de tijolos) e, na noite fora, a partir das 19:00, duas caminhas junto a uma
luz (toque na luz); mais cedo eles jogam bola, e sempre que seu parceiro dorme eles também vão para a cama.
Brincar com um convidado alegra seu parceiro uma vez por dia, mas não dá pontos. Quando o tempo acaba, ele diz
"Tchau!" e volta para casa, e no seu próprio aparelho conta como foi: os gols marcados, os tijolos colocados ou as
caminhas.

Um convite de cada vez: nenhum enquanto um espera resposta ou um convidado está hospedado, e 24 horas entre
convites. Se o amigo disser **Outro dia** ou não responder a tempo, você pode convidar de novo logo. Para
convidar, você precisa de um parceiro (não um ovo, nem caçando tesouros). Nada muda de dono: o convidado só está
de visita e sempre volta para a sua própria fazenda. Os dois aparelhos precisam deste firmware (2026.12.04 ou mais recente).

As cartas passam por uma caixa de correio na internet, [ntfy.sh](https://ntfy.sh) por padrão (grátis, sem conta). Tudo é
encriptado e assinado com a chave criada quando os dois aparelhos se conectaram, então a caixa só vê ruído. Para usar sua
própria caixa, publique o Cloudflare Worker gratuito em [`tools/mailbox-worker`](tools/mailbox-worker/README.md) e
defina `MAILBOX_URL` e `MAILBOX_KEY` em `config_private.h`. Os amigos pertencem ao jogo salvo, não ao aparelho: passe um
jogo salvo para outro aparelho e seus amigos continuam a reconhecê-lo.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Amigos"><br>Amigos</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Juntos"><br>Juntos</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Um amigo por perto"><br>Um amigo por perto</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Brincar juntos"><br>Brincar juntos</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="Chega um mensageiro"><br>Chega um mensageiro</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Carta"><br>Carta</td></tr></table>

### Megaevolução

Use uma **Megapedra** da bolsa: as 41 espécies que têm sprites Mega no PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) megaevoluem
durante 24 horas e depois voltam ao normal. Continuam Mega na fazenda e quando são escolhidas
de lá para a equipe do ginásio. Se o parceiro não tiver forma Mega, a pedra
fica acinzentada na bolsa e não dá para tocar nela. Os sprites são `mons/mNNN.bin` no SD (`tools/pack_pmd.py mega`).
Algumas Megas dos jogos, como Blastoise ou Charizard Y, ainda não estão incluídas porque
não há sprites delas; o guia no site lista as que existem.

### Passos do iPhone

O aparelho pode receber os passos do dia do app Saúde do iPhone (útil quando o
aparelho fica em casa). Ele tem de estar no Wi-Fi de casa, ligado à tomada ou acordado com bateria
(tela ligada: pressione PWR primeiro; quando a tela se apaga sozinha, ele fica offline para poupar
bateria); o celular tem de estar na mesma rede. O código está na página de números (AJUSTES → NUMEROS → "Cód. passos
celular").

No app **Shortcuts**: Automation → New Automation → **Time of Day** (por
exemplo 9:00 PM, todos os dias) → Run Immediately, com estas ações:

1. **Find Health Samples** em que Type é **Steps** e Start Date é **Today**.
2. **Calculate Statistics**: **Sum** dos Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + o Sum + `&k=` + o seu código.

Na primeira vez, o iOS pede para permitir o acesso à rede local: permita. Os dados de saúde ficam
bloqueados enquanto o celular está bloqueado, por isso escolha uma hora em que ele costuma estar em uso (ou
execute o atalho à mão). O aparelho guarda o maior valor entre a contagem do celular e
a sua própria, por isso nada é contado duas vezes.

### Treino de hóquei do iPhone

Um segundo atalho envia os minutos de treino de hóquei (num SuperDeker ou em qualquer outra
coisa): **1 ponto a cada 5 minutos, até 6 por dia**. Várias sessões no mesmo dia são somadas,
a tela principal mostra os minutos e os pontos de hoje, e a caderneta de pontos tem uma linha
"Hóquei". Deixe-o no celular de um dos pais para que os pontos sejam justos.

No app **Shortcuts**, um atalho novo com:

1. **Ask for Input**: tipo **Number**, pergunta "Minutos de treino de hóquei?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + o seu código (o mesmo dos passos).
3. **Show Result** (opcional): o aparelho responde `{"ok":true,"min":15}`.

Mesmas condições dos passos: aparelho ligado à tomada ou acordado, celular no Wi-Fi de casa.

### Prêmios do iPhone dos pais

Um terceiro atalho permite que os pais deem pontos pelo que quiserem (tarefas, leitura,
um bom dia): **de 0 a 100 pontos de cada vez, sem limite diário**. O aparelho acorda e
mostra "PREMIO" com os pontos, e a caderneta de pontos tem uma linha "Prêmio". Deixe-o
no celular de um dos pais.

No app **Shortcuts**, um atalho novo com:

1. **Ask for Input**: tipo **Number**, pergunta "Quantos pontos? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + o seu código (o mesmo dos passos).
3. **Show Result** (opcional): o aparelho responde `{"ok":true,"pts":5}`.

Mesmas condições dos passos: aparelho ligado à tomada ou acordado, celular no mesmo Wi-Fi que o aparelho.

### Controle do tempo de jogo para os pais

Os pais podem escolher quanto tempo se joga e quanto tempo o aparelho descansa depois. Deslize para baixo
para abrir os ajustes e toque no **cadeado**:

1. Na primeira vez, escolha um código dos pais de 4 dígitos e digite-o duas vezes. Não pode ser o código dos passos do celular, porque esse as crianças veem na página de números.
2. Escolha **Jogar** (até 4 horas, ou **Pausa já**) e **Pausa** (de 5 minutos a 12 horas), depois toque em **INICIAR**.

O aparelho avisa quando faltam 5 minutos e quando falta 1 minuto. Depois ele bloqueia: a tela mostra o seu
parceiro dormindo e quanto falta para poder jogar de novo, e só o cadeado embaixo funciona,
para terminar a pausa antes da hora com o código. Enquanto isso, o seu parceiro é bem cuidado. Se uma troca,
uma prova de ginásio com um amigo ou outra coisa estiver pela metade, a pausa espera até 3 minutos para que ela termine.

Reiniciar o aparelho ou mudar o relógio não encurta a pausa. Depois de 5 códigos errados seguidos,
é preciso esperar um minuto.

Também funciona pelo celular, depois de escolher o código no aparelho (mesmas condições dos passos):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + o código dos pais: 30 minutos de jogo, depois 60 de pausa. `play=0` começa a pausa na hora.
- `http://tamapoke.local/timer?off=1&k=` + o código dos pais: cancela o tempo de jogo e a pausa.

Esqueceu o código? Ligue o aparelho a um computador, abra um console serial a 115200 baud e envie
`TIMER CLEAR`. Isso apaga o tempo programado e o código; o seu jogo continua.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Tempo de jogo"><br>Tempo de jogo</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Hora de descansar"><br>Hora de descansar</td></tr></table>

### Mundo e energia

- Meteorologia do Open-Meteo: a cada hora quando ligado à tomada, a cada 3 horas com bateria
  (não entre 00:00 e 06:00). Chuva, neve, neblina e trovoadas aparecem na tela e
  afetam o humor conforme o tipo; o nascer e o pôr do sol marcam o dia e a noite.
- Estações do ano, feriados (Ano Novo, Ano Novo Lunar, Festa das Lanternas, Dia do Amor,
  Páscoa, Dia das Mães e dos Pais, Barco-Dragão, Dia do Canadá, Festival da Lua,
  Ação de Graças, Halloween, Natal) e um aniversário (definido pela porta serial com
  `BDAY month day`).
- **Relógio em repouso:** ligado à tomada e sem ser tocado durante 90 segundos, a tela mostra
  um relógio grande com a data e o tempo.
- A hora vem do NTP ao ligar e a cada hora.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Noite de neve"><br>Noite de neve</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Natal"><br>Natal</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (opcional)

O aparelho não fala diretamente com o robô nem com o modelo de linguagem: um
Stack-chan (ou qualquer outro dispositivo xiaozhi) funciona no serviço de voz xiaozhi,
e o xiaozhi dá a cada agente um endpoint MCP que ferramentas externas podem usar. Copie-o
da página MCP do app do assistente (é parecido com
`wss://api.xiaozhi.me/mcp/?token=...`) para **Comando de voz Stack-chan** na
página Wi-Fi. O modelo que o agente usa (Qwen, DeepSeek...) não faz diferença.

Com esse endpoint salvo e alimentação USB, o aparelho fica online como
servidor MCP. Um agente xiaozhi (por exemplo num Stack-chan) pode então ver o
estado do bichinho e alimentá-lo, brincar com ele, dar banho, pô-lo para dormir ou acordá-lo,
dar doce ou remédio, informar os pontos de xadrez e o progresso da Pokédex, comprar itens
baratos e listar a fazenda.

## Desenvolvimento

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Fonte chinesa, japonesa e coreana: `tools/make_zh_font.py` gera `zhfont.h`
  a partir dos BDF WenQuanYi do repositório U8g2 (`tools/font/bdf`), só com
  os caracteres que são realmente desenhados. Execute-o de novo depois de adicionar texto em chinês,
  japonês ou coreano.
- Fonte russa: `tools/make_cyr_font.py` gera `cyrfont.h` a partir da fonte cirílica
  5x8 da biblioteca U8g2 para Arduino (`src/clib/u8g2_fonts.c`), com um
  ponto final quadrado em vez do ponto em forma de cruz.
- Imagens das regiões: `tools/make_regions.py` gera `regions.h` e os fundos `bgN.bin`
  a partir de `tools/assets/regions_source.png`.
- Dados da Pokédex: gerados a partir da PokéAPI (`tools/gen_dex*.py`).
- Console serial a 115200 baud para depuração, por exemplo `HEALTH`, `STATS`,
  `SHOT` (captura da tela), `WX`, `SYNC`.
- Antes de publicar, `tools/privacy_check.py` verifica no que seria enviado
  os valores de `config_private.h` e de um `.privacy_denylist` local opcional.
  Pode ser usado como hook `pre-push`.
- Site: `website/` é um site estático Next.js (`npm ci && npm run build`, saída
  em `website/out`). O workflow Website publica-o no GitHub Pages junto
  com o instalador (`web/`). O torneio do site usa uma versão portada de `sport.h`: depois de
  alterar `sport.h`, execute `bash website/scripts/check-sport.sh` para comparar os dois.
- O CI não é executado para alterações que só mexem em `website/`, `web/`, `docs/` ou
  arquivos Markdown.

## Créditos

- Projeto original: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  de Quique Tortosa e colaboradores.
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; créditos de cada sprite no seu `tracker.json`).
- Dados e nomes das espécies: [PokéAPI](https://pokeapi.co).
- Fonte chinesa, japonesa e coreana: WenQuanYi Bitmap Song, do
  repositório [U8g2](https://github.com/olikraus/u8g2).
- Fonte russa: X11 misc-fixed 5x8 (domínio público), do U8g2.
- Nomes das insígnias em outros idiomas: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, a Pokémon Wiki coreana (Fandom) e Bulbapedia.
- Dados meteorológicos de [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Dados de xadrez da [API Published-Data do chess.com](https://www.chess.com/news/view/published-data-api).
- Bibliotecas: Arduino_GFX (moononournation), SensorLib e XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Paisagens das regiões: geradas por IA para este projeto.

## Licença

- Código: CC BY-NC-ND 4.0 a partir de 21 de dezembro de 2026, ver [LICENSE](LICENSE).
  Apenas para uso pessoal: pode montá-lo, brincar com ele e oferecer cópias
  sem alterações, de graça, mas não pode vendê-lo, vender placas ou kits que o usem, cobrar
  para instalá-lo nem distribuir versões modificadas. As cópias publicadas antes mantêm a
  licença que tinham (MIT até 28 de novembro de 2026, CC BY-NC-SA 4.0 até à versão
  2026.12.20), e as linhas que ainda vêm do projeto original v1.18, com licença MIT, continuam
  MIT.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, do PMD SpriteCollab. Não podem
  ser usados para fins comerciais.
- Caixa 3D do projeto original no MakerWorld: CC BY-NC-SA. O modelo 3D do site
  (`website/public/models/tamapoke_case.glb`) foi feito a partir dela, com a mesma
  licença; ver [website/case3d](website/case3d/README.md).
- Os nomes e personagens Pokémon pertencem aos seus proprietários.
