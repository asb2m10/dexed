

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

    for (int i=0; i<4; i++) {
        const int x = 5 + 28 * i;

        egLevelSliders[i] = std::make_unique<DXSlider>(IDs::egLevel.op(num).idx(i).name);
        egLevelSliders[i]->setSliderStyle(juce::Slider::RotaryVerticalDrag);
        egLevelSliders[i]->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
        egLevelSliders[i]->setExplicitFocusOrder(4 + i * 2);
        egLevelSliders[i]->setBounds(x, 128, 34, 34);
        addAndMakeVisible(egLevelSliders[i].get());
        binder->attach(egLevelSliders[i].get());

        egRateSliders[i] = std::make_unique<DXSlider>(IDs::egRate.op(num).idx(i).name);
        egRateSliders[i]->setSliderStyle(juce::Slider::RotaryVerticalDrag);
        egRateSliders[i]->setTextBoxStyle(juce::Slider::NoTextBox, false, 80, 20);
        egRateSliders[i]->setExplicitFocusOrder(5 + i * 2);
        egRateSliders[i]->setBounds(x, 169, 34, 34);
        addAndMakeVisible(egRateSliders[i].get());
        binder->attach(egRateSliders[i].get());
    }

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
    binder->freeAttachments();
    envDisplay = nullptr;
    vu = nullptr;
    contextMenuAdapter = nullptr;
}

//==============================================================================
void OperatorEditor::paint(juce::Graphics& g) {
    g.drawImage(background, 0, 0, 287, 218, 0, 0, 574, 436);

    if ( adsrMode ) {
        g.setColour(Colours::black.withAlpha(0.85f));
        g.fillRoundedRectangle(7, 158, 112, 13, 3);
        g.setColour(Colours::white);
        g.setFont(juce::Font(juce::FontOptions().withHeight(11.0f)));
        g.drawText("A", 8, 158, 28, 13, Justification::centred, false);
        g.drawText("S/D", 64, 158, 28, 13, Justification::centred, false);
        g.drawText("R", 92, 158, 28, 13, Justification::centred, false);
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
    if ( mode ) {
        egLevelSliders[0]->setValue(99, juce::sendNotificationSync);
        egLevelSliders[1]->setValue(99, juce::sendNotificationSync);
        egRateSliders[1]->setValue(99, juce::sendNotificationSync);
        egLevelSliders[3]->setValue(0, juce::sendNotificationSync);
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

