// audio.h — sonidos generados por código (sin archivos externos).
//
// Uso:  playSound("disparo");      playSound("alerta", 0.5f);
// Nombres: disparo, disparo_enemigo, escopeta, impacto, golpe, dano, alerta,
//          llave, puerta, eliminado, jefe_derrotado
#pragma once
#include <string>

void initAudio();      // después de InitAudioDevice()
void unloadAudio();    // antes de CloseAudioDevice()
void updateAudio();    // cada frame (mantiene la música sonando)
void playSound(const std::string& name, float volume = 1.0f);
