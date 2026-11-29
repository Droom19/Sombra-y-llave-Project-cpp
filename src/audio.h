// audio.h — sound effects generated in code (no external files).
//
// Usage:  playSound("shoot");      playSound("alert", 0.5f);
// Names: shoot, enemy_shoot, shotgun, impact, hit, hurt, alert,
//        key, door, enemy_down, boss_down
//
// Music: if assets/music.ogg (or .mp3) exists it is looped; otherwise an ambient track is generated.
#pragma once
#include <string>

void initAudio();      // after InitAudioDevice()
void unloadAudio();    // before CloseAudioDevice()
void updateAudio();    // every frame (keeps the music playing)
void playSound(const std::string& name, float volume = 1.0f);
