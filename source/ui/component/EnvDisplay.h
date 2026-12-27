#pragma once

#include "parameter/DexedApvts.h"
#include "../util/CachedParameter.h"

class EnvDisplay : public juce::Component {
    CachedParameter<int> rates[4];
    CachedParameter<int> levels[4];
    bool adsrMode = false;
    juce::Rectangle<int> modeBounds() const;
public:
    char vPos = 0;

    // Called when the user clicks the EG / ADSR text box. The mode is UI only, it is never saved.
    std::function<void(bool adsr)> onModeChanged;

    EnvDisplay(DexedApvts &apvts, int op);
    void paint(juce::Graphics &g) override;
    void mouseDown(const juce::MouseEvent &e) override;
    void setAdsrMode(bool mode);
    bool isAdsrMode() const { return adsrMode; }
};

class PitchEnvDisplay : public juce::Component {
    CachedParameter<int> rates[4];
    CachedParameter<int> levels[4];
public:
    char vPos = 0;

    PitchEnvDisplay(DexedApvts &apvts);
    void paint(juce::Graphics &g);
};
