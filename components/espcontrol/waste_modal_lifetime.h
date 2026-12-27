#pragma once
#include "modal_context_lifetime.h"
struct WasteCardCtx;
using WasteModalLifetime = espcontrol::ModalContextLifetime<WasteCardCtx>;
inline WasteModalLifetime& waste_modal_lifetime() {
  static WasteModalLifetime observer;
  return observer;
}
