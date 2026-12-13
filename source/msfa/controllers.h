/*
 * Copyright 2013 Google Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef __CONTROLLERS_H
#define __CONTROLLERS_H

#include "synth.h"
#include "../debugger/Logger.h"
#include <stdio.h>
#include <string.h>
#include <bitset>

#ifdef _WIN32
#define snprintf _snprintf
#endif

// State of MIDI controllers

class FmCore;

struct FmMod {
    int range = 0;
    bool pitch = false;
    bool amp = false;
    bool eg = false;
};

// Modulation amounts resulting from all the controllers
struct FmModAmount {
    int amp = 0;
    int pitch = 0;
    int eg = 0;
};

class Controllers {
    static void applyMod(int cc, const FmMod &mod, FmModAmount &amount) {
        float range = 0.01 * mod.range;
        int total = cc * range;
        if ( mod.amp )
            amount.amp = max(amount.amp, total);
        
        if ( mod.pitch )
            amount.pitch = max(amount.pitch, total);
        
        if ( mod.eg )
            amount.eg = max(amount.eg, total);
    }
    
public:
    int pitch_cc;
    int pitch_range_up;
    int pitch_range_dn;
    int pitch_step;

    FmModAmount mod;
    
    int aftertouch_cc;
    int breath_cc;
    int foot_cc;
    int modwheel_cc;
    bool portamento_enable_cc;
    int32_t portamento_cc;
    bool portamento_gliss_cc;

    int masterTune;

    bool transpose12AsScale = true;

    FmMod wheel;
    FmMod foot;
    FmMod breath;
    FmMod at;
    
    // Modulation amounts for a note that has its own pressure and timbre (per-note
    // expression). Pressure acts as aftertouch and timbre as the foot controller.
    FmModAmount noteMod(int pressure, int timbre) const {
        FmModAmount amount;
        
        applyMod(modwheel_cc, wheel, amount);
        applyMod(breath_cc, breath, amount);
        applyMod(max(foot_cc, timbre), foot, amount);
        applyMod(max(aftertouch_cc, pressure), at, amount);
        
        if ( ! ((wheel.eg || foot.eg) || (breath.eg || at.eg)) )
            amount.eg = 127;
        
        return amount;
    }

    void refresh() {
        mod = noteMod(0, 0);
    }
    
    FmCore *core;
};

#endif  // __CONTROLLERS_H

