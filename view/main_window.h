#pragma once
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QSlider>

#include "controller/controller.h"
#include "view/gif_recorder.h"
#include "view/render_widget.h"

namespace s21 {

class MainWindow : public QMainWindow {
  Q_OBJECT
 public:
  explicit MainWindow(QWidget* parent = nullptr);

 private slots:
  void OpenFile();
  void SaveImage();
  void ToggleProjection(int idx);
  void LineStyleChanged(int idx);
  void VertexStyleChanged(int idx);
  void BgColor();
  void EdgeColor();
  void VertColor();
  void Tx(double);
  void Ty(double);
  void Tz(double);
  void Rx(double);
  void Ry(double);
  void Rz(double);
  void ScaleChanged(double);
  void FitNow();
  void LoadModelFromList(int);

  void LineWidthChanged(double);
  void VertexSizeChanged(double);
  void OnFrameStats(double ms, quint64 lines);
  void RecordGif();
  void ToggleAutoRotate();
  void AutoRotateSpeedChanged(int value);

 private:
  Controller ctrl_;
  QPointer<RenderWidget> canvas_;

  QPointer<QComboBox> proj_box_;
  QPointer<QComboBox> line_box_;
  QPointer<QComboBox> vert_box_;
  QPointer<QComboBox> samples_box_;
  QPointer<QDoubleSpinBox> line_width_spin_;
  QPointer<QDoubleSpinBox> vertex_size_spin_;
  QPointer<QLabel> perf_label_;

  QPointer<QLabel> model_filename_label_;
  QPointer<QLabel> model_vertices_label_;
  QPointer<QLabel> model_edges_label_;

  QString models_dir_;
  QString current_model_path_;
  void RefreshModelsList();
  void UpdateModelInfo();

  GifRecorder gif_recorder_;
  QTimer* gif_timer_{nullptr};
  void OnGifFrame();

  QTimer* auto_rotate_timer_{nullptr};
  bool auto_rotating_{false};
  float auto_rotate_speed_{0.5f};
  QPointer<QSlider> auto_rotate_speed_slider_;
  void OnAutoRotateFrame();

  void LoadSettings();
  void SaveSettings();
  void closeEvent(QCloseEvent* e) override;

 protected:
  void dragEnterEvent(QDragEnterEvent* e) override;
  void dropEvent(QDropEvent* e) override;
};

}  // namespace s21