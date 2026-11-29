// audio.cpp — generamos las ondas de sonido muestra a muestra.
//
// Un sonido digital es una lista de números (muestras) entre -1 y 1, 44100 por segundo.
// Cada sonido se define con una función f(t) que da el valor de la onda en el instante t.
#include "audio.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <vector>
#include "raylib.h"

namespace {

constexpr int SAMPLE_RATE = 44100;
constexpr int ALIASES = 4;   // copias de cada sonido para que puedan sonar varias a la vez

// Cada sonido tiene varias "copias" (alias) que comparten los datos; se usan por turnos
struct SoundSet {
    Sound base{};
    std::vector<Sound> aliases;
    int next = 0;
};
std::map<std::string, SoundSet> sounds;

Music music{};
std::vector<unsigned char> musicData;   // la música debe seguir en memoria mientras suena
bool audioReady = false;

// --- Pequeñas "piezas" para construir sonidos ------------------------------
float noise() { return GetRandomValue(-1000, 1000) / 1000.0f; }                 // ruido blanco
float sine(float freq, float t) { return std::sin(2.0f * PI * freq * t); }      // onda senoidal (suave)
float square(float freq, float t) { return std::fmod(freq * t, 1.0f) < 0.5f ? 1.0f : -1.0f; } // onda cuadrada (retro)
float decay(float t, float speed) { return std::exp(-t * speed); }              // se apaga con el tiempo

// Crea las muestras de 16 bits a partir de la función f(t)
std::vector<int16_t> makeSamples(float seconds, const std::function<float(float)>& f) {
    int count = (int)(seconds * SAMPLE_RATE);
    std::vector<int16_t> s(count);
    for (int i = 0; i < count; i++) {
        float t = (float)i / SAMPLE_RATE;
        float v = f(t);
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        // Pequeño fundido al final para que no haga "clic"
        float fadeOut = std::fmin(1.0f, (count - i) / 200.0f);
        s[i] = (int16_t)(v * fadeOut * 32000);
    }
    return s;
}

// Convierte las muestras en un Sound de raylib y lo guarda con su nombre
void addSound(const std::string& name, float seconds, const std::function<float(float)>& f) {
    std::vector<int16_t> samples = makeSamples(seconds, f);
    Wave w{};
    w.frameCount = (unsigned int)samples.size();
    w.sampleRate = SAMPLE_RATE;
    w.sampleSize = 16;
    w.channels   = 1;
    w.data       = samples.data();
    SoundSet set;
    set.base = LoadSoundFromWave(w);   // raylib copia los datos, así que 'samples' se puede borrar
    for (int i = 0; i < ALIASES; i++) set.aliases.push_back(LoadSoundAlias(set.base));
    sounds[name] = set;
}

// Música propia: si junto al ejecutable hay assets/musica.ogg (o .mp3), se usa esa.
// Devuelve false si no hay archivo o no se pudo cargar.
bool loadCustomMusic() {
    const char* names[] = {"assets/musica.ogg", "assets/musica.mp3"};
    for (const char* name : names) {
        std::string path = std::string(GetApplicationDirectory()) + name;
        if (!FileExists(path.c_str())) continue;
        music = LoadMusicStream(path.c_str());
        if (!IsMusicValid(music)) continue;
        music.looping = true;
        SetMusicVolume(music, 0.45f);
        PlayMusicStream(music);
        return true;
    }
    return false;
}

// Música ambiental generada: un zumbido grave de maquinaria con pulsos lentos (8 s en bucle).
// raylib reproduce música desde un archivo; aquí armamos un archivo WAV en memoria.
void createMusic() {
    if (loadCustomMusic()) return;
    const float seconds = 8.0f;
    std::vector<int16_t> s = makeSamples(seconds, [](float t) {
        float drone = 0.30f * sine(55, t) + 0.18f * sine(82.5f, t) + 0.08f * sine(110.3f, t);
        float pulse = 0.5f + 0.5f * std::sin(2 * PI * t / 4.0f);          // sube y baja cada 4 s
        float hum   = 0.04f * square(220, t) * (0.5f + 0.5f * sine(0.25f, t));
        return (drone * (0.6f + 0.4f * pulse) + hum) * 0.6f;
    });
    // Cabecera WAV (44 bytes) + datos
    uint32_t dataBytes = (uint32_t)(s.size() * 2);
    musicData.resize(44 + dataBytes);
    unsigned char* p = musicData.data();
    auto put32 = [&](int off, uint32_t v) { std::memcpy(p + off, &v, 4); };
    auto put16 = [&](int off, uint16_t v) { std::memcpy(p + off, &v, 2); };
    std::memcpy(p, "RIFF", 4);      put32(4, 36 + dataBytes);
    std::memcpy(p + 8, "WAVEfmt ", 8);
    put32(16, 16); put16(20, 1); put16(22, 1);                 // PCM, mono
    put32(24, SAMPLE_RATE); put32(28, SAMPLE_RATE * 2);        // frecuencia, bytes por segundo
    put16(32, 2); put16(34, 16);                               // bytes por muestra, bits
    std::memcpy(p + 36, "data", 4); put32(40, dataBytes);
    std::memcpy(p + 44, s.data(), dataBytes);

    music = LoadMusicStreamFromMemory(".wav", musicData.data(), (int)musicData.size());
    music.looping = true;
    SetMusicVolume(music, 0.45f);
    PlayMusicStream(music);
}

} // namespace

