#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "SerialManager.h"

class MainComponent : public juce::Component,
                      private juce::Button::Listener,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void buttonClicked(juce::Button* button) override;
    void timerCallback() override;

    void refreshPorts();
    void toggleConnection();
    void appendLog(const juce::String& message);
    unsigned int getSelectedBaudRate() const;
    void handleIncomingLine(const juce::String& line);
    bool parsePadEvent(const juce::String& line, int& outPad, int& outLevel, int& outRawValue) const;
    int mapRawSignalToLevel(int rawValue) const;
    int mapVelocityToLevel(int velocity) const;
    void updatePadVisual(int padId, int rawValue, int level, float gain, float pitchRatio);
    void setupAudio();
    void shutdownAudio();
    bool loadPadSamples();
    void triggerPadSample(int padId, int level);
    void runA0ConsoleDemo();

    juce::Label titleLabel;
    juce::Label portLabel;
    juce::Label baudLabel;
    juce::Label statusLabel;

    juce::ComboBox portCombo;
    juce::ComboBox baudCombo;

    juce::TextButton refreshButton { "Atualizar portas" };
    juce::TextButton connectButton { "Conectar" };
    juce::TextButton testA0Button { "Teste A0 (5 niveis)" };

    SerialManager serialManager;

    juce::AudioFormatManager audioFormatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> hiHatReaderSource;
    std::unique_ptr<juce::AudioFormatReaderSource> snareReaderSource;
    juce::AudioTransportSource hiHatTransport;
    juce::AudioTransportSource snareTransport;
    std::unique_ptr<juce::ResamplingAudioSource> hiHatResampler;
    std::unique_ptr<juce::ResamplingAudioSource> snareResampler;
    juce::AudioSourcePlayer audioSourcePlayer;
    juce::AudioDeviceManager audioDeviceManager;

    bool hiHatReady { false };
    bool snareReady { false };
    bool startupDemoRun { false };
    float hiHatPulse { 0.0f };
    float hiHatEnergy { 0.0f };
    float hiHatTargetEnergy { 0.0f };
    int hiHatLastLevel { 0 };
    int hiHatLastSignal { 0 };
    juce::String hiHatLastEventText { "Ultimo evento: aguardando vibracao..." };

    float snarePulse { 0.0f };
    float snareEnergy { 0.0f };
    float snareTargetEnergy { 0.0f };
    int snareLastLevel { 0 };
    int snareLastSignal { 0 };
    juce::String snareLastEventText { "Ultimo evento: aguardando vibracao..." };
    int fastTimerTicks { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
