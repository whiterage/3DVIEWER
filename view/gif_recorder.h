#pragma once
#include <QPixmap>
#include <QTimer>
#include <vector>

namespace s21 {

class GifRecorder {
 public:
  GifRecorder();
  ~GifRecorder();

  void StartRecording();
  void AddFrame(const QPixmap& pixmap);
  bool SaveToFile(const QString& path);
  bool IsRecording() const { return recording_; }
  int FramesCount() const { return static_cast<int>(frames_.size()); }
  void StopRecording() { recording_ = false; }

 private:
  bool recording_{false};
  std::vector<QPixmap> frames_;
  static constexpr int kTargetFrames = 50;
  static constexpr int kWidth = 640;
  static constexpr int kHeight = 480;
  static constexpr int kDelay = 100;

  bool WriteGif(const QString& path) const;
};

}  // namespace s21
