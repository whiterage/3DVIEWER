#include <cstring>

#include "controller/controller.h"

namespace s21 {

void Controller::Load(const std::string& path) {
  model_.LoadAny(path);
  ClearHistory_();
}

void Controller::ClearHistory_() {
  undo_.clear();
  redo_.clear();
  interacting_ = false;
}

void Controller::BeginInteraction() {
  if (interacting_) return;
  interacting_ = true;
  before_ = TransformCmd::Capture(model_.transform());
}

void Controller::EndInteraction() {
  if (!interacting_) return;
  interacting_ = false;

  auto after = TransformCmd::Capture(model_.transform());
  if (std::memcmp(&before_, &after, sizeof(before_)) == 0) return;

  auto cmd = std::make_unique<TransformCmd>();
  cmd->before = before_;
  cmd->after = after;
  undo_.push_back(std::move(cmd));
  redo_.clear();
}

bool Controller::Undo() {
  if (undo_.empty()) return false;
  auto cmd = std::move(undo_.back());
  undo_.pop_back();

  auto cur = std::make_unique<TransformCmd>();
  cur->before = TransformCmd::Capture(model_.transform());
  cmd->Undo(model_);
  cur->after = TransformCmd::Capture(model_.transform());
  redo_.push_back(std::move(cmd));
  return true;
}

bool Controller::Redo() {
  if (redo_.empty()) return false;
  auto cmd = std::move(redo_.back());
  redo_.pop_back();

  auto cur = std::make_unique<TransformCmd>();
  cur->before = TransformCmd::Capture(model_.transform());
  cmd->Redo(model_);
  cur->after = TransformCmd::Capture(model_.transform());
  undo_.push_back(std::move(cmd));
  return true;
}

}  // namespace s21