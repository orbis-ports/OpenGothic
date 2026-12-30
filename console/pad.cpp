// Copyright (c) 2026 Mikołaj Mikołajczyk
// SPDX-License-Identifier: MIT
#include "pad.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <iterator>

// Cross and circle are the mouse buttons, because the game takes those for "yes" and "back" on every screen.
// Strafing is A and D, which are left and right in the menus too.
const char* const Pad::iniKeys =
  "[KEYS]\n"
  "keyUp=c8001100\n"
  "keyDown=d0001f00\n"
  "keyLeft=cb001000\n"
  "keyRight=cd001200\n"
  "keyStrafeLeft=1e00\n"
  "keyStrafeRight=2000\n"
  "keyAction=1d000c02\n"
  "keyActionLeft=2e00\n"
  "keyActionRight=2f00\n"
  "keyParade=0d02\n"
  "keySlow=2a00\n"
  "keySMove=3800\n"
  "keyWeapon=3900\n"
  "keySneak=2d00\n"
  "keyLook=1300\n"
  "keyLookFP=2100\n"
  "keyInventory=0f00\n"
  "keyShowStatus=3000\n"
  "keyShowLog=3100\n"
  "keyShowMap=3200\n"
  "keyHeal=2300\n"
  "keyPotion=1900\n";

namespace {

struct Button {
  SDL_GameControllerButton button;
  int                      code;
  int                      withL2;
  };

constexpr int OpenKeyboard = SDL_NUM_SCANCODES;

const Button buttons[] = {
  {SDL_CONTROLLER_BUTTON_A,             SDL_BUTTON_LEFT,       SDL_SCANCODE_1},
  {SDL_CONTROLLER_BUTTON_B,             SDL_BUTTON_RIGHT,      SDL_SCANCODE_2},
  {SDL_CONTROLLER_BUTTON_X,             SDL_SCANCODE_LALT,     SDL_SCANCODE_3},
  {SDL_CONTROLLER_BUTTON_Y,             SDL_SCANCODE_SPACE,    SDL_SCANCODE_4},
  {SDL_CONTROLLER_BUTTON_LEFTSHOULDER,  SDL_SCANCODE_C,        SDL_SCANCODE_5},
  {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_SCANCODE_V,        SDL_SCANCODE_6},
  {SDL_CONTROLLER_BUTTON_LEFTSTICK,     SDL_SCANCODE_X,        SDL_SCANCODE_X},
  {SDL_CONTROLLER_BUTTON_RIGHTSTICK,    SDL_SCANCODE_F,        SDL_SCANCODE_R},
  {SDL_CONTROLLER_BUTTON_START,         SDL_SCANCODE_ESCAPE,   SDL_SCANCODE_ESCAPE},
  {SDL_CONTROLLER_BUTTON_TOUCHPAD,      SDL_SCANCODE_TAB,      OpenKeyboard},
  {SDL_CONTROLLER_BUTTON_DPAD_UP,       SDL_SCANCODE_UP,       SDL_SCANCODE_M},
  {SDL_CONTROLLER_BUTTON_DPAD_DOWN,     SDL_SCANCODE_DOWN,     SDL_SCANCODE_H},
  {SDL_CONTROLLER_BUTTON_DPAD_LEFT,     SDL_SCANCODE_LEFT,     SDL_SCANCODE_B},
  {SDL_CONTROLLER_BUTTON_DPAD_RIGHT,    SDL_SCANCODE_RIGHT,    SDL_SCANCODE_N},
  };

constexpr float    StickPressed = 0.5f;
constexpr float    StickDead    = 0.15f;
constexpr float    LookSpeed    = 1.3f; // screen widths in a second
constexpr uint32_t RepeatAfter  = 400;
constexpr uint32_t RepeatEvery  = 120;
constexpr uint32_t PollEvery    = 8;
constexpr size_t   MaxInputs    = 32;
constexpr int      NameLength   = 64;

SDL_GameController* dev = nullptr;
uint32_t            lastTime = 0;
int                 sent[MaxInputs] = {};
uint32_t            repeatAt[MaxInputs] = {};

// Runs where the program reads its events.
int SDLCALL onDevice(void*, SDL_Event* e) {
  if(e->type==SDL_CONTROLLERDEVICEADDED && dev==nullptr) {
    dev = SDL_GameControllerOpen(e->cdevice.which);
    }
  else if(e->type==SDL_CONTROLLERDEVICEREMOVED && dev!=nullptr && !SDL_GameControllerGetAttached(dev)) {
    SDL_LockJoysticks();
    SDL_GameControllerClose(dev);
    dev = nullptr;
    SDL_UnlockJoysticks();
    }
  return 0;
  }

float axis(SDL_GameControllerAxis a) {
  return float(SDL_GameControllerGetAxis(dev,a))/32767.f;
  }

// Codes below SDL_SCANCODE_A are the SDL_BUTTON_ values of the mouse.
void send(uint32_t window, int code, bool down, bool repeat = false) {
  SDL_Event e = {};
  if(code<SDL_SCANCODE_A) {
    e.type            = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.windowID = window;
    e.button.button   = uint8_t(code);
    e.button.state    = down ? SDL_PRESSED : SDL_RELEASED;
    } else {
    e.type                = down ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.windowID        = window;
    e.key.state           = down ? SDL_PRESSED : SDL_RELEASED;
    e.key.repeat          = repeat;
    e.key.keysym.scancode = SDL_Scancode(code);
    }
  SDL_PushEvent(&e);
  }

// The game does not say when it waits for a text, so a button does. What is typed replaces the text that is there.
void openKeyboard(uint32_t window) {
  for(int i=0; i<NameLength; ++i) {
    send(window,SDL_SCANCODE_BACKSPACE,true);
    send(window,SDL_SCANCODE_BACKSPACE,false);
    }
  SDL_StartTextInput();
  }

}

