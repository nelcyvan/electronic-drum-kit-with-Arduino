# Cronograma de Desenvolvimento - Bateria Eletronica Caseira

## 1) Stack definida (base do projeto)

- **Hardware:** Arduino Uno + 6 piezos (`A0` a `A5`)
- **Software Core:** C++ com JUCE
- **Audio/Driver (Windows):** ASIO (ex.: ASIO4ALL)
- **Meta de latencia:** `64-256 samples` (alvo inicial: `128`)

Arquitetura:
`[PIEZO] -> [ARDUINO] -> (Serial USB) -> [APP JUCE C++] -> [AUDIO ENGINE] -> [OUTPUT ASIO]`

---

## 2) Cronograma por fases (6 semanas)

## Semana 1 - Fundacao e ambiente
**Objetivo:** deixar ambiente e projeto-base prontos.

- Instalar e validar Arduino IDE, JUCE e toolchain C++
- Criar projeto JUCE com estrutura inicial:
  - `Source/Main.cpp`
  - `Source/AudioEngine.cpp`
  - `Source/SerialHandler.cpp`
  - `Source/PadMapper.cpp`
  - `Source/SamplePlayer.cpp`
- Configurar driver ASIO e testar audio de saida no JUCE
- Definir padrao de mensagem serial (`PAD:x,VEL:y`)

**Entrega da semana:**
- Projeto compila e abre
- Audio basico funcionando via ASIO
- Contrato serial documentado

---

## Semana 2 - Firmware Arduino (deteccao inteligente)
**Objetivo:** capturar batida com estabilidade.

- Leitura dos piezos (`A0-A5`)
- Deteccao de impacto por variacao de sinal
- Conversao para velocity (`0-127`)
- Anti double-trigger inicial com cooldown por pad (`10-30ms`)
- Envio serial em `115200` baud

**Entrega da semana:**
- Arduino enviando eventos confiaveis no formato:
  - `PAD:0,VEL:100`
  - `PAD:1,VEL:80`

---

## Semana 3 - Serial no app + parser de eventos
**Objetivo:** app JUCE recebendo e interpretando eventos em tempo real.

- Implementar leitura serial (ex.: Boost.Asio)
- Implementar parser (`PAD`, `VEL`)
- Criar roteamento para `triggerPad(pad, velocity)`
- Tratar mensagens invalidas/ruido serial

**Entrega da semana:**
- Ao bater no pad, evento chega no app e aciona callback correta

---

## Semana 4 - Engine de audio + sample player
**Objetivo:** transformar evento em som com dinamica.

- Implementar `DrumAudioEngine` no JUCE
- Carregar samples `.wav` por pad:
  - `A0 -> crash.wav`
  - `A1 -> snare.wav`
  - `A2 -> kick.wav`
  - `A3 -> ride.wav`
  - `A4 -> tom.wav`
  - `A5 -> open_hat.wav`
- Tocar sample com ganho proporcional a velocity:
  - `gain = velocity / 127.0f`

**Entrega da semana:**
- Kit de 6 pads tocando samples diferentes com resposta de intensidade

---

## Semana 5 - Otimizacoes criticas de performance
**Objetivo:** reduzir latencia e melhorar tocabilidade.

- Ajustar buffer (`256 -> 128 -> 64`, quando estavel)
- Afinar thresholds por pad
- Melhorar anti double-trigger (cooldown individual)
- Aplicar curva de sensibilidade:
  - `velocity = pow(velocity / 127.0, 1.5) * 127`
- Medir latencia percebida e estabilidade (teste continuo)

**Entrega da semana:**
- Resposta mais natural, menor falso disparo e latencia baixa

---

## Semana 6 - Fechamento MVP e validacao final
**Objetivo:** consolidar versao utilizavel para tocar.

- Teste completo pad a pad (consistencia)
- Ajuste fino de ganho/sensibilidade
- Revisao de robustez (desconexao USB, ruido, reinicio)
- Documentacao de setup rapido (como ligar e executar)

**Entrega da semana (MVP):**
- Bateria eletronica funcional em tempo real
- Setup replicavel
- Base pronta para evolucao

---

## 3) Backlog pos-MVP (proximas iteracoes)

- Interface grafica (JUCE UI)
- Sensibilidade por pad via UI
- Salvar e carregar presets
- MIDI OUT
- Multicamadas de samples (mais realismo)

---

## 4) Criterios de sucesso do projeto

- Latencia baixa e tocavel (`<= 10-15ms` percebidos, quando possivel)
- Velocity responde a dinamica da batida
- Poucos ou nenhum double triggers indesejados
- Estabilidade em sessao de uso continuo