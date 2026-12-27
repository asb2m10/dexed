

#include "OperatorEditor.h"
#include "PluginEditor.h"
#include "component/OperatorDisplay.h"
#include "util/ContextMenuAdapter.h"

#ifndef M_LN10
#define M_LN10 2.30258509299404568402
#endif

class OperatorSwitch : public ToggleButton {
    Image image;
public :
    OperatorSwitch(juce::String name) : ToggleButton(name) {
        SharedResourcePointer<DXLookNFeel> lookAndFeel;
        image = lookAndFeel->imageSwitchOperator;
        setSize(32, 32);
    }

    void paintButton(Graphics& g, bool isMouseOverButton, bool isButtonDown) override {
        g.drawImage(image, 0, 0, 32, 32, 0, getToggleState() ? 0 : 64, 64, 64);
    }
};

//[/MiscUserDefs]


class OperatorContextMenu : public ContextMenuAdapter {
    int op;
public:
    OperatorContextMenu(DexedAudioProcessor &processor, int op) : ContextMenuAdapter(processor), op(op) {
    }

    void addSpecificItems(PopupMenu &menu, juce::Component *source) override {
        menu.addItem("Copy Operator Values", [this] {
            processor.copyToClipboard(op);
        });
        menu.addItem("Paste Envelope Values", DexedClipboard().isOperatorData(), false, [this] {
            processor.pasteEnvFromClipboard(op);
        });
        menu.addItem("Paste Operator Values", DexedClipboard().isOperatorData(), false, [this] {
            processor.pasteOpFromClipboard(op);
        });
        menu.addSeparator();
    }
};

