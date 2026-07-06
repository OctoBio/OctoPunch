#include "PluginProcessor.h"
#include "PluginEditor.h"

OctoPunchProcessor::OctoPunchProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout OctoPunchProcessor::createLayout()
{
    using PF = juce::AudioParameterFloat;
    using PB = juce::AudioParameterBool;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pct    = juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f);
    auto biPct  = juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f);

    // --- PUNCH ---
    params.push_back (std::make_unique<PB> (juce::ParameterID { "punchOn", 1 },   "Punch ON", true));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "attack", 1 },    "Attaque", biPct, 30.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "sustain", 1 },   "Sustain", biPct, 0.0f));

    // --- FRAPPE ---
    params.push_back (std::make_unique<PB> (juce::ParameterID { "frappeOn", 1 },  "Frappe ON", false));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "sens", 1 },      "Sensibilite", pct, 50.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "click", 1 },     "Clic", pct, 40.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "sub", 1 },       "Sub", pct, 30.0f));

    // --- CORPS ---
    params.push_back (std::make_unique<PB> (juce::ParameterID { "corpsOn", 1 },   "Corps ON", true));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "gros", 1 },      "Gros", pct, 35.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "brill", 1 },     "Brillance", pct, 25.0f));

    // --- TEXTURE ---
    params.push_back (std::make_unique<PB> (juce::ParameterID { "textureOn", 1 }, "Texture ON", false));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "chaleur", 1 },   "Chaleur", pct, 25.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "crush", 1 },     "Crush", pct, 15.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "wow", 1 },       "Wow", pct, 20.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "souffle", 1 },   "Souffle", pct, 15.0f));

    // --- GLOBAL ---
    params.push_back (std::make_unique<PF> (juce::ParameterID { "mix", 1 },       "Mix", pct, 100.0f));
    params.push_back (std::make_unique<PF> (juce::ParameterID { "output", 1 },    "Sortie",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

void OctoPunchProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate,
                                  (juce::uint32) samplesPerBlock,
                                  (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };

    delayLine.reset();
    delayLine.prepare (spec);
    delayLine.setMaximumDelayInSamples ((int) (sampleRate * 0.05) + 8);

    states.assign ((size_t) juce::jmax (1, getTotalNumOutputChannels()), ChannelState{});

    envFast = envSlow = 0.0f;
    punchGainSm = 1.0f;
    clickEnv = subEnv = subPhase = trigAmp = 0.0f;
    retrigCountdown = 0;

    for (auto* s : { &smAttack, &smSustain, &smSens, &smClick, &smSub, &smGros, &smBrill,
                     &smChaleur, &smCrush, &smWow, &smSouffle, &smMix, &smOutput })
        s->reset (sampleRate, 0.03);
}

bool OctoPunchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void OctoPunchProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = juce::jmin (buffer.getNumChannels(), (int) states.size());
    const int numSamples  = buffer.getNumSamples();

    const bool punchOn   = apvts.getRawParameterValue ("punchOn")  ->load() > 0.5f;
    const bool frappeOn  = apvts.getRawParameterValue ("frappeOn") ->load() > 0.5f;
    const bool corpsOn   = apvts.getRawParameterValue ("corpsOn")  ->load() > 0.5f;
    const bool textureOn = apvts.getRawParameterValue ("textureOn")->load() > 0.5f;

    smAttack .setTargetValue (apvts.getRawParameterValue ("attack") ->load() * 0.01f);
    smSustain.setTargetValue (apvts.getRawParameterValue ("sustain")->load() * 0.01f);
    smSens   .setTargetValue (apvts.getRawParameterValue ("sens")   ->load() * 0.01f);
    smClick  .setTargetValue (apvts.getRawParameterValue ("click")  ->load() * 0.01f);
    smSub    .setTargetValue (apvts.getRawParameterValue ("sub")    ->load() * 0.01f);
    smGros   .setTargetValue (apvts.getRawParameterValue ("gros")   ->load() * 0.01f);
    smBrill  .setTargetValue (apvts.getRawParameterValue ("brill")  ->load() * 0.01f);
    smChaleur.setTargetValue (apvts.getRawParameterValue ("chaleur")->load() * 0.01f);
    smCrush  .setTargetValue (apvts.getRawParameterValue ("crush")  ->load() * 0.01f);
    smWow    .setTargetValue (apvts.getRawParameterValue ("wow")    ->load() * 0.01f);
    smSouffle.setTargetValue (apvts.getRawParameterValue ("souffle")->load() * 0.01f);
    smMix    .setTargetValue (apvts.getRawParameterValue ("mix")    ->load() * 0.01f);
    smOutput .setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    // Coefficients des suiveurs d'enveloppe (detection differentielle, cf. SPL)
    const float fastAtk = 1.0f - std::exp (-1.0f / (float) (0.001 * sr)); // 1 ms
    const float slowAtk = 1.0f - std::exp (-1.0f / (float) (0.030 * sr)); // 30 ms
    const float bothRel = 1.0f - std::exp (-1.0f / (float) (0.120 * sr)); // 120 ms
    const float gainSmCoef = 1.0f - std::exp (-1.0f / (float) (0.0015 * sr)); // lissage anti-distorsion

    const float compAtk = 1.0f - std::exp (-1.0f / (float) (0.005 * sr));
    const float compRel = 1.0f - std::exp (-1.0f / (float) (0.120 * sr));

    const float dynAtk  = 1.0f - std::exp (-1.0f / (float) (0.005 * sr));
    const float dynRel  = 1.0f - std::exp (-1.0f / (float) (0.150 * sr));

    const float clickDecay = std::exp (-1.0f / (float) (0.004 * sr));  // ~4 ms
    const float subDecay   = std::exp (-1.0f / (float) (0.130 * sr));  // ~130 ms

    const float lfoInc1 = (float) (0.9 / sr);
    const float lfoInc2 = (float) (6.5 / sr);
    const float baseDelayMs = 10.0f;
    const int   retrigSamples = (int) (0.06 * sr); // 60 ms mini entre deux frappes

    for (int i = 0; i < numSamples; ++i)
    {
        const float attackAmt  = smAttack.getNextValue();
        const float sustainAmt = smSustain.getNextValue();
        const float sens       = smSens.getNextValue();
        const float clickAmt   = smClick.getNextValue();
        const float subAmt     = smSub.getNextValue();
        const float gros       = smGros.getNextValue();
        const float brill      = smBrill.getNextValue();
        const float chaleur    = smChaleur.getNextValue();
        const float crush      = smCrush.getNextValue();
        const float wow        = smWow.getNextValue();
        const float souffle    = smSouffle.getNextValue();
        const float mix        = smMix.getNextValue();
        const float outG       = smOutput.getNextValue();

        // ---------- Detection commune (max des canaux) ----------
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            peak = juce::jmax (peak, std::abs (buffer.getReadPointer (ch)[i]));

        envFast += (peak > envFast ? fastAtk : bothRel) * (peak - envFast);
        envSlow += (peak > envSlow ? slowAtk : bothRel) * (peak - envSlow);

        // Transitoire normalise (independant du niveau)
        const float eps = 1.0e-4f;
        const float trans = juce::jlimit (0.0f, 2.0f, (envFast - envSlow) / (envSlow + eps));
        const float decay = juce::jlimit (0.0f, 1.0f, (envSlow - envFast) / (envSlow + eps));

        // ---------- PUNCH : gain du transient shaper ----------
        float punchTarget = 1.0f;
        if (punchOn)
        {
            const float atkDb = attackAmt  * 9.0f * juce::jmin (trans, 1.2f);
            const float susDb = sustainAmt * 9.0f * decay;
            punchTarget = juce::Decibels::decibelsToGain (atkDb + susDb);
        }
        punchGainSm += gainSmCoef * (punchTarget - punchGainSm);

        // ---------- FRAPPE : declenchement de la couche ----------
        if (retrigCountdown > 0) --retrigCountdown;

        if (frappeOn)
        {
            const float threshold = 1.0f - sens * 0.85f; // sens haute = seuil bas
            if (trans > threshold && retrigCountdown == 0 && envFast > 0.01f)
            {
                clickEnv = 1.0f;
                subEnv   = 1.0f;
                subPhase = 0.0f;
                trigAmp  = juce::jlimit (0.2f, 1.0f, envFast * 3.0f);
                retrigCountdown = retrigSamples;
            }
        }

        float layer = 0.0f;
        if (frappeOn && (clickEnv > 0.0005f || subEnv > 0.0005f))
        {
            // Clic : petit burst de bruit clair
            const float noise = random.nextFloat() * 2.0f - 1.0f;
            layer += noise * clickEnv * clickEnv * clickAmt * 0.5f;
            clickEnv *= clickDecay;

            // Sub : sinus grave avec legere chute de pitch
            const float subFreq = 45.0f + 35.0f * subEnv;
            subPhase += (float) (juce::MathConstants<double>::twoPi * subFreq / sr);
            if (subPhase > juce::MathConstants<float>::twoPi)
                subPhase -= juce::MathConstants<float>::twoPi;
            layer += std::sin (subPhase) * subEnv * subAmt * 0.55f;
            subEnv *= subDecay;

            layer *= trigAmp;
        }

        // ---------- LFO texture (partages entre canaux) ----------
        lfoPhase1 += lfoInc1; if (lfoPhase1 >= 1.0f) lfoPhase1 -= 1.0f;
        lfoPhase2 += lfoInc2; if (lfoPhase2 >= 1.0f) lfoPhase2 -= 1.0f;
        const float lfo = std::sin (lfoPhase1 * juce::MathConstants<float>::twoPi)
                        + 0.35f * std::sin (lfoPhase2 * juce::MathConstants<float>::twoPi);
        const float delayMs = baseDelayMs + wow * 3.5f * lfo;
        const float delaySamples = juce::jlimit (1.0f, (float) delayLine.getMaximumDelayInSamples() - 2.0f,
                                                 delayMs * (float) sr * 0.001f);
        const float crushFactor = 1.0f + crush * crush * 24.0f;
        const float bits = 16.0f - crush * 11.0f;
        const float qLevels = std::pow (2.0f, bits - 1.0f);

        // ---------- Traitement par canal ----------
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& st = states[(size_t) ch];
            float* data = buffer.getWritePointer (ch);
            const float dry = data[i];
            float x = dry;

            // 1) PUNCH
            x *= punchGainSm;

            // 2) FRAPPE : ajout de la couche
            x += layer;

            // 3) CORPS : compression parallele + brillance
            if (corpsOn)
            {
                const float rect = std::abs (x);
                st.compEnv += (rect > st.compEnv ? compAtk : compRel) * (rect - st.compEnv);

                // Compression parallele : ramene tout vers un niveau cible
                const float target = 0.12f;
                const float g = juce::jmin (8.0f, target / (st.compEnv + 0.015f));
                const float squashed = x * g * 0.35f;
                x += gros * squashed;

                // Exciter : sature uniquement les aigus
                const float hpCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 3000.0f / (float) sr);
                st.exciterLP += hpCoef * (x - st.exciterLP);
                const float highs = x - st.exciterLP;
                x += brill * std::tanh (highs * 4.0f) * 0.35f;
            }

            // 4) TEXTURE
            if (textureOn)
            {
                // Enveloppe pour la chaleur reactive au jeu
                const float rect = std::abs (x);
                st.dynEnv += (rect > st.dynEnv ? dynAtk : dynRel) * (rect - st.dynEnv);

                // Wow / flutter
                delayLine.pushSample (ch, x);
                x = delayLine.popSample (ch, delaySamples);

                // Bitcrush doux
                st.crushPhase += 1.0f;
                if (st.crushPhase >= crushFactor)
                {
                    st.crushPhase -= crushFactor;
                    st.crushHeld = std::round (x * qLevels) / qLevels;
                }
                if (crush > 0.001f)
                    x = st.crushHeld;

                // Saturation bande reactive
                const float pre = 1.0f + chaleur * 5.0f + chaleur * st.dynEnv * 8.0f;
                x = std::tanh (pre * x) / std::tanh (juce::jmax (1.0f, pre * 0.35f));

                // Adoucissement du haut, lie au crush
                const float lpFreq = 16000.0f - crush * 9000.0f;
                const float lpCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * lpFreq / (float) sr);
                st.textureLP += lpCoef * (x - st.textureLP);
                x = st.textureLP;

                // Souffle vinyle + craquements
                if (souffle > 0.001f)
                {
                    float n = random.nextFloat() * 2.0f - 1.0f;
                    st.noiseLP += 0.12f * (n - st.noiseLP);
                    float noiseOut = st.noiseLP * souffle * 0.03f;
                    if (random.nextFloat() < souffle * 0.0006f)
                        noiseOut += (random.nextFloat() * 2.0f - 1.0f) * souffle * 0.25f;
                    x += noiseOut;
                }
            }
            else
            {
                // Garder la ligne a retard alimentee pour eviter un trou a l'activation
                delayLine.pushSample (ch, x);
                delayLine.popSample (ch, delaySamples);
            }

            // 5) Mix global + sortie
            data[i] = (dry + (x - dry) * mix) * outG;
        }
    }

    for (int ch = numChannels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

void OctoPunchProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
}

void OctoPunchProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* OctoPunchProcessor::createEditor()
{
    return new OctoPunchEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OctoPunchProcessor();
}
