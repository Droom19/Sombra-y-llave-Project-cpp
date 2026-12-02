// audio.cpp — we generate the sound waves sample by sample.
//
// A digital sound is a list of numbers (samples) between -1 and 1, 44100 per second.
// Each sound is defined by a function f(t) that gives the value of the wave at time t.
#include "audio.h"
#include "embedded.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <vector>
#include "raylib.h"

namespace {

constexpr int SAMPLE_RATE = 44100;
constexpr int ALIASES = 4;   // copies of each sound so several can play at once

// Each sound has several "copies" (aliases) sharing the data; they are used in turn
struct SoundSet {
    Sound base{};
    std::vector<Sound> aliases;
    int next = 0;
};
std::map<std::string, SoundSet> sounds;

Music music{};
std::vector<unsigned char> musicData;   // the music must stay in memory while it plays
bool audioReady = false;

// --- Small "building blocks" for sounds -----------------------------------
float noise() { return GetRandomValue(-1000, 1000) / 1000.0f; }                 // white noise
float sine(float freq, float t) { return std::sin(2.0f * PI * freq * t); }      // sine wave (smooth)
float square(float freq, float t) { return std::fmod(freq * t, 1.0f) < 0.5f ? 1.0f : -1.0f; } // square wave (retro)
float decay(float t, float speed) { return std::exp(-t * speed); }              // fades out over time

// Creates the 16-bit samples from the function f(t)
std::vector<int16_t> makeSamples(float seconds, const std::function<float(float)>& f) {
    int count = (int)(seconds * SAMPLE_RATE);
    std::vector<int16_t> s(count);
    for (int i = 0; i < count; i++) {
        float t = (float)i / SAMPLE_RATE;
        float v = f(t);
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        // Short fade at the end so it doesn't "click"
        float fadeOut = std::fmin(1.0f, (count - i) / 200.0f);
        s[i] = (int16_t)(v * fadeOut * 32000);
    }
    return s;
}

// Turns the samples into a raylib Sound and stores it under its name
void addSound(const std::string& name, float seconds, const std::function<float(float)>& f) {
    std::vector<int16_t> samples = makeSamples(seconds, f);
    Wave w{};
    w.frameCount = (unsigned int)samples.size();
    w.sampleRate = SAMPLE_RATE;
    w.sampleSize = 16;
    w.channels   = 1;
    w.data       = samples.data();
    SoundSet set;
    set.base = LoadSoundFromWave(w);   // raylib copies the data, so 'samples' can be freed
    for (int i = 0; i < ALIASES; i++) set.aliases.push_back(LoadSoundAlias(set.base));
    sounds[name] = set;
}

// Starts the loaded music in a loop
void playLoadedMusic() {
    music.looping = true;
    SetMusicVolume(music, 0.45f);
    PlayMusicStream(music);
}

// Custom music: first a file next to the executable (assets/music.ogg or .mp3),
// then the music embedded inside the .exe (see resources.rc).
// Returns false if neither is available.
bool loadCustomMusic() {
    const char* names[] = {"assets/music.ogg", "assets/music.mp3"};
    for (const char* name : names) {
        std::string path = std::string(GetApplicationDirectory()) + name;
        if (!FileExists(path.c_str())) continue;
        music = LoadMusicStream(path.c_str());
        if (!IsMusicValid(music)) continue;
        playLoadedMusic();
        return true;
    }
    const unsigned char* data = nullptr;
    int size = 0;
    if (getEmbeddedMusic(&data, &size)) {
        music = LoadMusicStreamFromMemory(".mp3", data, size);
        if (IsMusicValid(music)) {
            playLoadedMusic();
            return true;
        }
    }
    return false;
}

// Generated ambient music: a low machinery hum with slow pulses (8 s loop).
// raylib plays music from a file; here we build a WAV file in memory.
void createMusic() {
    if (loadCustomMusic()) return;
    const float seconds = 8.0f;
    std::vector<int16_t> s = makeSamples(seconds, [](float t) {
        float drone = 0.30f * sine(55, t) + 0.18f * sine(82.5f, t) + 0.08f * sine(110.3f, t);
        float pulse = 0.5f + 0.5f * std::sin(2 * PI * t / 4.0f);          // rises and falls every 4 s
        float hum   = 0.04f * square(220, t) * (0.5f + 0.5f * sine(0.25f, t));
        return (drone * (0.6f + 0.4f * pulse) + hum) * 0.6f;
    });
    // WAV header (44 bytes) + data
    uint32_t dataBytes = (uint32_t)(s.size() * 2);
    musicData.resize(44 + dataBytes);
    unsigned char* p = musicData.data();
    auto put32 = [&](int off, uint32_t v) { std::memcpy(p + off, &v, 4); };
    auto put16 = [&](int off, uint16_t v) { std::memcpy(p + off, &v, 2); };
    std::memcpy(p, "RIFF", 4);      put32(4, 36 + dataBytes);
    std::memcpy(p + 8, "WAVEfmt ", 8);
    put32(16, 16); put16(20, 1); put16(22, 1);                 // PCM, mono
    put32(24, SAMPLE_RATE); put32(28, SAMPLE_RATE * 2);        // sample rate, bytes per second
    put16(32, 2); put16(34, 16);                               // bytes per sample, bits
    std::memcpy(p + 36, "data", 4); put32(40, dataBytes);
    std::memcpy(p + 44, s.data(), dataBytes);

    music = LoadMusicStreamFromMemory(".wav", musicData.data(), (int)musicData.size());
    music.looping = true;
    SetMusicVolume(music, 0.45f);
    PlayMusicStream(music);
}

} // namespace