//==============================================================================
OperatorEditor::OperatorEditor(DexedAudioProcessor &processor, int num) : processor(processor), internalOp(num) {
    SharedResourcePointer<DXLookNFeel> lookAndFeel;

    binder = std::make_unique<AudioComponentContainer>(*this, processor.parameters);
    opNum << num + 1;
    internalOp = 5-num;
    setTitle("Operator " + opNum);
    setFocusContainerType(FocusContainerType::focusContainer);

    std::unique_ptr<DXSlider> eglevel[4];
    std::unique_ptr<DXSlider> egrate[4];
    for (int i=0; i<4; i++) {
        eglevel[i] = std::make_unique<DXSlider>(IDs::egLevel.op(num).idx(i).name);
        egrate[i] = std::make_unique<DXSlider>(IDs::egRate.op(num).idx(i).name);
        eglevel[i]->setSliderStyle(juce::Slider::RotaryVerticalDrag);
        eglevel[i]->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
        egrate[i]->setSliderStyle(juce::Slider::RotaryVerticalDrag);
        egrate[i]->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    }

    eglevel[0]->setExplicitFocusOrder(4);
    eglevel[0]->setBounds(5, 128, 34, 34);
    egLevelSliders[0] = eglevel[0].get();
    binder->addAndAttach(std::move(eglevel[0]));
    eglevel[1]->setExplicitFocusOrder(6);
    eglevel[1]->setBounds(33, 128, 34, 34);
    egLevelSliders[1] = eglevel[1].get();
    binder->addAndAttach(std::move(eglevel[1]));
    eglevel[2]->setExplicitFocusOrder(8);
    eglevel[2]->setBounds(61, 128, 34, 34);
    egLevelSliders[2] = eglevel[2].get();
    binder->addAndAttach(std::move(eglevel[2]));
    eglevel[3]->setExplicitFocusOrder(10);
    eglevel[3]->setBounds(89, 128, 34, 34);
    egLevelSliders[3] = eglevel[3].get();
    binder->addAndAttach(std::move(eglevel[3]));
    egrate[0]->setExplicitFocusOrder(5);
    egrate[0]->setBounds(5, 169, 34, 34);
    egRateSliders[0] = egrate[0].get();
    binder->addAndAttach(std::move(egrate[0]));
    egrate[1]->setExplicitFocusOrder(7);
    egrate[1]->setBounds(33, 169, 34, 34);
    egRateSliders[1] = egrate[1].get();
    binder->addAndAttach(std::move(egrate[1]));
    egrate[2]->setExplicitFocusOrder(9);
    egrate[2]->setBounds(61, 169, 34, 34);
    egRateSliders[2] = egrate[2].get();
    binder->addAndAttach(std::move(egrate[2]));
    egrate[3]->setExplicitFocusOrder(11);
    egrate[3]->setBounds(89, 169, 34, 34);
    egRateSliders[3] = egrate[3].get();
    binder->addAndAttach(std::move(egrate[3]));

    auto opLevel = std::make_unique<DXSlider>(IDs::outputLevel.op(num).name);
    opLevel->setExplicitFocusOrder(15);
    opLevel->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    opLevel->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    opLevel->setBounds(245, 76, 34, 34);
    binder->addAndAttach(std::move(opLevel));

    auto opFine = std::make_unique<DXSlider>(IDs::frequencyFine.op(num).name);
    opFine->setExplicitFocusOrder(3);
    opFine->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    opFine->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    opFine->setBounds(78, 24, 34, 34);
    binder->addAndAttach(std::move(opFine));

    auto opCoarse = std::make_unique<DXSlider>(IDs::frequencyCoarse.op(num).name);
    opCoarse->setExplicitFocusOrder(2);
    opCoarse->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    opCoarse->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    opCoarse->setBounds(43, 24, 34, 34);
    binder->addAndAttach(std::move(opCoarse));

    auto detune = std::make_unique<DXSlider>(IDs::detune.op(num).name);
    detune->setExplicitFocusOrder(1);
    detune->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    detune->setTextBoxStyle(juce::Slider::NoTextBox, true, 80, 20);
    detune->setBounds(6, 24, 34, 34);
    binder->addAndAttach(std::move(detune));

    auto sclLeftLevel = std::make_unique<DXSlider>(IDs::lScaleDepth.op(num).name);
    sclLeftLevel->setTooltip(TRANS("Keyboard Scale Level Left Depth "));
    sclLeftLevel->setExplicitFocusOrder(16);
    sclLeftLevel->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    sclLeftLevel->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    sclLeftLevel->setBounds(131, 115, 34, 34);
    binder->addAndAttach(std::move(sclLeftLevel));

    auto sclRightLevel = std::make_unique<DXSlider>(IDs::rScaleDepth.op(num).name);
    sclRightLevel->setTooltip(TRANS("Keyboard Scale Level Right Depth "));
    sclRightLevel->setExplicitFocusOrder(18);
    sclRightLevel->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    sclRightLevel->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    sclRightLevel->setBounds(241, 115, 34, 34);
    binder->addAndAttach(std::move(sclRightLevel));

    auto sclLvlBrkPt = std::make_unique<DXSlider>(IDs::breakpoint.op(num).name);
    sclLvlBrkPt->setTooltip(TRANS("Scale Level Breakpoint"));
    sclLvlBrkPt->setExplicitFocusOrder(17);
    sclLvlBrkPt->setSliderStyle(juce::Slider::LinearHorizontal);
    sclLvlBrkPt->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    sclLvlBrkPt->setBounds(178, 130, 54, 24);
    binder->addAndAttach(std::move(sclLvlBrkPt));

    auto sclRateScaling = std::make_unique<DXSlider>(IDs::rateScaling.op(num).name);
    sclRateScaling->setTooltip(TRANS("Keyboard Rate Scaling"));
    sclRateScaling->setExplicitFocusOrder(20);
    sclRateScaling->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    sclRateScaling->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    sclRateScaling->setBounds(186, 179, 34, 34);
    binder->addAndAttach(std::move(sclRateScaling));

    auto keyVelSens = std::make_unique<DXSlider>(IDs::keyVelocity.op(num).name);
    keyVelSens->setExplicitFocusOrder(14);
    keyVelSens->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    keyVelSens->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    keyVelSens->setBounds(204, 76, 34, 34);
    binder->addAndAttach(std::move(keyVelSens));

    auto ampModeSens = std::make_unique<DXSlider>(IDs::ampModeSens.op(num).name);
    ampModeSens->setExplicitFocusOrder(13);
    ampModeSens->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    ampModeSens->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
    ampModeSens->setBounds(140, 76, 34, 34);
    binder->addAndAttach(std::move(ampModeSens));

    opMode = std::make_unique<juce::ToggleButton>(IDs::mode.op(num).name);
    opMode->setExplicitFocusOrder(12);
    opMode->setButtonText(juce::String());
    opMode->setBounds(146, 19, 48, 26);
    opMode->onClick = [this](){
        repaint();
    };

    addAndMakeVisible(opMode.get());
    binder->attach(opMode.get());

    auto kbdLeftCurve = std::make_unique<ComboBoxImage>();
    kbdLeftCurve->setName(IDs::lKeyScale.op(internalOp).name);
    kbdLeftCurve->setExplicitFocusOrder(19);
    kbdLeftCurve->setBounds(128, 170, 36, 26);
    binder->attach(kbdLeftCurve.get());
    int posLeft[] = {0,5,4,3};
    kbdLeftCurve->setImage(lookAndFeel->imageScaling, posLeft);
    binder->add(std::move(kbdLeftCurve));

    auto kbdRightCurve = std::make_unique<ComboBoxImage>();
    kbdRightCurve->setName(IDs::rKeyScale.op(internalOp).name);
    kbdRightCurve->setExplicitFocusOrder(21);
    kbdRightCurve->setBounds(240, 170, 36, 26);
    binder->attach(kbdRightCurve.get());
    int posRight[] = {3,2,1,0};
    kbdRightCurve->setImage(lookAndFeel->imageScaling, posRight);
    binder->add(std::move(kbdRightCurve));

    auto operatorDetails = std::make_unique<OperatorDisplay>(processor.parameters, num);
    operatorDetails->setBounds(15, 10, 95, 10);
    binder->add(std::move(operatorDetails));

    opSwitch = std::make_unique<OperatorSwitch>(IDs::on.op(5-internalOp).name);
    addAndMakeVisible(opSwitch.get());
    opSwitch->setTitle("Operator switch");
    opSwitch->setBounds(226, 13, 64, 32);
    binder->attach(opSwitch.get());

    envDisplay = std::make_unique<EnvDisplay>(processor.parameters, num);
    addAndMakeVisible(envDisplay.get());
    envDisplay->setBounds(16, 83, 94, 30);
    envDisplay->onModeChanged = [this](bool adsr) { setAdsrMode(adsr); };

    vu = std::make_unique<VuMeter>();
    addAndMakeVisible(vu.get());
    vu->setBounds(132, 52, 140, 8);

    light = lookAndFeel->imageLight;
    background = lookAndFeel->imageOperator;

    contextMenuAdapter = std::make_unique<OperatorContextMenu>(processor, internalOp);
    addMouseListener(contextMenuAdapter.get(), true);
    setWantsKeyboardFocus(true);
}

