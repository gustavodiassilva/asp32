# Cronômetro do servo no ESP32

Digite um tempo como `1,25` e toque em **Iniciar contagem**. O ESP32 manda o servo avançar cerca de 60° e começa a contar. Ao terminar, manda o servo voltar à posição inicial. O cronômetro aceita de `0,01` a `999,99` segundos e continua rodando na placa se você fechar a página.

## 1. Ligue o servo

Use um servo **posicional**. O exemplo usa o **GPIO 18** de um ESP32 Dev Module. Em outra placa, confira se esse pino está livre e disponível ou altere `PINO_SERVO` no sketch.

| Fio do servo | Ligue em |
| --- | --- |
| Sinal (normalmente amarelo, laranja ou branco) | GPIO 18 do ESP32 |
| Positivo (normalmente vermelho) | Positivo da fonte externa, na tensão indicada pelo fabricante. Use 5 V se o seu servo for de 5 V. |
| Terra (normalmente marrom ou preto) | Negativo da fonte **e** GND do ESP32 |

Ligue o ESP32 ao USB. Alimente o servo pela fonte externa e una os terras. Confira as cores, a tensão e a corrente do seu modelo antes de ligar. [Guia da Arduino sobre alimentação de servos](https://docs.arduino.cc/learn/electronics/servo-motors/)

## 2. Grave o programa

1. No Arduino IDE, abra **Preferências** e adicione `https://espressif.github.io/arduino-esp32/package_esp32_index.json` em **URLs adicionais para Gerenciadores de Placas**.
2. No **Gerenciador de Placas**, instale **esp32**, da **Espressif Systems**, versão **3.x**. A compilação foi verificada com a versão **3.3.5**. O programa usa os recursos do pacote da placa, sem bibliotecas extras.
3. Abra [CronometroServo.ino](CronometroServo/CronometroServo.ino). Mantenha `Pagina.h` na mesma pasta.
4. Em **Ferramentas**, selecione a placa e a porta do ESP32. Para um ESP32 DevKit genérico com o ESP32 original, use **ESP32 Dev Module**. Clique em **Carregar**.

[Instruções de instalação da Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)

## 3. Abra o cronômetro

1. No celular ou computador, conecte ao Wi‑Fi **Cronometro-Servo**, senha **`servo1234`**. Se aparecer um aviso de rede sem internet, mantenha a conexão.
2. Abra [http://192.168.4.1](http://192.168.4.1) no navegador.
3. No primeiro teste, deixe o braço livre e use **`1,25`**. Depois de tocar em **Iniciar contagem**, o braço deve avançar e voltar.

Se a rede ou a página não aparecer, abra o **Monitor Serial** em **115200 baud** e reinicie o ESP32 para conferir o endereço ou a mensagem de erro.

## Acerte o zero e os 60°

`PULSO_ZERO_US` define a posição inicial e `PULSO_AVANCO_US` define até onde o braço avança. Os pulsos começam em **1200 µs** e **1800 µs**. A diferença em graus varia com o modelo. Ligue o servo na posição inicial, alinhe o braço ao zero mecânico e ajuste o pulso de avanço em passos pequenos dentro da faixa do fabricante até chegar perto de 60°.

O tempo começa quando o ESP32 envia o comando de avanço. Em intervalos muito curtos, o servo pode voltar antes de completar o giro, ou pode nem chegar a se mover. Os centésimos controlam o intervalo entre os comandos. A velocidade do servo e a carga determinam quanto o braço consegue percorrer nesse intervalo.
