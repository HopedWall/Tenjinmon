#pragma once
// Controller remapping and keyboard / mouse buttons, from the settings file (see controls.cpp)
namespace input {
struct Pad;
}

namespace controls {
void Load(const void* table);  // GameInfo::load
void Save(void* table);        // GameInfo::save
void Pad(int port, input::Pad& pad);  // GameInfo::pad
}  // namespace controls