OperatorEditor::~OperatorEditor() {
    envDisplay = nullptr;
    vu = nullptr;
    contextMenuAdapter = nullptr;
}

//==============================================================================
static void overrideOpLabel(Graphics& g, const String &text, int x, int y) {
    g.drawText(text, x + 6, y + 29, 22, 12, Justification::centred, false);
}

void OperatorEditor::paint(juce::Graphics& g) {
    g.drawImage(background, 0, 0, 287, 218, 0, 0, 574, 436);

    if ( adsrMode ) {
        g.setFont(juce::Font(juce::FontOptions().withHeight(15.0f)));
        g.setColour(Colours::black.withAlpha(0.8f));
        g.fillRoundedRectangle(7, 129, 112, 81, 5);
        g.setColour(Colours::white);
        overrideOpLabel(g, "A", 5, 169);
        overrideOpLabel(g, "S", 61, 128);
        overrideOpLabel(g, "D", 61, 169);
        overrideOpLabel(g, "R", 89, 169);
    }

    if ( opSwitch->getToggleState() )
        g.setColour(Colours::white);
    else
        g.setColour(DXLookNFeel::roundBackground);

    g.setFont(juce::Font(juce::FontOptions().withHeight(30.00f).withStyle("Regular")));
    g.drawText(opNum, 250, 14, 30, 30, Justification::centred, true);

    bool state = opMode->getToggleState();

    // 129 x 24
    g.drawImage(light, 127, 24, 14, 14, 0, state ? 0 : 28, 28, 28);
    // 199 x 24
    g.drawImage(light, 198, 24, 14, 14, 0, !state ? 0 : 28, 28, 28);
}

void OperatorEditor::resized() {
    //[UserPreResize] Add your own custom resize code here..
    //[/UserPreResize]

    //[UserResized] Add your own custom resize handling here..
    //[/UserResized]
}

//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...

void OperatorEditor::updateGain(float v) {
    vu->v = v;
    vu->repaint();
}

void OperatorEditor::updateDisplay() {
    // the ADSR mode is not part of the plugin state: leave it when a program is loaded
    if ( adsrMode ) {
        setAdsrMode(false);
        envDisplay->setAdsrMode(false);
    }
}

void OperatorEditor::setAdsrMode(bool mode) {
    adsrMode = mode;

    // A = rate 1, D = rate 3, S = level 3, R = rate 4. The other EG stages are forced
    // so the envelope is a classic attack -> decay -> sustain -> release.
    auto force = [](juce::Slider *s, double v) {
        s->setValue(v, juce::sendNotificationSync);
    };
    if ( mode ) {
        force(egLevelSliders[0], 99);
        force(egLevelSliders[1], 99);
        force(egRateSliders[1], 99);
        force(egLevelSliders[3], 0);
    }
    egLevelSliders[0]->setEnabled(!mode);
    egLevelSliders[1]->setEnabled(!mode);
    egRateSliders[1]->setEnabled(!mode);
    egLevelSliders[3]->setEnabled(!mode);
    repaint();
}


void OperatorEditor::updateEnvPos(char pos) {
    envDisplay->vPos = pos;
    envDisplay->repaint();
}

void OperatorEditor::mouseDown(const MouseEvent &event) {

}

void OperatorEditor::toggleOpSwitch() {
    opSwitch->setToggleState(!opSwitch->getToggleState(), dontSendNotification);
}

//[/MiscUserCode]


//[EndFile] You can add extra defines here...
//[/EndFile]

