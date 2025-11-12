#pragma once
#include <memory>
#include <string>
#include <vector>

#include "controller/command.h"
#include "model/model.h"

namespace s21 {

class Controller {
 public:
  void Load(const std::string& path);

  const Model& model() const { return model_; }
  Model& model() { return model_; }

  void SetTranslation(float x, float y, float z) {
    model_.transform().SetTranslation(x, y, z);
  }
  void SetRotation(float x_deg, float y_deg, float z_deg) {
    model_.transform().SetRotation(x_deg, y_deg, z_deg);
  }
  void SetScale(float s) { model_.transform().SetScale(s); }

  void FitToView(float target = 2.0f) { model_.FitToView(target); }

  void BeginInteraction();
  void EndInteraction();
  bool Undo();
  bool Redo();

  bool IsInteracting() const { return interacting_; }

 private:
  using CmdPtr = std::unique_ptr<ICommand>;

  TransformCmd::State before_{};

  std::vector<CmdPtr> undo_;
  std::vector<CmdPtr> redo_;
  bool interacting_{false};

  Model model_;

  void ClearHistory_();
};

}  // namespace s21