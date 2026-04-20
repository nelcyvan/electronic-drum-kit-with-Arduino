#include "MainComponent.h"

#include <array>
#include <cmath>
#include <iostream>

namespace
{
constexpr int kHiHatPadId = 0; // A0
constexpr int kSnarePadId = 1; // A1
constexpr int kPortRefreshTickInterval = 60; // ~2s com timer de 33ms

float levelToGain(int level)
{
    static constexpr std::array<float, 5> gains { 0.25f, 0.40f, 0.58f, 0.78f, 1.00f };
    return gains[static_cast<size_t>(juce::jlimit(0, 4, level))];
}

float levelToResampleRatio(int level)
{
    // Ratio > 1.0 toca mais "agudo", < 1.0 mais "grave".
    static constexpr std::array<float, 5> ratios { 0.92f, 0.97f, 1.00f, 1.06f, 1.12f };
    return ratios[static_cast<size_t>(juce::jlimit(0, 4, level))];
}

const char* levelToName(int level)
{
    static constexpr std::array<const char*, 5> names {
        "muito fraco", "fraco", "medio", "forte", "muito forte"
    };
    return names[static_cast<size_t>(juce::jlimit(0, 4, level))];
}

juce::Colour levelToColour(int level)
{
    static constexpr std::array<juce::uint8, 5> red { 88, 65, 35, 17, 0 };
    static constexpr std::array<juce::uint8, 5> green { 120, 155, 190, 210, 230 };
    static constexpr std::array<juce::uint8, 5> blue { 100, 85, 60, 35, 20 };
    const int idx = juce::jlimit(0, 4, level);
    return juce::Colour::fromRGB(red[static_cast<size_t>(idx)],
                                 green[static_cast<size_t>(idx)],
                                 blue[static_cast<size_t>(idx)]);
}
}

MainComponent::MainComponent()
{
    setSize(780, 520);

    titleLabel.setText("Bateria Eletronica - Conexao Arduino", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.95f));
    addAndMakeVisible(titleLabel);

    portLabel.setText("Porta COM", juce::dontSendNotification);
    portLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(portLabel);

    baudLabel.setText("Baud rate", juce::dontSendNotification);
    baudLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(baudLabel);

    statusLabel.setText("Status: desconectado", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(255, 120, 120));
    statusLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    addAndMakeVisible(statusLabel);

    addAndMakeVisible(portCombo);

    baudCombo.addItem("9600", 1);
    baudCombo.addItem("57600", 2);
    baudCombo.addItem("115200", 3);
    baudCombo.setSelectedId(3);
    addAndMakeVisible(baudCombo);

    refreshButton.addListener(this);
    refreshButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(45, 45, 45));
    refreshButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(refreshButton);

    connectButton.addListener(this);
    connectButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(20, 90, 65));
    connectButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(connectButton);

    testA0Button.setButtonText("Teste A0/A1 (5 niveis)");
    testA0Button.addListener(this);
    testA0Button.setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(40, 70, 95));
    testA0Button.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(testA0Button);

    setupAudio();
    refreshPorts();
    startTimerHz(30);
    runA0ConsoleDemo();
}

MainComponent::~MainComponent()
{
    stopTimer();
    shutdownAudio();
    testA0Button.removeListener(this);
    connectButton.removeListener(this);
    refreshButton.removeListener(this);
    serialManager.disconnect();
}

