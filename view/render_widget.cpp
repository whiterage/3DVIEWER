#include <QBrush>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QWheelEvent>
#include <algorithm>

#include "model/model.h"
#include "view/render_widget.h"

namespace {
constexpr float kRotSpeed = 0.4f;
constexpr float kPanSpeed = 0.01f;
constexpr float kZoomIn = 1.10f;
constexpr float kZoomOut = 1.0f / 1.10f;
constexpr float kScaleMin = 1e-4f;
constexpr float kScaleMax = 1e4f;

constexpr size_t kAdaptationThreshold = 50000;
constexpr float kMaxBrightnessReduction = 0.5f;
constexpr float kMaxWidthReduction = 0.3f;

inline void AdaptLineStyle(size_t edge_count, const QColor& base_color,
                           float base_width, QColor& out_color,
                           float& out_width) {
  if (edge_count <= kAdaptationThreshold) {
    out_color = base_color;
    out_width = base_width;
    return;
  }

  const float density =
      std::min(1.0f, float(edge_count - kAdaptationThreshold) /
                         float(kAdaptationThreshold));

  const float brightness = 1.0f - density * kMaxBrightnessReduction;
  const float width_factor = 1.0f - density * kMaxWidthReduction;

  out_color = QColor(static_cast<int>(base_color.red() * brightness),
                     static_cast<int>(base_color.green() * brightness),
                     static_cast<int>(base_color.blue() * brightness));
  out_width = base_width * std::max(0.5f, width_factor);
}
}  // namespace

