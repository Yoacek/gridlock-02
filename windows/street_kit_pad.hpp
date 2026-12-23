#pragma once
#include <xinput.h>

// Runtime only: the original keyboard/mouse game works without an XInput DLL.
// A controller is read only while the actual game window has focus.
struct StreetKitPad {
  using Poll = DWORD (WINAPI*)(DWORD, XINPUT_STATE *);
  HMODULE dll = nullptr;
  Poll poll = nullptr;
  int device = -1;
  WORD previous = 0;
  bool needNeutral = true;
  double nextProbe = 0;
  StreetKitPad() {
    for (const wchar_t *name : {L"xinput1_4.dll", L"xinput9_1_0.dll"}) {
      dll = LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
      if (dll) {
        poll = reinterpret_cast<Poll>(GetProcAddress(dll,"XInputGetState"));
        if (poll) break;
        FreeLibrary(dll);
        dll = nullptr;
      }
    }
  }
  ~StreetKitPad() { if (dll) FreeLibrary(dll); }
  void step(Input &in, bool focused, double now) {
    in.wheelPad = in.wheelPadConnected = in.wheelPadConfirm = in.wheelPadCancel = false;
    in.wheelPadX = in.wheelPadY = 0;
    if (!poll || !focused) { needNeutral = true; return; }
    XINPUT_STATE s{};
    if (device >= 0 && poll((DWORD)device,&s) != ERROR_SUCCESS) {
      device = -1;
      needNeutral = true;
      nextProbe = now + .5;
      return;
    }
    if (device < 0 && now >= nextProbe) {
      nextProbe = now + .5;
      for (DWORD k=0;k<XUSER_MAX_COUNT;k++) {
        if (poll(k,&s)==ERROR_SUCCESS) { device=(int)k; break; }
      }
    }
    if (device < 0) return;
    const auto &p = s.Gamepad;
    const WORD buttons = p.wButtons;
    in.wheelPadConnected = true;
    if (needNeutral) {
      previous = buttons;
      needNeutral = (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER)!=0;
      if (needNeutral) return;
    }
    in.wheelPad = (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER)!=0;
    in.wheelPadX = std::clamp(p.sThumbRX / 32767.f,-1.f,1.f);
    in.wheelPadY = std::clamp(-p.sThumbRY / 32767.f,-1.f,1.f);
    const WORD pressed = buttons & ~previous;
    in.wheelPadConfirm = (pressed & XINPUT_GAMEPAD_A)!=0;
    in.wheelPadCancel = (pressed & XINPUT_GAMEPAD_B)!=0;
    previous=buttons;
  }
};
