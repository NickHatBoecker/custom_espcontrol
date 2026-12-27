#pragma once
#include "modal_context_lifetime.h"
struct LightsOnCardCtx;
using LightsOnModalLifetime = espcontrol::ModalContextLifetime<LightsOnCardCtx>;
inline LightsOnModalLifetime& lights_on_modal_lifetime() {
  static LightsOnModalLifetime observer;
  return observer;
}