namespace s21 {

static QColor FromRGB24(unsigned rgb) {
  return QColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

RenderWidget::RenderWidget(Controller* ctrl, QWidget* parent)
    : QWidget(parent), ctrl_(ctrl) {
  setAutoFillBackground(true);
}

void RenderWidget::Redraw() { update(); }

static void RenderModel(QPainter* p, Controller* ctrl, int W, int H,
                        bool useLOD = true) {
  const auto& settings = ctrl->model().settings();
  p->fillRect(0, 0, W, H, FromRGB24(settings.bg_rgb));

  const auto& model = ctrl->model();
  const auto& mesh = model.mesh();

  if (W <= 0 || H <= 0 || mesh.vertices.empty()) {
    return;
  }

  const float aspect = (H > 0) ? float(W) / float(H) : 1.0f;
  const MVP mvp = BuildMVP(model, aspect);
  const QMatrix4x4 M = mvp.proj * mvp.view * mvp.model;

  const size_t n = mesh.vertices.size();
  std::vector<QVector4D> clip(n);
  std::vector<QPointF> screen(n);
  std::vector<uint8_t> mask(n);

  auto encode = [](const QVector4D& v) -> uint8_t {
    uint8_t m = 0;
    const float x = v.x(), y = v.y(), z = v.z(), w = v.w();
    if (x < -w) m |= 1;
    if (x > w) m |= 2;
    if (y < -w) m |= 4;
    if (y > w) m |= 8;
    if (z < -w) m |= 16;
    if (z > w) m |= 32;
    return m;
  };

  for (size_t i = 0; i < n; ++i) {
    const auto& v = mesh.vertices[i];
    QVector4D hv(v.x, v.y, v.z, 1.0f);
    hv = M * hv;
    clip[i] = hv;
    mask[i] = encode(hv);

    if (hv.w() != 0.0f) {
      const float invw = 1.0f / hv.w();
      const float ndcx = hv.x() * invw;
      const float ndcy = hv.y() * invw;
      const float sx = (ndcx * 0.5f + 0.5f) * float(W);
      const float sy = (1.0f - (ndcy * 0.5f + 0.5f)) * float(H);
      screen[i] = QPointF(sx, sy);
    } else {
      screen[i] = QPointF(-1e9, -1e9);
    }
  }

  const bool interacting = useLOD && ctrl->IsInteracting();
  const size_t kPreviewEdgesCap = 100000;
  const auto& edges =
      interacting ? model.PreviewEdges(kPreviewEdgesCap) : model.edges();
  const size_t edge_count = edges.size();
  if (edge_count == 0) {
    return;
  }

  QColor base_color = FromRGB24(settings.edge_rgb);
  QColor adapted_color;
  float adapted_width;
  AdaptLineStyle(edge_count, base_color, settings.line_width, adapted_color,
                 adapted_width);

  QPen pen(adapted_color);
  pen.setWidthF(adapted_width);
  pen.setStyle(settings.line_type == LineType::kDashed ? Qt::DashLine
                                                       : Qt::SolidLine);
  pen.setCosmetic(true);
  p->setPen(pen);

  const bool smallScene = edge_count < 30000;
  p->setRenderHint(QPainter::Antialiasing, smallScene);

  std::vector<QLineF> linebuf;
  linebuf.reserve(std::min<size_t>(edge_count, 500000));

  for (const auto& e : edges) {
    const int a = e.first, b = e.second;
    if ((unsigned)a >= n || (unsigned)b >= n) continue;

    const size_t ia = static_cast<size_t>(a);
    const size_t ib = static_cast<size_t>(b);

    const uint8_t ma = mask[ia];
    const uint8_t mb = mask[ib];

    if ((ma & mb) != 0) continue;

    if (clip[ia].w() <= 0.0f && clip[ib].w() <= 0.0f) continue;

    const QPointF& p1 = screen[ia];
    const QPointF& p2 = screen[ib];

    linebuf.emplace_back(p1, p2);
  }

  if (!linebuf.empty()) p->drawLines(linebuf.data(), int(linebuf.size()));

  if (settings.vertex_type != VertexType::kNone && smallScene) {
    QBrush brush(FromRGB24(settings.vert_rgb));
    p->setBrush(brush);
    p->setPen(Qt::NoPen);
    const float r = settings.vertex_size;
    for (size_t i = 0; i < n; ++i) {
      if (mask[i] != 0) continue;
      const auto& pt = screen[i];
      if (settings.vertex_type == VertexType::kCircle)
        p->drawEllipse(pt, r, r);
      else
        p->drawRect(QRectF(pt.x() - r, pt.y() - r, 2 * r, 2 * r));
    }
  }
}

void RenderWidget::RenderToPainter(QPainter* painter, int width, int height) {
  RenderModel(painter, ctrl_, width, height, false);
}

void RenderWidget::paintEvent(QPaintEvent* ev) {
  Q_UNUSED(ev);
  timer_.restart();

  QPainter p(this);

  const auto& settings = ctrl_->model().settings();
  p.fillRect(rect(), FromRGB24(settings.bg_rgb));

  const int W = width();
  const int H = height();
  const auto& model = ctrl_->model();
  const auto& mesh = model.mesh();

  if (W <= 0 || H <= 0 || mesh.vertices.empty()) {
    emit FrameStats(double(timer_.elapsed()), 0);
    return;
  }

  const float aspect = (H > 0) ? float(W) / float(H) : 1.0f;
  const MVP mvp = BuildMVP(model, aspect);
  const QMatrix4x4 M = mvp.proj * mvp.view * mvp.model;

  const size_t n = mesh.vertices.size();
  clip_.resize(n);
  screen_.resize(n);
  mask_.resize(n);

  auto encode = [](const QVector4D& v) -> uint8_t {
    uint8_t m = 0;
    const float x = v.x(), y = v.y(), z = v.z(), w = v.w();
    if (x < -w) m |= 1;
    if (x > w) m |= 2;
    if (y < -w) m |= 4;
    if (y > w) m |= 8;
    if (z < -w) m |= 16;
    if (z > w) m |= 32;
    return m;
  };

  for (size_t i = 0; i < n; ++i) {
    const auto& v = mesh.vertices[i];
    QVector4D hv(v.x, v.y, v.z, 1.0f);
    hv = M * hv;
    clip_[i] = hv;
    mask_[i] = encode(hv);

    if (hv.w() != 0.0f) {
      const float invw = 1.0f / hv.w();
      const float ndcx = hv.x() * invw;
      const float ndcy = hv.y() * invw;
      const float sx = (ndcx * 0.5f + 0.5f) * float(W);
      const float sy = (1.0f - (ndcy * 0.5f + 0.5f)) * float(H);
      screen_[i] = QPointF(sx, sy);
    } else {
      screen_[i] = QPointF(-1e9, -1e9);
    }
  }

  const bool interacting = ctrl_->IsInteracting() || auto_rotating_;
  const size_t kPreviewEdgesCap = 100000;
  const auto& edges =
      interacting ? model.PreviewEdges(kPreviewEdgesCap) : model.edges();
  const size_t edge_count = edges.size();
  if (edge_count == 0) {
    emit FrameStats(double(timer_.elapsed()), 0);
    return;
  }

  QColor base_color = FromRGB24(settings.edge_rgb);
  QColor adapted_color;
  float adapted_width;
  AdaptLineStyle(edge_count, base_color, settings.line_width, adapted_color,
                 adapted_width);

  QPen pen(adapted_color);
  pen.setWidthF(adapted_width);
  pen.setStyle(settings.line_type == LineType::kDashed ? Qt::DashLine
                                                       : Qt::SolidLine);
  pen.setCosmetic(true);
  p.setPen(pen);

  const bool smallScene = edge_count < 30000;
  p.setRenderHint(QPainter::Antialiasing, smallScene);

  linebuf_.clear();
  linebuf_.reserve(std::min<size_t>(edge_count, 500000));

  for (const auto& e : edges) {
    const int a = e.first, b = e.second;
    if ((unsigned)a >= n || (unsigned)b >= n) continue;

    const size_t ia = static_cast<size_t>(a);
    const size_t ib = static_cast<size_t>(b);

    const uint8_t ma = mask_[ia];
    const uint8_t mb = mask_[ib];

    if ((ma & mb) != 0) continue;

    if (clip_[ia].w() <= 0.0f && clip_[ib].w() <= 0.0f) continue;

    const QPointF& p1 = screen_[ia];
    const QPointF& p2 = screen_[ib];

    linebuf_.emplace_back(p1, p2);
  }

  if (!linebuf_.empty()) p.drawLines(linebuf_.data(), int(linebuf_.size()));

  if (settings.vertex_type != VertexType::kNone && smallScene) {
    QBrush brush(FromRGB24(settings.vert_rgb));
    p.setBrush(brush);
    p.setPen(Qt::NoPen);
    const float r = settings.vertex_size;
    for (size_t i = 0; i < n; ++i) {
      if (mask_[i] != 0) continue;
      const auto& pt = screen_[i];
      if (settings.vertex_type == VertexType::kCircle)
        p.drawEllipse(pt, r, r);
      else
        p.drawRect(QRectF(pt.x() - r, pt.y() - r, 2 * r, 2 * r));
    }
  }

  emit FrameStats(double(timer_.elapsed()),
                  static_cast<quint64>(linebuf_.size()));
}

void RenderWidget::mousePressEvent(QMouseEvent* ev) {
  last_pos_ = ev->pos();
  ctrl_->BeginInteraction();
}

void RenderWidget::mouseMoveEvent(QMouseEvent* ev) {
  QPoint d = ev->pos() - last_pos_;
  last_pos_ = ev->pos();

  auto& tr = ctrl_->model().transform();
  const bool shift = (ev->modifiers() & Qt::ShiftModifier);

  if ((ev->buttons() & Qt::LeftButton) && !shift) {
    ctrl_->SetRotation(tr.rx() + d.y() * kRotSpeed, tr.ry() + d.x() * kRotSpeed,
                       tr.rz());
    update();
  } else if ((ev->buttons() & Qt::LeftButton) && shift) {
    ctrl_->SetTranslation(tr.tx() + d.x() * kPanSpeed,
                          tr.ty() - d.y() * kPanSpeed, tr.tz());
    update();
  } else if (ev->buttons() & Qt::RightButton) {
    ctrl_->SetTranslation(tr.tx() + d.x() * kPanSpeed,
                          tr.ty() - d.y() * kPanSpeed, tr.tz());
    update();
  }
}

void RenderWidget::mouseReleaseEvent(QMouseEvent* ev) {
  Q_UNUSED(ev);
  ctrl_->EndInteraction();
}

void RenderWidget::wheelEvent(QWheelEvent* ev) {
  ctrl_->BeginInteraction();
  auto& tr = ctrl_->model().transform();
  float s = tr.sx();
  float ns = s * (ev->angleDelta().y() > 0 ? kZoomIn : kZoomOut);
  ns = std::clamp(ns, kScaleMin, kScaleMax);
  ctrl_->SetScale(ns);
  update();
  ctrl_->EndInteraction();
}

void RenderWidget::mouseDoubleClickEvent(QMouseEvent* ev) {
  if (ev->button() == Qt::LeftButton) {
    ctrl_->BeginInteraction();
    ctrl_->FitToView();
    update();
    ctrl_->EndInteraction();
  }
}

}  // namespace s21