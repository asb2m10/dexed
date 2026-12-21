#include "Model.h"
#include "PluginProcessor.h"
#include "core/Program.h"
#include <vector>

#define APPLY_OP(i)              \
    IDs::egRate.op(i).idx(0),    \
    IDs::egRate.op(i).idx(1),    \
    IDs::egRate.op(i).idx(2),    \
    IDs::egRate.op(i).idx(3),    \
    IDs::egLevel.op(i).idx(0),   \
    IDs::egLevel.op(i).idx(1),   \
    IDs::egLevel.op(i).idx(2),   \
    IDs::egLevel.op(i).idx(3),   \
    IDs::breakpoint.op(i),       \
    IDs::lScaleDepth.op(i),      \
    IDs::rScaleDepth.op(i),      \
    IDs::lKeyScale.op(i),        \
    IDs::rKeyScale.op(i),        \
    IDs::rateScaling.op(i),      \
    IDs::ampModeSens.op(i),      \
    IDs::keyVelocity.op(i),      \
    IDs::outputLevel.op(i),      \
    IDs::mode.op(i),             \
    IDs::frequencyCoarse.op(i),  \
    IDs::frequencyFine.op(i),    \
    IDs::detune.op(i)

const std::vector<MetaParameterID> dxParameters = {
    APPLY_OP(0),
    APPLY_OP(1),
    APPLY_OP(2),
    APPLY_OP(3),
    APPLY_OP(4),
    APPLY_OP(5),
    IDs::pitchEgRate.idx(0),         // pos: 126
    IDs::pitchEgRate.idx(1),
    IDs::pitchEgRate.idx(2),
    IDs::pitchEgRate.idx(3),
    IDs::pitchEgLevel.idx(0),        // pos: 130
    IDs::pitchEgLevel.idx(1),
    IDs::pitchEgLevel.idx(2),
    IDs::pitchEgLevel.idx(3),
    IDs::algorithm,                  // pos: 134
    IDs::feedback,                   // pos: 135
    IDs::oscKeySync,                 // pos: 136
    IDs::lfoRate,                    // pos: 137
    IDs::lfoDelay,                   // pos: 138
    IDs::lfoPmDepth,                 // pos: 139
    IDs::lfoAmpDepth,                // pos: 140
    IDs::lfoKeySync,                 // pos: 141
    IDs::lfoWaveform,                // pos: 142
    IDs::pitchModSens,               // pos: 143
    IDs::transpose                   // pos: 144
};

