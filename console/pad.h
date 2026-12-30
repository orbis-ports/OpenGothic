// Copyright (c) 2026 Mikołaj Mikołajczyk
// SPDX-License-Identifier: MIT
//
// The controller as a keyboard and a mouse, because OpenGothic reads nothing else. It puts SDL events in the queue
// from which the engine's platform reads those of real devices.
#pragma once

#include <SDL_stdinc.h>

class Pad {
  public:
    static void start();

    // The keys that the controller presses, as the [KEYS] section of Gothic.ini.
    static const char* const iniKeys;

  private:
    static Uint32 poll(Uint32 interval, void*);
  };
