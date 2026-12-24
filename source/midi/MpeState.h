#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

/**
 * MPE protocol state: the zone layout (configured by the user or by the controller with RPN
 * messages) and the last expression values received on each member channel. Those values are
 * kept per channel since controllers send them before the note-on they belong to.
 *
 * Only the member channels are managed here; the messages of a master channel are handled as
 * regular (global) midi messages. To be used by the audio thread only.
 */
class MpeState {
public:
    struct Expression {
        int bend = 0x2000;
        int pressure = 0;
        int timbre = 0;
    };

    enum class LayoutChange {
        none,
        bendRange,
        channels
    };

    bool isActive() const {
        return layout.isActive();
    }

    bool isMember(int channel) const {
        return layout.getLowerZone().isUsingChannelAsMemberChannel(channel) ||
               layout.getUpperZone().isUsingChannelAsMemberChannel(channel);
    }

    /**
     * Applies the user settings. Nothing is done if they are the same as the last call, so a
     * layout that was configured by the controller is preserved.
     */
    LayoutChange configure(bool enabled, int bendRange) {
        bool enabledChanged = enabled != userEnabled;
        bool rangeChanged = bendRange != userBendRange;
        userEnabled = enabled;
        userBendRange = bendRange;

        return update([&] {
            if ( enabledChanged ) {
                layout.clearAllZones();
                if ( enabled )
                    layout.setLowerZone(15, bendRange);
            } else if ( enabled && rangeChanged ) {
                auto zone = layout.getLowerZone();
                layout.setLowerZone(zone.numMemberChannels, bendRange, zone.masterPitchbendRange);
            }
        });
    }

    /**
     * Looks for the zone layout and the bend range messages (RPN) in the controller messages.
     */
    LayoutChange processController(const juce::MidiMessage &msg) {
        return update([&] { layout.processNextMidiEvent(msg); });
    }

    /**
     * Stores the expression values (bend, pressure, timbre) received on a member channel.
     * @return false if this is not a per-note expression message
     */
    bool processExpression(const juce::MidiMessage &msg) {
        if ( !isMember(msg.getChannel()) )
            return false;

        Expression &expression = channels[(size_t) msg.getChannel() - 1];
        if ( msg.isPitchWheel() )
            expression.bend = msg.getPitchWheelValue();
        else if ( msg.isChannelPressure() )
            expression.pressure = msg.getChannelPressureValue();
        else if ( msg.isControllerOfType(74) )
            expression.timbre = msg.getControllerValue();
        else if ( msg.isResetAllControllers() )
            expression = {};
        else
            return false;
        return true;
    }

    const Expression &getExpression(int channel) const {
        return channels[(size_t) channel - 1];
    }

    /**
     * Returns the pitch bend of a member channel, in the engine log frequency unit (1 << 24 is one octave).
     */
    int32_t getLogFreqBend(int channel) const {
        auto lower = layout.getLowerZone();
        auto zone = lower.isUsingChannelAsMemberChannel(channel) ? lower : layout.getUpperZone();
        float bend = (float) ((channels[(size_t) channel - 1].bend - 0x2000) << 11);
        return (int32_t) (bend * (float) zone.perNotePitchbendRange / 12.0);
    }

private:
    juce::MPEZoneLayout layout;
    std::array<Expression, 16> channels;
    bool userEnabled = false;
    int userBendRange = -1;

    template <typename Func>
    LayoutChange update(Func &&func) {
        auto lower = layout.getLowerZone();
        auto upper = layout.getUpperZone();
        func();
        auto newLower = layout.getLowerZone();
        auto newUpper = layout.getUpperZone();

        if ( lower.numMemberChannels != newLower.numMemberChannels || upper.numMemberChannels != newUpper.numMemberChannels ) {
            channels.fill({});
            return LayoutChange::channels;
        }
        return lower != newLower || upper != newUpper ? LayoutChange::bendRange : LayoutChange::none;
    }
};
