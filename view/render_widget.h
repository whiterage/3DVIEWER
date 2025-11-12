#pragma once
#include <QElapsedTimer>
#include <QLineF>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QVector4D>
#include <QWidget>
#include <QtGlobal>
#include <vector>

class QPaintEvent;
class QMouseEvent;
class QWheelEvent;

#include "controller/controller.h"

namespace s21 {

class RenderWidget : public QWidget {
  Q_OBJECT
 public:
  explicit RenderWidget(Controller* ctrl, QWidget* parent = nullptr);
  QSize minimumSizeHint() const override { return {320, 240}; }
  QSize sizeHint() const override { return {640, 480}; }

 public slots:
  void Redraw();

  void RenderToPainter(QPainter* painter, int width, int height);

  void SetAutoRotating(bool rotating) { auto_rotating_ = rotating; }

 signals:

  void FrameStats(double ms, quint64 lines);

 protected:
  void paintEvent(QPaintEvent* ev) override;
  void mousePressEvent(QMouseEvent* ev) override;
  void mouseMoveEvent(QMouseEvent* ev) override;
  void mouseReleaseEvent(QMouseEvent* ev) override;
  void wheelEvent(QWheelEvent* ev) override;
  void mouseDoubleClickEvent(QMouseEvent* ev) override;

 private:
  Controller* ctrl_{nullptr};
  QPoint last_pos_;
  bool auto_rotating_{false};

  std::vector<QVector4D> clip_;
  std::vector<QPointF> screen_;
  std::vector<uint8_t> mask_;
  std::vector<QLineF> linebuf_;

  QElapsedTimer timer_;
};

}  // namespace s21