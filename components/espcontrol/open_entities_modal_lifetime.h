#pragma once
#include "modal_context_lifetime.h"
struct OpenEntitiesCardCtx;
using OpenEntitiesModalLifetime = espcontrol::ModalContextLifetime<OpenEntitiesCardCtx>;
inline OpenEntitiesModalLifetime& open_entities_modal_lifetime() {
  static OpenEntitiesModalLifetime observer;
  return observer;
}