void initAudio() {
    if (!IsAudioDeviceReady()) return;   // without a sound card the game still works

    addSound("shoot", 0.18f, [](float t) {                 // your gun: crack + low thump
        return 0.7f * noise() * decay(t, 28) + 0.6f * sine(140 - 200 * t, t) * decay(t, 18);
    });
    addSound("enemy_shoot", 0.16f, [](float t) {         // retro laser that drops in pitch
        return 0.35f * square(700 - 2800 * t, t) * decay(t, 14) + 0.3f * noise() * decay(t, 40);
    });
    addSound("shotgun", 0.32f, [](float t) {                // longer, lower noise
        return 0.8f * noise() * decay(t, 12) + 0.6f * sine(80, t) * decay(t, 10);
    });
    addSound("impact", 0.06f, [](float t) {                 // bullet against metal: "tick"
        return 0.5f * noise() * decay(t, 70) + 0.3f * sine(2400, t) * decay(t, 60);
    });
    addSound("hit", 0.14f, [](float t) {                   // melee hit / takedown
        return 0.9f * sine(90 - 120 * t, t) * decay(t, 22) + 0.4f * noise() * decay(t, 35);
    });
    addSound("hurt", 0.25f, [](float t) {                    // you take damage: descending buzz
        return 0.45f * square(260 - 500 * t, t) * decay(t, 9);
    });
    addSound("alert", 0.32f, [](float t) {                  // an enemy spots you: two beeps
        float f = (t < 0.13f) ? 880.0f : 1175.0f;
        return (t < 0.12f || (t > 0.15f && t < 0.30f)) ? 0.35f * square(f, t) : 0.0f;
    });
    addSound("key", 0.45f, [](float t) {                   // bright arpeggio
        float f = (t < 0.12f) ? 660.0f : (t < 0.24f ? 880.0f : 1320.0f);
        return 0.45f * sine(f, t) * decay(std::fmod(t, 0.12f), 8);
    });
    addSound("door", 0.7f, [](float t) {                   // rising motor + little chime
        float motor = 0.35f * square(120 + 500 * t, t) * decay(t, 3);
        float bell  = (t > 0.45f) ? 0.4f * sine(1320, t) * decay(t - 0.45f, 6) : 0.0f;
        return motor + bell;
    });
    addSound("enemy_down", 0.35f, [](float t) {               // crunch + falling tone
        return 0.6f * noise() * decay(t, 14) + 0.35f * square(300 - 600 * t, t) * decay(t, 8);
    });
    addSound("boss_down", 1.6f, [](float t) {           // long explosion + chord
        float boom  = 0.8f * noise() * decay(t, 3) + 0.6f * sine(45, t) * decay(t, 2);
        float chord = (t > 0.5f) ? 0.2f * (sine(440, t) + sine(554, t) + sine(659, t)) * decay(t - 0.5f, 2) : 0.0f;
        return boom + chord;
    });

    createMusic();
    audioReady = true;
}

void unloadAudio() {
    if (!audioReady) return;
    for (auto& [name, set] : sounds) {
        for (Sound& a : set.aliases) UnloadSoundAlias(a);
        UnloadSound(set.base);
    }
    sounds.clear();
    UnloadMusicStream(music);
    audioReady = false;
}

void updateAudio() {
    if (audioReady) UpdateMusicStream(music);
}

void playSound(const std::string& name, float volume) {
    if (!audioReady) return;
    auto it = sounds.find(name);
    if (it == sounds.end()) return;     // unknown name: nothing plays
    SoundSet& set = it->second;
    Sound& s = set.aliases[set.next];
    set.next = (set.next + 1) % ALIASES;
    SetSoundVolume(s, volume);
    PlaySound(s);
}
