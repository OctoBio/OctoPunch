#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

class OctoPunchProcessor : public juce::AudioProcessor
{
public:
    OctoPunchProcessor();
    ~OctoPunchProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "OctoPunch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- Etat par canal ----
    struct ChannelState
    {
        // Corps
        float compEnv    = 0.0f;   // enveloppe du compresseur parallele
        float exciterLP  = 0.0f;   // passe-bas servant a isoler les aigus
        // Texture
        float crushHeld  = 0.0f;
        float crushPhase = 0.0f;
        float textureLP  = 0.0f;
        float noiseLP    = 0.0f;
        float dynEnv     = 0.0f;   // enveloppe pour la chaleur reactive
    };
    std::vector<ChannelState> states;

    // ---- Detection partagee (Punch + Frappe) ----
    float envFast = 0.0f;      // suiveur rapide
    float envSlow = 0.0f;      // suiveur lent
    float punchGainSm = 1.0f;  // gain lisse du transient shaper

    // ---- Frappe (couche declenchee) ----
    float clickEnv   = 0.0f;
    float subEnv     = 0.0f;
    float subPhase   = 0.0f;
    float trigAmp    = 0.0f;
    int   retrigCountdown = 0;

    // ---- Texture ----
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine { 8192 };
    float lfoPhase1 = 0.0f;
    float lfoPhase2 = 0.0f;

    juce::Random random;
    double sr = 44100.0;

    // Lissage des parametres
    juce::SmoothedValue<float> smAttack, smSustain, smSens, smClick, smSub,
                               smGros, smBrill, smChaleur, smCrush, smWow,
                               smSouffle, smMix, smOutput;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OctoPunchProcessor)
};
