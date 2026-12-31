#pragma once

#include <algorithm>
#include <cmath>

enum class Action { ignore, cue, touch, release, move, fader };

struct Event {
    Action type;
    int value = 0;
};

inline Event decode(int status, int key, int value) {
    if (status == 0x90 && key == 12 && value)
        return {Action::cue};

    if ((status == 0x90 || status == 0x80) && key == 54)
        return {status == 0x90 && value ? Action::touch : Action::release};

    // Hosts can send these on transport stop while the deck is free-running.
    if (status == 0xb0 && (key == 120 || key == 123))
        return {Action::cue};

    if (status == 0xb0 && key == 34)
        return {Action::move, value - 64};

    if (status == 0xb6 && key == 31)
        return {Action::fader, value};

    return {Action::ignore};
}

struct Settings {
    double milliseconds = 1.5;
    int cut = 3;
    bool reverse = false;
};

class Deck {
    double rate = 48000, step = 1, target = 0, speed = 0, gain = 0;
    bool held = false, running = false;
    int fader = -1;

public:
    double position = 0;

    void prepare(double sourceRate, double hostRate) {
        rate = hostRate;
        step = sourceRate / hostRate;
        park(0);
    }

    void park(double cue) {
        target = position = cue;
        gain = speed = 0;
        held = running = false;
        fader = -1;
    }

    void handle(Event event, const Settings& settings, double cue) {
        switch (event.type) {
        case Action::cue:
            park(cue);
            break;

        case Action::touch:
            held = true;
            target = position;
            break;

        case Action::move:
            if (held)
                target += event.value * settings.milliseconds * rate * step / 1000;
            break;

        case Action::release:
            if (held) {
                held = false;
                running = true;
            }
            break;

        case Action::fader:
            fader = event.value;
            break;

        case Action::ignore:
            break;
        }
    }

    // Call once per stereo frame, after reading both channels at position.
    double advance(const Settings& settings, int length) {
        const auto ramp = 1000 / rate;
        if (held) {
            target = std::clamp(target, 0.0, double(length - 1));
            speed = (target - position) * std::min(1.0, ramp / 2);
            if (std::abs(target - position) < 0.001) {
                position = target;
                speed = 0;
            }
        } else if (running) {
            speed += std::clamp(step - speed, -step * ramp, step * ramp);
        }

        const auto distance = settings.reverse ? fader : 127 - fader;
        const auto open = fader >= 0 && distance >= settings.cut;
        const auto level = open ? std::min(1.0, std::abs(speed / step) * 50) : 0.0;
        gain += std::clamp(level - gain, -ramp, ramp);

        position += speed;
        if (position >= length || position < 0) {
            position = std::clamp(position, 0.0, double(length - 1));
            running = false;
            speed = 0;
        }

        return gain;
    }

    float read(const float* samples, int length) const {
        const auto i = int(position);
        const auto next = std::min(i + 1, length - 1);

        return float(samples[i] + (samples[next] - samples[i]) * (position - i));
    }
};
