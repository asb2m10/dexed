#pragma once

#include "parameter/DexedApvts.h"
#include "../util/CachedParameter.h"

class EnvModeDisplay : public juce::Component {
protected:
    bool adsrMode = false;
    juce::Rectangle<int> modeBounds() const;
    void paintModeBox(juce::Graphics &g);
public:
    std::function<void(bool adsr)> onModeChanged;

    void mouseDown(const juce::MouseEvent &e) override;
    void setAdsrMode(bool mode);
    bool isAdsrMode() const { return adsrMode; }
};

class EnvDisplay : public EnvModeDisplay {
    CachedParameter<int> rates[4];
    CachedParameter<int> levels[4];
public:
    char vPos = 0;

    EnvDisplay(DexedApvts &apvts, int op);
    void paint(juce::Graphics &g) override;
};

class PitchEnvDisplay : public EnvModeDisplay {
    CachedParameter<int> rates[4];
    CachedParameter<int> levels[4];
public:
    char vPos = 0;

    PitchEnvDisplay(DexedApvts &apvts);
    void paint(juce::Graphics &g);
};
