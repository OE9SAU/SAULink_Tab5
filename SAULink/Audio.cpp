#include "Audio.h"
#include "PcmBoost.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {
bool setCodecGain(unsigned step) {
    constexpr uint8_t address = 0x40;
    constexpr uint32_t busRate = 400000;
    for (uint8_t reg : {0x43, 0x44}) {
        uint8_t before = 0;
        uint8_t after = 0;
        if (!M5.In_I2C.readRegister(address, reg, &before, 1, busRate)) return false;
        const uint8_t requested = (before & 0xf0) | step;
        if (!M5.In_I2C.writeRegister8(address, reg, requested, busRate) ||
            !M5.In_I2C.readRegister(address, reg, &after, 1, busRate) ||
            after != requested) return false;
    }
    return true;
}
}

bool Audio::begin() {
    int error = 0;
    encoder = opus_encoder_create(Rate, 1, OPUS_APPLICATION_VOIP, &error);
    decoder = opus_decoder_create(Rate, 1, &error);
    if (!encoder || !decoder) return false;
    opus_encoder_ctl(encoder, OPUS_SET_BITRATE(20000));
    opus_encoder_ctl(encoder, OPUS_SET_COMPLEXITY(0));
    opus_encoder_ctl(encoder, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
    M5.Mic.end();
    playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
    return playback && M5.Mic.isEnabled();
}

void Audio::onCapture(void* buffer, size_t count) {
    if (!captureRunning.load(std::memory_order_acquire)) return;
    const auto write = captured.load(std::memory_order_relaxed);
    if (write - consumed.load(std::memory_order_acquire) < CaptureQueueSize) {
        auto& frame = captureQueue[write % CaptureQueueSize];
        std::copy_n(static_cast<const int16_t*>(buffer), frame.size(), frame.data());
        captured.store(write + 1, std::memory_order_release);
    } else {
        lostFrames.fetch_add(1, std::memory_order_relaxed);
    }
    if (captureRunning.load(std::memory_order_acquire) &&
        !M5.Mic.record(static_cast<int16_t*>(buffer), count, Rate, true))
        lostFrames.fetch_add(1, std::memory_order_relaxed);
}

bool Audio::transmit(bool enable) {
    if (tx == enable) return tx;
    if (enable) {
        if (!encoder) return false;
        M5.Speaker.stop();
        M5.Speaker.end();
        playback = false;
        receiveQueue.clear();
        auto config = M5.Mic.config();
        config.sample_rate = Rate;
        config.magnification = 2;
        config.over_sampling = 1;
        config.dma_buf_len = Rate / 100; // 10 ms per descriptor.
        config.dma_buf_count = 8;
        config.noise_filter_level = 0;
        config.input_channel = m5::input_channel_t::input_stereo;
        M5.Mic.config(config);
        captured.store(0);
        consumed.store(0);
        lostFrames.store(0);
        measuredFrames = peak = clipped = 0;
        microphone = M5.Mic.begin() && M5.Mic.isEnabled() && setCodecGain(tuning.codecGain);
        opus_encoder_ctl(encoder, OPUS_RESET_STATE);
        if (microphone) {
            M5.Mic.setBufferReleaseCallback(this, [](void* context, void* buffer, size_t count) {
                static_cast<Audio*>(context)->onCapture(buffer, count);
            });
            captureRunning.store(true, std::memory_order_release);
            for (auto& buffer : capture)
                microphone = microphone && M5.Mic.record(buffer.data(), buffer.size(), Rate, true);
        }
        tx = microphone;
        if (!tx) {
            captureRunning.store(false, std::memory_order_release);
            M5.Mic.end();
            M5.Mic.setBufferReleaseCallback(nullptr, nullptr);
            playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
            puts("SAULink: ES7210-Mikrofonstart fehlgeschlagen");
        }
    } else {
        captureRunning.store(false, std::memory_order_release);
        M5.Mic.end();
        M5.Mic.setBufferReleaseCallback(nullptr, nullptr);
        tx = microphone = false;
        printf("SAULink: ausgelassene Aufnahmeframes=%u\n", lostFrames.load());
        digitSamples = 0;
        toneOnly = false;
        playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
        if (decoder) opus_decoder_ctl(decoder, OPUS_RESET_STATE);
    }
    return tx;
}

void Audio::receive(const uint8_t* data, size_t size) {
    if (tx || !decoder || !playback) return;
    if (receiveQueue.size() >= 5) receiveQueue.pop_front();
    receiveQueue.emplace_back();
    auto& packet = receiveQueue.back();
    int result = opus_decode(decoder, data, size, packet.pcm.data(), packet.pcm.size(), 0);
    if (result <= 0) { receiveQueue.pop_back(); return; }
    packet.size = result;
    for (unsigned i = 0; i < packet.size; ++i)
        rxPeaks.before = std::max(rxPeaks.before, unsigned(std::abs(int(packet.pcm[i]))));
    boostPcm(packet.pcm.data(), packet.size, tuning.rxBoost);
    for (unsigned i = 0; i < packet.size; ++i)
        rxPeaks.after = std::max(rxPeaks.after, unsigned(std::abs(int(packet.pcm[i]))));
}

void Audio::endReceive() {
    if (decoder) opus_decoder_ctl(decoder, OPUS_RESET_STATE);
}

void Audio::encode() {
    uint8_t opus[512];
    if (digitSamples) {
        const unsigned start = Rate / 10 - digitSamples;
        for (unsigned i = 0; i < Frame; ++i) {
            const float time = float(start + i) * (2.f * 3.14159265f / Rate);
            mic[i] = 7000.f * (std::sin(time * row) + std::sin(time * column));
        }
        digitSamples -= Frame;
    } else if (toneOnly) {
        mic.fill(0);
    } else {
        for (auto& sample : mic) {
            const int adjusted = int(sample) * int(gain) / 100;
            sample = adjusted;
        }
        boostPcm(mic.data(), mic.size(), tuning.micBoost);
        if (++measuredFrames == 50) {
            printf("SAULink: Mikrofon 1s, Peak=%u/32768, Clipping=%u/16000\n", peak, clipped);
            measuredFrames = peak = clipped = 0;
        }
    }
    const auto size = opus_encode(encoder, mic.data(), mic.size(), opus, sizeof(opus));
    static bool reportedStack = false;
    if (size > 0 && !reportedStack) {
        reportedStack = true;
        printf("SAULink: Opus TX OK, Stackreserve mindestens %u Bytes\n",
               static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
    }
    if (size > 0 && send) send(opus, size);
}

void Audio::poll() {
    if (tx && microphone) {
        for (unsigned budget = 0; budget < 4; ++budget) {
            const auto read = consumed.load(std::memory_order_relaxed);
            if (read == captured.load(std::memory_order_acquire)) break;
            const auto& frame = captureQueue[read % CaptureQueueSize];
            const bool voice = !toneOnly;
            for (size_t i = 0; i < Frame; ++i) {
                const int left = frame[2 * i];
                const int right = frame[2 * i + 1];
                mic[i] = (left + right) / 2;
                if (voice) {
                    const unsigned framePeak = std::max(std::abs(left), std::abs(right));
                    peak = std::max(peak, framePeak);
                    clipped += framePeak >= 32700;
                }
            }
            consumed.store(read + 1, std::memory_order_release);
            encode();
        }
    } else if (playback && !receiveQueue.empty() && M5.Speaker.isPlaying(0) < 2) {
        const auto& next = receiveQueue.front();
        auto& buffer = speaker[speakerSlot];
        std::copy_n(next.pcm.data(), next.size, buffer.data());
        if (M5.Speaker.playRaw(buffer.data(), next.size, Rate, false, 1, 0)) {
            speakerSlot = (speakerSlot + 1) % speaker.size();
            receiveQueue.pop_front();
        }
    }
}

void Audio::dtmf(char digit) {
    constexpr char keys[] = "123A456B789C*0#D";
    constexpr int rows[] = {697, 770, 852, 941};
    constexpr int columns[] = {1209, 1336, 1477, 1633};
    const char* key = std::strchr(keys, digit);
    if (!tx || !key || !digit || digitSamples) return;
    const auto index = key - keys;
    row = rows[index / 4];
    column = columns[index % 4];
    toneOnly = true;
    digitSamples = Rate / 10;
}
