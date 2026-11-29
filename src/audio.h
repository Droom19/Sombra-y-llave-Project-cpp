// audio.h — sonidos generados por código (sin archivos externos).
//
// Uso:  playSound("disparo");      playSound("alerta", 0.5f);
// Nombres: disparo, disparo_enemigo, escopeta, impacto, golpe, dano, alerta,
//          llave, puerta, eliminado, jefe_derrotado
//
// Música: si existe assets/musica.ogg (o .mp3) se usa en bucle; si no, se genera una ambiental.
#pragma once
#include <string>

void initAudio();      // después de InitAudioDevice()
void unloadAudio();    // antes de CloseAudioDevice()
void updateAudio();    // cada frame (mantiene la música sonando)
void playSound(const std::string& name, float volume = 1.0f);
