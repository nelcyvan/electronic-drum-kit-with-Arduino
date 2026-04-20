# Software JUCE - Conexao com Arduino

Este app cria uma interface grafica para:

- selecionar porta COM do Arduino;
- selecionar baud rate;
- conectar/desconectar;
- visualizar mensagens recebidas em tempo real.

## Estrutura

- `CMakeLists.txt`
- `Source/Main.cpp`
- `Source/MainComponent.h`
- `Source/MainComponent.cpp`
- `Source/SerialManager.h`
- `Source/SerialManager.cpp`

## Requisitos (Windows)

- Visual Studio 2022 com C++ Desktop workload
- CMake 3.22+
- JUCE instalado (com pacote CMake)
- Driver ASIO (ASIO4ALL ou interface com ASIO nativo)
- Porta serial do Arduino disponivel (COM)

## Build

No PowerShell, dentro da pasta `software`:

```powershell
"C:\Program Files\CMake\bin\cmake.exe" -S . -B build `
  -G "Visual Studio 17 2022" -A x64 `
  -DJUCE_DIR=C:\dev\JUCE

"C:\Program Files\CMake\bin\cmake.exe" --build build --config Release
```

Executavel esperado:

- `build/BateriaEletronicaApp_artefacts/Release/BateriaEletronicaApp.exe`
  (o caminho pode variar conforme gerador CMake/JUCE)

## Configuracao Arduino

No firmware do Arduino, use:

- `Serial.begin(115200);`
- formato de envio:
  - `PAD:0,VEL:100`
  - `PAD:1,VEL:80`

## Como usar a interface

1. Conecte o Arduino por USB.
2. Clique em **Atualizar portas**.
3. Selecione a porta COM correta.
4. Selecione baud rate (normalmente `115200`).
5. Clique em **Conectar**.
6. Veja as linhas chegando no console do app.

## Proximo passo recomendado

Integrar parser de evento (`PAD:x,VEL:y`) com a engine de audio JUCE para tocar samples por pad.
