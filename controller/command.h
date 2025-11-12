#pragma once
#include <memory>

#include "model/model.h"

namespace s21 {

struct ICommand {
  virtual ~ICommand() = default;
  virtual void Undo(Model& m) = 0;
  virtual void Redo(Model& m) = 0;
};

struct TransformCmd final : ICommand {
  struct State {
    float tx, ty, tz, rx, ry, rz, sx, sy, sz;
  } before, after;

  static State Capture(const Transform& t) {
    return {t.tx(), t.ty(), t.tz(), t.rx(), t.ry(),
            t.rz(), t.sx(), t.sy(), t.sz()};
  }
  static void Restore(Transform& t, const State& s) {
    t.SetTranslation(s.tx, s.ty, s.tz);
    t.SetRotation(s.rx, s.ry, s.rz);
    t.SetScale(s.sx, s.sy, s.sz);
  }

  void Undo(Model& m) override { Restore(m.transform(), before); }
  void Redo(Model& m) override { Restore(m.transform(), after); }
};

}  // namespace s21