void MainComponent::paint(juce::Graphics& g)
{
    juce::ColourGradient backgroundGradient(juce::Colour::fromRGB(12, 14, 18),
                                            0.0f,
                                            0.0f,
                                            juce::Colour::fromRGB(7, 34, 30),
                                            static_cast<float>(getWidth()),
                                            static_cast<float>(getHeight()),
                                            false);
    g.setGradientFill(backgroundGradient);
    g.fillAll();

    auto cardsArea = getLocalBounds().reduced(12);
    cardsArea.removeFromTop(80);

    auto firstCard = cardsArea.removeFromTop(145);
    cardsArea.removeFromTop(10);
    auto secondCard = cardsArea.removeFromTop(145);

    const auto drawPadCard = [&](juce::Rectangle<int> cardBounds,
                                 const juce::String& padTitle,
                                 const juce::String& eventText,
                                 const juce::String& iconText,
                                 float pulse,
                                 float energy,
                                 int level)
    {
        g.setColour(juce::Colour::fromRGBA(10, 28, 30, 205));
        g.fillRoundedRectangle(cardBounds.toFloat(), 12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawRoundedRectangle(cardBounds.toFloat(), 12.0f, 1.0f);

        auto content = cardBounds.reduced(12, 10);
        auto iconArea = content.removeFromLeft(82).reduced(8);
        content.removeFromLeft(10);

        const auto baseColour = juce::Colour::fromRGB(48, 52, 56);
        const auto activeColour = levelToColour(level);
        const auto iconColour = baseColour.interpolatedWith(activeColour, pulse);

        g.setColour(iconColour);
        g.fillEllipse(iconArea.toFloat());
        g.setColour(juce::Colours::white.withAlpha(0.92f));
        g.drawEllipse(iconArea.toFloat(), 2.0f);

        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawFittedText(iconText, iconArea, juce::Justification::centred, 1);

        if (pulse > 0.02f)
        {
            const auto glow = iconArea.toFloat().expanded(10.0f * pulse);
            g.setColour(activeColour.withAlpha(0.34f * pulse));
            g.drawEllipse(glow, 3.0f);
        }

        auto headerLine = content.removeFromTop(28);
        auto eventLine = content.removeFromTop(34);
        content.removeFromTop(8);
        auto meterArea = content.removeFromTop(28);

        g.setColour(juce::Colours::white.withAlpha(0.96f));
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawFittedText(padTitle, headerLine, juce::Justification::centredLeft, 1);

        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.setFont(juce::FontOptions(14.0f, juce::Font::plain));
        g.drawFittedText(eventText, eventLine, juce::Justification::centredLeft, 1);

        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(meterArea.toFloat(), 8.0f);

        const float clampedEnergy = juce::jlimit(0.0f, 1.0f, energy);
        auto fillArea = meterArea.toFloat();
        fillArea.setWidth(fillArea.getWidth() * clampedEnergy);

        juce::ColourGradient meterGradient(levelToColour(1),
                                           fillArea.getX(),
                                           fillArea.getY(),
                                           levelToColour(4),
                                           fillArea.getRight(),
                                           fillArea.getY(),
                                           false);
        g.setGradientFill(meterGradient);
        g.fillRoundedRectangle(fillArea, 8.0f);

        g.setColour(juce::Colours::white.withAlpha(0.32f));
        g.drawRoundedRectangle(meterArea.toFloat(), 8.0f, 1.0f);

        g.setColour(juce::Colours::white.withAlpha(0.80f));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawFittedText("Energia: " + juce::String(static_cast<int>(clampedEnergy * 100.0f)) + "%",
                         meterArea.reduced(10, 0),
                         juce::Justification::centredLeft,
                         1);
    };

    drawPadCard(firstCard,
                "A0 - Chimbal fechado",
                hiHatLastEventText,
                "h",
                hiHatPulse,
                hiHatEnergy,
                hiHatLastLevel);

    drawPadCard(secondCard,
                "A1 - Caixa",
                snareLastEventText,
                "s",
                snarePulse,
                snareEnergy,
                snareLastLevel);
}

void MainComponent::resized()
{
    auto bounds = getLocalBounds().reduced(12);

    titleLabel.setBounds(bounds.removeFromTop(32));
    bounds.removeFromTop(8);

    auto topRow = bounds.removeFromTop(32);

    portLabel.setBounds(topRow.removeFromLeft(80));
    portCombo.setBounds(topRow.removeFromLeft(130));
    topRow.removeFromLeft(10);

    baudLabel.setBounds(topRow.removeFromLeft(80));
    baudCombo.setBounds(topRow.removeFromLeft(120));
    topRow.removeFromLeft(12);

    refreshButton.setBounds(topRow.removeFromLeft(150));
    topRow.removeFromLeft(8);
    connectButton.setBounds(topRow.removeFromLeft(120));
    topRow.removeFromLeft(8);
    testA0Button.setBounds(topRow.removeFromLeft(170));

    bounds.removeFromTop(10);
    statusLabel.setBounds(bounds.removeFromTop(24));
}

void MainComponent::buttonClicked(juce::Button* button)
{
    if (button == &refreshButton)
    {
        refreshPorts();
        return;
    }

    if (button == &connectButton)
    {
        toggleConnection();
        return;
    }

    if (button == &testA0Button)
        runA0ConsoleDemo();
}

void MainComponent::timerCallback()
{
    ++fastTimerTicks;
    if (!serialManager.isConnected() && fastTimerTicks % kPortRefreshTickInterval == 0)
        refreshPorts();

    hiHatTargetEnergy = juce::jmax(0.0f, hiHatTargetEnergy - 0.02f);
    hiHatEnergy += (hiHatTargetEnergy - hiHatEnergy) * 0.25f;
    snareTargetEnergy = juce::jmax(0.0f, snareTargetEnergy - 0.02f);
    snareEnergy += (snareTargetEnergy - snareEnergy) * 0.25f;

    bool needsRepaint = false;
    if (hiHatPulse > 0.0f)
    {
        hiHatPulse = juce::jmax(0.0f, hiHatPulse - 0.05f);
        needsRepaint = true;
    }

    if (snarePulse > 0.0f)
    {
        snarePulse = juce::jmax(0.0f, snarePulse - 0.05f);
        needsRepaint = true;
    }

    if (std::abs(hiHatEnergy - hiHatTargetEnergy) > 0.001f
        || std::abs(snareEnergy - snareTargetEnergy) > 0.001f)
        needsRepaint = true;

    if (needsRepaint)
        repaint();
}

void MainComponent::refreshPorts()
{
    const auto previousSelection = portCombo.getText();
    const auto ports = serialManager.listAvailablePorts();

    portCombo.clear(juce::dontSendNotification);

    int idx = 1;
    for (const auto& p : ports)
        portCombo.addItem(juce::String(p), idx++);

    if (ports.empty())
    {
        portCombo.setText("Sem portas");
        return;
    }

    int previousId = 0;
    for (int i = 0; i < portCombo.getNumItems(); ++i)
    {
        if (portCombo.getItemText(i) == previousSelection)
        {
            previousId = portCombo.getItemId(i);
            break;
        }
    }

    portCombo.setSelectedId(previousId != 0 ? previousId : 1);
}

void MainComponent::toggleConnection()
{
    if (serialManager.isConnected())
    {
        serialManager.disconnect();
        connectButton.setButtonText("Conectar");
        statusLabel.setText("Status: desconectado", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(255, 120, 120));
        return;
    }

    const auto port = portCombo.getText();
    if (port.isEmpty() || port == "Sem portas")
    {
        appendLog("[erro] Nenhuma porta COM selecionada.");
        return;
    }

    const auto connected = serialManager.connect(
        port.toStdString(),
        getSelectedBaudRate(),
        [this](const std::string& line)
        {
            juce::MessageManager::callAsync([this, line]
            {
                handleIncomingLine(juce::String(line));
            });
        },
        [this](const std::string& status)
        {
            juce::MessageManager::callAsync([this, status]
            {
                statusLabel.setText("Status: " + juce::String(status), juce::dontSendNotification);
                const bool connectedNow = status.find("Conectado") != std::string::npos;
                statusLabel.setColour(juce::Label::textColourId,
                                      connectedNow ? juce::Colour::fromRGB(120, 255, 165)
                                                   : juce::Colour::fromRGB(255, 120, 120));
                appendLog("[status] " + juce::String(status));
            });
        });

    if (connected)
        connectButton.setButtonText("Desconectar");
}

void MainComponent::appendLog(const juce::String& message)
{
    const auto stamp = juce::Time::getCurrentTime().formatted("[%H:%M:%S] ");
    const auto line = stamp + message;
    std::cout << line << std::endl;
}

unsigned int MainComponent::getSelectedBaudRate() const
{
    const auto baudText = baudCombo.getText().trim();
    return static_cast<unsigned int>(baudText.getIntValue());
}

void MainComponent::handleIncomingLine(const juce::String& line)
{
    appendLog("[rx] " + line);

    int pad = -1;
    int level = 0;
    int rawValue = 0;
    if (!parsePadEvent(line, pad, level, rawValue))
        return;

    const auto sensitivity = juce::String(levelToName(level));
    const auto gain = levelToGain(level);
    const auto ratio = levelToResampleRatio(level);

    appendLog("[dyn] pad=P" + juce::String(pad)
              + " sinal=" + juce::String(rawValue)
              + " nivel=" + juce::String(level)
              + " (" + sensitivity + ")"
              + " ganho=" + juce::String(gain, 2)
              + " pitchRatio=" + juce::String(ratio, 2));

    if (pad == kHiHatPadId || pad == kSnarePadId)
    {
        updatePadVisual(pad, rawValue, level, gain, ratio);
        triggerPadSample(pad, level);
    }
}

void MainComponent::updatePadVisual(int padId, int rawValue, int level, float gain, float pitchRatio)
{
    const auto eventText = "Ultimo evento: sinal=" + juce::String(rawValue)
                           + " | nivel=" + juce::String(level)
                           + " (" + juce::String(levelToName(level)) + ")"
                           + " | ganho=" + juce::String(gain, 2)
                           + " | pitch=" + juce::String(pitchRatio, 2);

    if (padId == kHiHatPadId)
    {
        hiHatPulse = 1.0f;
        hiHatLastLevel = juce::jlimit(0, 4, level);
        hiHatLastSignal = juce::jmax(0, rawValue);
        hiHatTargetEnergy = juce::jmax(hiHatTargetEnergy, static_cast<float>(hiHatLastLevel) / 4.0f);
        hiHatLastEventText = eventText;
    }
    else if (padId == kSnarePadId)
    {
        snarePulse = 1.0f;
        snareLastLevel = juce::jlimit(0, 4, level);
        snareLastSignal = juce::jmax(0, rawValue);
        snareTargetEnergy = juce::jmax(snareTargetEnergy, static_cast<float>(snareLastLevel) / 4.0f);
        snareLastEventText = eventText;
    }

    repaint();
}

bool MainComponent::parsePadEvent(const juce::String& line,
                                  int& outPad,
                                  int& outLevel,
                                  int& outRawValue) const
{
    auto text = line.trim();
    text = text.removeCharacters("\r\n ");
    if (text.isEmpty())
        return false;

    // Formato 1: PAD:0,VEL:100
    if (text.startsWithIgnoreCase("PAD:") && text.containsIgnoreCase(",VEL:"))
    {
        const auto afterPad = text.fromFirstOccurrenceOf("PAD:", false, true);
        const auto padText = afterPad.upToFirstOccurrenceOf(",VEL:", false, true);
        const auto velText = text.fromFirstOccurrenceOf(",VEL:", false, true);

        const int pad = padText.getIntValue();
        const int velocity = velText.getIntValue();
        const int level = mapVelocityToLevel(velocity);

        outPad = juce::jmax(0, pad);
        outLevel = level;
        outRawValue = juce::jlimit(0, 127, velocity);
        return true;
    }

    // Formato 2: P0:3  (nivel direto) ou P0:523 (sinal cru)
    if (text.startsWithIgnoreCase("P"))
    {
        const auto colonIndex = text.indexOfChar(':');
        if (colonIndex > 1)
        {
            const auto padText = text.substring(1, colonIndex);
            const auto valueText = text.substring(colonIndex + 1);
            const int pad = padText.getIntValue();
            const int value = valueText.getIntValue();

            outPad = juce::jmax(0, pad);
            if (value <= 4)
            {
                outLevel = juce::jlimit(0, 4, value);
                outRawValue = value;
            }
            else
            {
                outLevel = mapRawSignalToLevel(value);
                outRawValue = juce::jlimit(0, 1023, value);
            }
            return true;
        }
    }

    // Formato 3: A0:450 -> A0 e valor cru
    if (text.startsWithIgnoreCase("A"))
    {
        const auto colonIndex = text.indexOfChar(':');
        if (colonIndex > 1)
        {
            const auto analogText = text.substring(1, colonIndex);
            const auto valueText = text.substring(colonIndex + 1);

            outPad = juce::jmax(0, analogText.getIntValue());
            outRawValue = juce::jlimit(0, 1023, valueText.getIntValue());
            outLevel = mapRawSignalToLevel(outRawValue);
            return true;
        }
    }

    return false;
}

int MainComponent::mapRawSignalToLevel(int rawValue) const
{
    // Faixas ajustadas para piezo em A0 (0..1023).
    if (rawValue < 80)
        return 0;
    if (rawValue < 180)
        return 1;
    if (rawValue < 360)
        return 2;
    if (rawValue < 600)
        return 3;
    return 4;
}

int MainComponent::mapVelocityToLevel(int velocity) const
{
    const int v = juce::jlimit(0, 127, velocity);
    if (v < 20)
        return 0;
    if (v < 45)
        return 1;
    if (v < 75)
        return 2;
    if (v < 105)
        return 3;
    return 4;
}

void MainComponent::setupAudio()
{
    audioFormatManager.registerBasicFormats();
    hiHatResampler = std::make_unique<juce::ResamplingAudioSource>(&hiHatTransport, false, 2);
    snareResampler = std::make_unique<juce::ResamplingAudioSource>(&snareTransport, false, 2);

    const auto initError = audioDeviceManager.initialise(0, 2, nullptr, true);
    if (initError.isNotEmpty())
        appendLog("[audio] Falha ao iniciar dispositivo: " + initError);
    else
        appendLog("[audio] Dispositivo de audio iniciado.");

    juce::MixerAudioSource* mixer = nullptr;
    static juce::MixerAudioSource mixerSource;
    mixerSource.removeAllInputs();
    mixerSource.addInputSource(hiHatResampler.get(), false);
    mixerSource.addInputSource(snareResampler.get(), false);
    mixer = &mixerSource;

    audioSourcePlayer.setSource(mixer);
    audioDeviceManager.addAudioCallback(&audioSourcePlayer);

    const bool loaded = loadPadSamples();
    hiHatReady = loaded;
    snareReady = loaded;
}

void MainComponent::shutdownAudio()
{
    audioSourcePlayer.setSource(nullptr);
    audioDeviceManager.removeAudioCallback(&audioSourcePlayer);
    hiHatTransport.stop();
    snareTransport.stop();
    hiHatTransport.setSource(nullptr);
    snareTransport.setSource(nullptr);
    hiHatReaderSource.reset();
    snareReaderSource.reset();
    hiHatResampler.reset();
    snareResampler.reset();
}

bool MainComponent::loadPadSamples()
{
    const juce::File currentWorkingDir = juce::File::getCurrentWorkingDirectory();

    const std::array<juce::File, 4> hiHatCandidates {
        currentWorkingDir.getChildFile("som-dos-pratos/hi-hat-closed.mp3"),
        currentWorkingDir.getChildFile("../som-dos-pratos/hi-hat-closed.mp3"),
        currentWorkingDir.getChildFile("../../som-dos-pratos/hi-hat-closed.mp3"),
        juce::File("C:/Users/Dev/Desktop/BateriaEletronicaCaseira/som-dos-pratos/hi-hat-closed.mp3")
    };

    const std::array<juce::File, 4> snareCandidates {
        currentWorkingDir.getChildFile("som-caixa/caixa-1.mp3"),
        currentWorkingDir.getChildFile("../som-caixa/caixa-1.mp3"),
        currentWorkingDir.getChildFile("../../som-caixa/caixa-1.mp3"),
        juce::File("C:/Users/Dev/Desktop/BateriaEletronicaCaseira/som-caixa/caixa-1.mp3")
    };

    auto findFirstExisting = [](const std::array<juce::File, 4>& candidates)
    {
        juce::File found;
        for (const auto& candidate : candidates)
        {
            if (candidate.existsAsFile())
            {
                found = candidate;
                break;
            }
        }
        return found;
    };

    const juce::File hiHatFile = findFirstExisting(hiHatCandidates);
    const juce::File snareFile = findFirstExisting(snareCandidates);

    if (!hiHatFile.existsAsFile())
    {
        appendLog("[audio] Arquivo hi-hat-closed.mp3 nao encontrado.");
        return false;
    }

    if (!snareFile.existsAsFile())
    {
        appendLog("[audio] Arquivo caixa-1.mp3 nao encontrado.");
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> hiHatReader(audioFormatManager.createReaderFor(hiHatFile));
    std::unique_ptr<juce::AudioFormatReader> snareReader(audioFormatManager.createReaderFor(snareFile));

    if (hiHatReader == nullptr)
    {
        appendLog("[audio] Nao foi possivel abrir hi-hat MP3: " + hiHatFile.getFullPathName());
        return false;
    }

    if (snareReader == nullptr)
    {
        appendLog("[audio] Nao foi possivel abrir caixa MP3: " + snareFile.getFullPathName());
        return false;
    }

    const double hiHatRate = hiHatReader->sampleRate;
    const double snareRate = snareReader->sampleRate;
    hiHatReaderSource = std::make_unique<juce::AudioFormatReaderSource>(hiHatReader.release(), true);
    snareReaderSource = std::make_unique<juce::AudioFormatReaderSource>(snareReader.release(), true);
    hiHatTransport.setSource(hiHatReaderSource.get(), 0, nullptr, hiHatRate);
    snareTransport.setSource(snareReaderSource.get(), 0, nullptr, snareRate);

    appendLog("[audio] Sample carregado (A0): " + hiHatFile.getFullPathName());
    appendLog("[audio] Sample carregado (A1): " + snareFile.getFullPathName());
    return true;
}

void MainComponent::triggerPadSample(int padId, int level)
{
    juce::AudioTransportSource* transport = nullptr;
    juce::ResamplingAudioSource* resampler = nullptr;
    bool ready = false;

    if (padId == kHiHatPadId)
    {
        transport = &hiHatTransport;
        resampler = hiHatResampler.get();
        ready = hiHatReady;
    }
    else if (padId == kSnarePadId)
    {
        transport = &snareTransport;
        resampler = snareResampler.get();
        ready = snareReady;
    }

    if (!ready || transport == nullptr || resampler == nullptr)
    {
        appendLog("[audio] Sample indisponivel para P" + juce::String(padId) + ".");
        return;
    }

    const float gain = levelToGain(level);
    const float ratio = levelToResampleRatio(level);

    transport->stop();
    transport->setGain(gain);
    resampler->setResamplingRatio(ratio);
    transport->setPosition(0.0);
    transport->start();
}

void MainComponent::runA0ConsoleDemo()
{
    if (startupDemoRun)
    {
        appendLog("[demo] Reexecutando teste A0/A1 (5 niveis)...");
    }
    else
    {
        appendLog("[demo] Iniciando teste real de som no A0 (hi-hat) e A1 (caixa).");
        startupDemoRun = true;
    }

    const std::array<int, 5> demoSignals { 90, 170, 330, 540, 860 };
    for (const auto signal : demoSignals)
    {
        handleIncomingLine("A0:" + juce::String(signal));
        handleIncomingLine("A1:" + juce::String(signal));
        juce::Thread::sleep(140);
    }

    appendLog("[demo] Fim do teste A0/A1.");
}