void Pad::start() {
  SDL_SetMainReady();
  SDL_AddEventWatch(onDevice,nullptr);
  if(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER)==0)
    SDL_AddTimer(PollEvery,poll,nullptr);
  }

Uint32 Pad::poll(Uint32, void*) {
  SDL_Window* window = SDL_GetKeyboardFocus();
  if(window==nullptr)
    return PollEvery;
  const uint32_t id  = SDL_GetWindowID(window);
  const uint32_t now = SDL_GetTicks();
  const float    dt  = float(std::min(now-lastTime,100u))/1000.f;
  lastTime = now;

  int want[MaxInputs] = {};
  SDL_FPoint look = {0,0};
  SDL_LockJoysticks();
  if(dev!=nullptr && !SDL_IsScreenKeyboardShown(window)) {
    size_t n = 0;
    const bool l2 = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)>StickPressed;
    for(auto& b:buttons) {
      if(SDL_GameControllerGetButton(dev,b.button)) {
        // a button that is down keeps the key it began with
        const bool held = sent[n]==b.code || sent[n]==b.withL2;
        want[n] = held ? sent[n] : (l2 ? b.withL2 : b.code);
        }
      ++n;
      }
    const float x = axis(SDL_CONTROLLER_AXIS_LEFTX), y = axis(SDL_CONTROLLER_AXIS_LEFTY);
    want[n++] = y<-StickPressed ? SDL_SCANCODE_W : 0;
    want[n++] = y> StickPressed ? SDL_SCANCODE_S : 0;
    want[n++] = x<-StickPressed ? SDL_SCANCODE_A : 0;
    want[n++] = x> StickPressed ? SDL_SCANCODE_D : 0;
    want[n++] = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>StickPressed ? SDL_SCANCODE_LSHIFT : 0;

    const float rx  = axis(SDL_CONTROLLER_AXIS_RIGHTX), ry = axis(SDL_CONTROLLER_AXIS_RIGHTY);
    const float len = std::min(std::hypot(rx,ry),1.f);
    if(len>StickDead) {
      const float v = (len-StickDead)/(1.f-StickDead);
      look = {rx/len*v*v*LookSpeed*dt, ry/len*v*v*LookSpeed*dt};
      }
    }
  SDL_UnlockJoysticks();

  // The buttons that close the on-screen keyboard are not for the game.
  static bool wait = false;
  const bool  any  = std::any_of(std::begin(want),std::end(want),[](int i) { return i!=0; });
  wait = SDL_IsScreenKeyboardShown(window) || (wait && any);
  if(wait)
    std::fill(std::begin(want),std::end(want),0);

  for(size_t i=0; i<MaxInputs; ++i) {
    if(want[i]!=sent[i]) {
      if(sent[i]==OpenKeyboard)
        ; // nothing to release
      else if(sent[i]!=0)
        send(id,sent[i],false);
      if(want[i]==OpenKeyboard)
        openKeyboard(id);
      else if(want[i]!=0)
        send(id,want[i],true);
      sent[i]     = want[i];
      repeatAt[i] = now+RepeatAfter;
      }
    else if(sent[i]>=SDL_SCANCODE_A && sent[i]!=OpenKeyboard && int32_t(now-repeatAt[i])>=0) {
      send(id,sent[i],true,true);
      repeatAt[i] = now+RepeatEvery;
      }
    }

  int w = 0;
  SDL_GetWindowSize(window,&w,nullptr);
  static SDL_FPoint rest = {0,0};
  rest.x += look.x*float(w);
  rest.y += look.y*float(w);
  SDL_Event m = {};
  m.type            = SDL_MOUSEMOTION;
  m.motion.windowID = id;
  m.motion.xrel     = int(rest.x);
  m.motion.yrel     = int(rest.y);
  if(m.motion.xrel!=0 || m.motion.yrel!=0) {
    rest.x -= float(m.motion.xrel);
    rest.y -= float(m.motion.yrel);
    SDL_GetMouseState(&m.motion.x,&m.motion.y);
    SDL_PushEvent(&m);
    }
  return PollEvery;
  }