void DexedAudioProcessor::mapParameters() {
    // We set the 154 parameters
    for (const auto &param : dxParameters) {
        parameters.mapTo(param.name, [this, param](float newValue) {
            if ( parameters.pushToParameterInProgress )
                return;
            uint8_t value = static_cast<uint8_t>(static_cast<int>(newValue) + param.displayOffset);
            setDxValue(param.pos, value);
        });
    }

    // Handle operator ON switches
    for (int i=0; i<6; i++) {
        parameters.mapTo(IDs::on.op(i).name, [this, i](float newValue) {
            if ( newValue > 0.5f ) {
                activeProgram[IDs::on.pos] |= (1U << (5-i));
            } else {
                activeProgram[IDs::on.pos] &= ~(1U << (5-i));
            }
            refreshVoice.set(true);
        });
    }

    parameters.mapTo(IDs::cutoff.name, [this](float newValue) {
        fx.uiCutoff = newValue;
    });

    parameters.mapTo(IDs::resonance.name, [this](float newValue) {
        fx.uiReso = newValue;
    });

    parameters.mapTo(IDs::output.name, [this](float newValue) {
        fx.uiGain = newValue;
    });

    parameters.mapTo(IDs::masterTuneAdj.name, [this](float newValue) {
        int32_t tune = ( (newValue/2+0.5) * 0x4000) - 0x2000;
        controllers.masterTune = ((float) (tune << 11)) * (1.0/12);
    });

    parameters.mapTo(IDs::monoMode.name, [this](float newValue) {
        command.push([](DexedAudioProcessor &proc) {
            proc.resetMonoMode();
        });
    });

    // Modulation parameters - Wheel
    parameters.mapTo(IDs::modWheel.name, [this](float newValue) {
        controllers.wheel.range = static_cast<int>(newValue);
        controllers.refresh();
    });
    parameters.mapTo(IDs::modWheelPitch.name, [this](float newValue) {
        controllers.wheel.pitch = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modWheelAmp.name, [this](float newValue) {
        controllers.wheel.amp = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modWheelEgBias.name, [this](float newValue) {
        controllers.wheel.eg = newValue > 0.5f;
        controllers.refresh();
    });

    // Modulation parameters - Foot
    parameters.mapTo(IDs::modFoot.name, [this](float newValue) {
        controllers.foot.range = static_cast<int>(newValue);
        controllers.refresh();
    });
    parameters.mapTo(IDs::modFootPitch.name, [this](float newValue) {
        controllers.foot.pitch = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modFootAmp.name, [this](float newValue) {
        controllers.foot.amp = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modFootEgBias.name, [this](float newValue) {
        controllers.foot.eg = newValue > 0.5f;
        controllers.refresh();
    });

    // Modulation parameters - Breath
    parameters.mapTo(IDs::modBreath.name, [this](float newValue) {
        controllers.breath.range = static_cast<int>(newValue);
        controllers.refresh();
    });
    parameters.mapTo(IDs::modBreathPitch.name, [this](float newValue) {
        controllers.breath.pitch = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modBreathAmp.name, [this](float newValue) {
        controllers.breath.amp = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modBreathEgBias.name, [this](float newValue) {
        controllers.breath.eg = newValue > 0.5f;
        controllers.refresh();
    });

    // Modulation parameters - Aftertouch
    parameters.mapTo(IDs::modAftertouch.name, [this](float newValue) {
        controllers.at.range = static_cast<int>(newValue);
        controllers.refresh();
    });
    parameters.mapTo(IDs::modAftertouchPitch.name, [this](float newValue) {
        controllers.at.pitch = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modAftertouchAmp.name, [this](float newValue) {
        controllers.at.amp = newValue > 0.5f;
        controllers.refresh();
    });
    parameters.mapTo(IDs::modAftertouchEgBias.name, [this](float newValue) {
        controllers.at.eg = newValue > 0.5f;
        controllers.refresh();
    });

    parameters.mapTo(IDs::transposeTuningScale.name, [this](float newValue) {
        controllers.transpose12AsScale = newValue > 0.5f;
    });

    parameters.mapTo(IDs::glissando.name, [this](float newValue) {
        controllers.portamento_gliss_cc = newValue > 0.5f;
    });

    parameters.mapTo(IDs::portamentoTm.name, [this](float newValue) {
        controllers.portamento_cc = static_cast<int32_t>(newValue * 127.0f / 99.0f);
        controllers.portamento_enable_cc = controllers.portamento_cc > 0;
    });

    parameters.mapTo(IDs::engineType.name, [this](float newValue) {
        setEngineType(static_cast<int>(std::round(newValue)));
    });

    parameters.mapTo(IDs::pitchRangeUp.name, [this](float newValue) {
        controllers.pitch_range_up = static_cast<int>(newValue);
    });

    parameters.mapTo(IDs::pitchRangeDown.name, [this](float newValue) {
        controllers.pitch_range_dn = static_cast<int>(newValue);
    });

    parameters.mapTo(IDs::pitchStep.name, [this](float newValue) {
        controllers.pitch_step = static_cast<int>(newValue);
    });
}

int DexedAudioProcessor::getNumPrograms() {
    return 32;
}

int DexedAudioProcessor::getCurrentProgram() {
    return currentProgram;
}

void DexedAudioProcessor::setCurrentProgram(int index) {
    index = index > 31 ? 31 : index;
    Program program = currentCart.unpackProgram(index);
    applyProgram(program);
    currentProgram = index;
}

const String DexedAudioProcessor::getProgramName(int index) {
    if (index >= 32)
        index = 31;
    return programNames[index];
}

void DexedAudioProcessor::changeProgramName(int index, const String& newName) {
}

void DexedAudioProcessor::setDxParameter(int offset, uint8_t value) {
    // Route the change through the APVTS parameter: the mapped listener updates
    // the model/voice (and echoes sysex out via setDxValue) while the bound UI
    // control follows automatically. Uses the same value conversion as
    // Program::pushToParameters(). A few offsets (e.g. osc key sync, operator
    // on/off) have no dedicated parameter and fall back to a direct model write.
    for (const auto &param : dxParameters) {
        if ( param.pos == offset ) {
            if ( juce::RangedAudioParameter *p = parameters.getParameter(param.name) ) {
                float displayValue = static_cast<float>(value - param.displayOffset);
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->convertTo0to1(displayValue));
                p->endChangeGesture();
                return;
            }
        }
    }
    setDxValue(offset, value);
}

void DexedAudioProcessor::setDxFunctionParameter(int param, uint8_t value) {
    auto setParam = [this](const MetaParameterID &id, float displayValue) {
        if ( juce::RangedAudioParameter *p = parameters.getParameter(id.name) ) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(displayValue));
            p->endChangeGesture();
        }
    };
    // ASSIGN values: b0 pitch, b1 amp, b2 EG bias
    auto setAssign = [&setParam, value](const MetaParameterID &pitch, const MetaParameterID &amp, const MetaParameterID &eg) {
        setParam(pitch, value & 1);
        setParam(amp, (value >> 1) & 1);
        setParam(eg, (value >> 2) & 1);
    };

    switch (param) {
        case 64: setParam(IDs::monoMode, value); break;
        case 65: // the DX7 bend range is the same up and down
            setParam(IDs::pitchRangeUp, value);
            setParam(IDs::pitchRangeDown, value);
            break;
        case 66: setParam(IDs::pitchStep, value); break;
        case 68: setParam(IDs::glissando, value); break;
        case 69: setParam(IDs::portamentoTm, value); break;
        case 70: setParam(IDs::modWheel, value); break;
        case 71: setAssign(IDs::modWheelPitch, IDs::modWheelAmp, IDs::modWheelEgBias); break;
        case 72: setParam(IDs::modFoot, value); break;
        case 73: setAssign(IDs::modFootPitch, IDs::modFootAmp, IDs::modFootEgBias); break;
        case 74: setParam(IDs::modBreath, value); break;
        case 75: setAssign(IDs::modBreathPitch, IDs::modBreathAmp, IDs::modBreathEgBias); break;
        case 76: setParam(IDs::modAftertouch, value); break;
        case 77: setAssign(IDs::modAftertouchPitch, IDs::modAftertouchAmp, IDs::modAftertouchEgBias); break;
        default:
            // 67 (portamento mode) has no equivalent in Dexed
            DXLOG("unsupported function parameter %d", param);
    }
}

void DexedAudioProcessor::setDxValue(int offset, int v) {
    if (offset < 0)
        return;

    if ( activeProgram[offset] != v ) {
        activeProgram[offset] = v;
    } else {
        return;
    }

    refreshVoice.set(true);

    // MIDDLE C (transpose)
    if (offset == 144)
        panic();

    if (!sendSysexChange)
        return;

    uint8 msg[7] = { 0xF0, 0x43, 0x10, offset > 127, 0, (uint8) v, 0xF7 };
    msg[2] = 0x10 | sysexComm.getChl();
    msg[4] = offset & 0x7F;

    if ( sysexComm.isOutputActive() ) {
        //TRACE("SENDING SYSEX: %.2X%.2X %.2X%.2X %.2X%.2X %.2X", msg[0], msg[1], msg[2], msg[3], msg[4], msg[5], msg[6]);
        sysexComm.send(MidiMessage(msg,7));
    }
}