void initAudio() {
    if (!IsAudioDeviceReady()) return;   // sin tarjeta de sonido el juego sigue funcionando

    addSound("disparo", 0.18f, [](float t) {                 // tu arma: chasquido + golpe grave
        return 0.7f * noise() * decay(t, 28) + 0.6f * sine(140 - 200 * t, t) * decay(t, 18);
    });
    addSound("disparo_enemigo", 0.16f, [](float t) {         // láser retro que baja de tono
        return 0.35f * square(700 - 2800 * t, t) * decay(t, 14) + 0.3f * noise() * decay(t, 40);
    });
    addSound("escopeta", 0.32f, [](float t) {                // ruido más largo y grave
        return 0.8f * noise() * decay(t, 12) + 0.6f * sine(80, t) * decay(t, 10);
    });
    addSound("impacto", 0.06f, [](float t) {                 // bala contra metal: "tic"
        return 0.5f * noise() * decay(t, 70) + 0.3f * sine(2400, t) * decay(t, 60);
    });
    addSound("golpe", 0.14f, [](float t) {                   // golpe cuerpo a cuerpo / abatir
        return 0.9f * sine(90 - 120 * t, t) * decay(t, 22) + 0.4f * noise() * decay(t, 35);
    });
    addSound("dano", 0.25f, [](float t) {                    // recibes daño: zumbido que baja
        return 0.45f * square(260 - 500 * t, t) * decay(t, 9);
    });
    addSound("alerta", 0.32f, [](float t) {                  // un enemigo te detecta: dos pitidos
        float f = (t < 0.13f) ? 880.0f : 1175.0f;
        return (t < 0.12f || (t > 0.15f && t < 0.30f)) ? 0.35f * square(f, t) : 0.0f;
    });
    addSound("llave", 0.45f, [](float t) {                   // arpegio brillante
        float f = (t < 0.12f) ? 660.0f : (t < 0.24f ? 880.0f : 1320.0f);
        return 0.45f * sine(f, t) * decay(std::fmod(t, 0.12f), 8);
    });
    addSound("puerta", 0.7f, [](float t) {                   // motor que sube + campanita
        float motor = 0.35f * square(120 + 500 * t, t) * decay(t, 3);
        float bell  = (t > 0.45f) ? 0.4f * sine(1320, t) * decay(t - 0.45f, 6) : 0.0f;
        return motor + bell;
    });
    addSound("eliminado", 0.35f, [](float t) {               // crujido + tono que cae
        return 0.6f * noise() * decay(t, 14) + 0.35f * square(300 - 600 * t, t) * decay(t, 8);
    });
    addSound("jefe_derrotado", 1.6f, [](float t) {           // explosión larga + acorde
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
    if (it == sounds.end()) return;     // nombre desconocido: no suena nada
    SoundSet& set = it->second;
    Sound& s = set.aliases[set.next];
    set.next = (set.next + 1) % ALIASES;
    SetSoundVolume(s, volume);
    PlaySound(s);
}
