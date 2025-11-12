#include <QAction>
#include <QCloseEvent>
#include <QColorDialog>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QProgressDialog>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>

#include "view/main_window.h"

static QString FindModelsDir() {
  const QString exeDir = QCoreApplication::applicationDirPath();
  const QStringList candidates = {
      exeDir + "/models",
      exeDir + "/../models",
      exeDir + "/../../models",
  };
  for (const auto& p : candidates) {
    if (QDir(p).exists()) return QDir(p).absolutePath();
  }
  return {};
}

namespace s21 {

static QWidget* Labeled(QWidget* w, const QString& label) {
  auto* box = new QWidget;
  auto* lay = new QHBoxLayout(box);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->addWidget(new QLabel(label));
  lay->addWidget(w);
  return box;
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setAcceptDrops(true);
  resize(900, 600);
  canvas_ = new RenderWidget(&ctrl_, this);

  auto* panel = new QWidget;
  auto* v = new QVBoxLayout(panel);

  auto* bar = addToolBar("File");
  auto* openAct = new QAction("Open OBJ", this);
  auto* saveAct = new QAction("Save Image", this);
  auto* recordGifAct = new QAction("Record GIF", this);
  auto* fitAct = new QAction("Fit", this);
  auto* autoRotateAct = new QAction("Auto Rotate", this);
  autoRotateAct->setCheckable(true);
  bar->addAction(openAct);
  bar->addAction(saveAct);
  bar->addAction(recordGifAct);
  bar->addAction(fitAct);
  bar->addSeparator();
  bar->addAction(autoRotateAct);
  connect(openAct, &QAction::triggered, this, &MainWindow::OpenFile);
  connect(saveAct, &QAction::triggered, this, &MainWindow::SaveImage);
  connect(recordGifAct, &QAction::triggered, this, &MainWindow::RecordGif);
  connect(fitAct, &QAction::triggered, this, &MainWindow::FitNow);
  connect(autoRotateAct, &QAction::triggered, this,
          &MainWindow::ToggleAutoRotate);

  samples_box_ = new QComboBox(this);
  samples_box_->setMinimumWidth(180);
  bar->addSeparator();
  bar->addWidget(new QLabel("Samples:", this));
  bar->addWidget(samples_box_);
  connect(samples_box_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &MainWindow::LoadModelFromList);

  auto* tb = addToolBar("Colors");
  auto* bg = new QAction("Background color", this);
  auto* edge = new QAction("Edge color", this);
  auto* vcol = new QAction("Vertex color", this);
  tb->addAction(bg);
  tb->addAction(edge);
  tb->addAction(vcol);
  connect(bg, &QAction::triggered, this, &MainWindow::BgColor);
  connect(edge, &QAction::triggered, this, &MainWindow::EdgeColor);
  connect(vcol, &QAction::triggered, this, &MainWindow::VertColor);
  auto* undoAct = new QAction("Undo", this);
  auto* redoAct = new QAction("Redo", this);
  undoAct->setShortcut(QKeySequence::Undo);
  redoAct->setShortcut(QKeySequence::Redo);
  addAction(undoAct);
  addAction(redoAct);
  connect(undoAct, &QAction::triggered, this, [this] {
    if (ctrl_.Undo()) canvas_->Redraw();
  });
  connect(redoAct, &QAction::triggered, this, [this] {
    if (ctrl_.Redo()) canvas_->Redraw();
  });

  proj_box_ = new QComboBox;
  proj_box_->addItems({"Parallel", "Perspective"});
  connect(proj_box_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          &MainWindow::ToggleProjection);
  v->addWidget(Labeled(proj_box_, "Projection"));

  line_box_ = new QComboBox;
  line_box_->addItems({"Solid", "Dashed"});
  connect(line_box_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          &MainWindow::LineStyleChanged);
  v->addWidget(Labeled(line_box_, "Edges"));

  vert_box_ = new QComboBox;
  vert_box_->addItems({"None", "Circle", "Square"});
  connect(vert_box_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          &MainWindow::VertexStyleChanged);
  v->addWidget(Labeled(vert_box_, "Vertices"));

  auto mkSpin = [](double min, double max, double step) {
    auto* s = new QDoubleSpinBox;
    s->setRange(min, max);
    s->setSingleStep(step);
    s->setDecimals(3);
    return s;
  };

  line_width_spin_ = mkSpin(0.5, 10.0, 0.5);
  vertex_size_spin_ = mkSpin(0.5, 20.0, 0.5);

  line_width_spin_->setValue(ctrl_.model().settings().line_width);
  vertex_size_spin_->setValue(ctrl_.model().settings().vertex_size);

  connect(line_width_spin_,
          QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::LineWidthChanged);
  connect(vertex_size_spin_,
          QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::VertexSizeChanged);

  v->addWidget(Labeled(line_width_spin_, "Line width"));
  v->addWidget(Labeled(vertex_size_spin_, "Vertex size"));

  auto* tx = mkSpin(-1000, 1000, 0.1);
  connect(tx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Tx);
  auto* ty = mkSpin(-1000, 1000, 0.1);
  connect(ty, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Ty);
  auto* tz = mkSpin(-1000, 1000, 0.1);
  connect(tz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Tz);
  v->addWidget(Labeled(tx, "Tx"));
  v->addWidget(Labeled(ty, "Ty"));
  v->addWidget(Labeled(tz, "Tz"));

  auto* rx = mkSpin(-360, 360, 1);
  connect(rx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Rx);
  auto* ry = mkSpin(-360, 360, 1);
  connect(ry, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Ry);
  auto* rz = mkSpin(-360, 360, 1);
  connect(rz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::Rz);
  v->addWidget(Labeled(rx, "Rx °"));
  v->addWidget(Labeled(ry, "Ry °"));
  v->addWidget(Labeled(rz, "Rz °"));

  auto* sc = mkSpin(0.001, 1000, 0.1);
  sc->setValue(1.0);
  connect(sc, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          &MainWindow::ScaleChanged);
  v->addWidget(Labeled(sc, "Scale"));

  auto_rotate_speed_slider_ = new QSlider(Qt::Horizontal, this);
  auto_rotate_speed_slider_->setRange(1, 100);
  auto_rotate_speed_slider_->setValue(50);
  auto_rotate_speed_slider_->setToolTip("Auto rotation speed (1-100)");
  auto_rotate_speed_ = 50 * 0.1f;
  connect(auto_rotate_speed_slider_, &QSlider::valueChanged, this,
          &MainWindow::AutoRotateSpeedChanged);
  v->addWidget(Labeled(auto_rotate_speed_slider_, "Auto Rotate Speed"));

  v->addWidget(new QLabel("<b>Model Info</b>", this));
  model_filename_label_ = new QLabel("File: —", this);
  model_filename_label_->setWordWrap(true);
  model_vertices_label_ = new QLabel("Vertices: —", this);
  model_edges_label_ = new QLabel("Edges: —", this);
  v->addWidget(model_filename_label_);
  v->addWidget(model_vertices_label_);
  v->addWidget(model_edges_label_);

  v->addStretch(1);

  auto* central = new QWidget;
  auto* h = new QHBoxLayout(central);
  h->setContentsMargins(0, 0, 0, 0);
  h->addWidget(canvas_, 1);
  h->addWidget(panel);
  setCentralWidget(central);

  perf_label_ = new QLabel("—", this);
  statusBar()->addPermanentWidget(perf_label_);
  connect(canvas_, &RenderWidget::FrameStats, this, &MainWindow::OnFrameStats);

  RefreshModelsList();

  statusBar()->showMessage("Ready");
  RefreshModelsList();
  LoadSettings();

  auto_rotate_timer_ = new QTimer(this);
  auto_rotate_timer_->setInterval(16);
  connect(auto_rotate_timer_, &QTimer::timeout, this,
          &MainWindow::OnAutoRotateFrame);
}

void MainWindow::OpenFile() {
  const QString path = QFileDialog::getOpenFileName(
      this, "Open Model", QString(),
      "Models (*.obj *.stl);;OBJ (*.obj);;STL (*.stl)");
  if (path.isEmpty()) return;

  QProgressDialog progress("Loading model...", nullptr, 0, 0, this);
  progress.setWindowModality(Qt::WindowModal);
  progress.setCancelButton(nullptr);
  progress.setRange(0, 0);
  progress.show();
  QCoreApplication::processEvents();

  try {
    ctrl_.Load(path.toUtf8().constData());
    progress.setLabelText("Fitting to view...");
    QCoreApplication::processEvents();

    const auto& mesh = ctrl_.model().mesh();
    if (mesh.vertices.empty()) {
      throw std::runtime_error("Model loaded but has no vertices");
    }

    if (mesh.faces.empty()) {
      throw std::runtime_error(
          "Model has vertices but no faces - cannot render wireframe");
    }

    ctrl_.FitToView();
    current_model_path_ = path;
    UpdateModelInfo();
    canvas_->Redraw();

    const auto edges_count = ctrl_.model().edges().size();
    if (edges_count == 0) {
      statusBar()->showMessage(
          QString("Warning: Model loaded but has no edges (V: %1, F: %2)")
              .arg(static_cast<qulonglong>(mesh.vertices.size()))
              .arg(static_cast<qulonglong>(mesh.faces.size())),
          10000);
    } else {
      statusBar()->showMessage(
          QString("Loaded: %1 (V: %2, E: %3)")
              .arg(path)
              .arg(static_cast<qulonglong>(mesh.vertices.size()))
              .arg(static_cast<qulonglong>(edges_count)),
          5000);
    }
  } catch (const std::exception& e) {
    statusBar()->showMessage(
        QString("Error loading %1: %2").arg(path).arg(e.what()), 10000);
    current_model_path_.clear();
    UpdateModelInfo();
    canvas_->Redraw();
  }

  progress.close();
}

void MainWindow::SaveImage() {
  const QString path = QFileDialog::getSaveFileName(
      this, "Save image", QString(),
      "PNG (*.png);;BMP (*.bmp);;JPEG (*.jpg *.jpeg)");
  if (path.isEmpty()) return;
  QPixmap pm = canvas_->grab();
  if (!pm.save(path)) {
    statusBar()->showMessage("Failed to save image.");
  } else {
    statusBar()->showMessage(QString("Saved: %1").arg(path));
  }
}

void MainWindow::ToggleProjection(int idx) {
  ctrl_.model().settings().projection =
      (idx == 0) ? ProjectionType::kParallel : ProjectionType::kPerspective;
  canvas_->Redraw();
}

void MainWindow::LineStyleChanged(int idx) {
  ctrl_.model().settings().line_type =
      (idx == 0) ? LineType::kSolid : LineType::kDashed;
  canvas_->Redraw();
}

void MainWindow::VertexStyleChanged(int idx) {
  ctrl_.model().settings().vertex_type = (idx == 0)   ? VertexType::kNone
                                         : (idx == 1) ? VertexType::kCircle
                                                      : VertexType::kSquare;
  canvas_->Redraw();
}

void MainWindow::BgColor() {
  const auto c = QColorDialog::getColor();
  if (c.isValid()) {
    ctrl_.model().settings().bg_rgb = (unsigned)c.rgb() & 0xFFFFFFu;
    canvas_->Redraw();
  }
}
void MainWindow::EdgeColor() {
  const auto c = QColorDialog::getColor();
  if (c.isValid()) {
    ctrl_.model().settings().edge_rgb = (unsigned)c.rgb() & 0xFFFFFFu;
    canvas_->Redraw();
  }
}
void MainWindow::VertColor() {
  const auto c = QColorDialog::getColor();
  if (c.isValid()) {
    ctrl_.model().settings().vert_rgb = (unsigned)c.rgb() & 0xFFFFFFu;
    canvas_->Redraw();
  }
}

void MainWindow::Tx(double v) {
  ctrl_.SetTranslation((float)v, ctrl_.model().transform().ty(),
                       ctrl_.model().transform().tz());
  canvas_->Redraw();
}
void MainWindow::Ty(double v) {
  ctrl_.SetTranslation(ctrl_.model().transform().tx(), (float)v,
                       ctrl_.model().transform().tz());
  canvas_->Redraw();
}
void MainWindow::Tz(double v) {
  ctrl_.SetTranslation(ctrl_.model().transform().tx(),
                       ctrl_.model().transform().ty(), (float)v);
  canvas_->Redraw();
}
void MainWindow::Rx(double v) {
  ctrl_.SetRotation((float)v, ctrl_.model().transform().ry(),
                    ctrl_.model().transform().rz());
  canvas_->Redraw();
}
void MainWindow::Ry(double v) {
  ctrl_.SetRotation(ctrl_.model().transform().rx(), (float)v,
                    ctrl_.model().transform().rz());
  canvas_->Redraw();
}
void MainWindow::Rz(double v) {
  ctrl_.SetRotation(ctrl_.model().transform().rx(),
                    ctrl_.model().transform().ry(), (float)v);
  canvas_->Redraw();
}
void MainWindow::ScaleChanged(double v) {
  ctrl_.SetScale((float)v);
  canvas_->Redraw();
}

void MainWindow::FitNow() {
  ctrl_.FitToView();
  canvas_->Redraw();
}

void MainWindow::RefreshModelsList() {
  models_dir_.clear();
  samples_box_->clear();

  const QString dir = FindModelsDir();
  if (dir.isEmpty()) {
    samples_box_->setEnabled(false);
    return;
  }
  models_dir_ = dir;

  QDir d(models_dir_);
  d.setNameFilters({"*.obj", "*.stl"});
  d.setFilter(QDir::Files | QDir::Readable);
  const auto files = d.entryList();
  for (const auto& f : files) samples_box_->addItem(f);

  samples_box_->setEnabled(samples_box_->count() > 0);
  if (samples_box_->count() > 0) samples_box_->setCurrentIndex(0);
}

void MainWindow::LoadModelFromList(int idx) {
  if (idx < 0 || models_dir_.isEmpty()) return;
  const QString file = models_dir_ + "/" + samples_box_->itemText(idx);

  QProgressDialog progress("Loading model...", nullptr, 0, 0, this);
  progress.setWindowModality(Qt::WindowModal);
  progress.setCancelButton(nullptr);
  progress.setRange(0, 0);
  progress.show();
  QCoreApplication::processEvents();

  try {
    ctrl_.Load(file.toUtf8().constData());
    progress.setLabelText("Fitting to view...");
    QCoreApplication::processEvents();

    const auto& mesh = ctrl_.model().mesh();
    if (mesh.vertices.empty()) {
      throw std::runtime_error("Model loaded but has no vertices");
    }

    if (mesh.faces.empty()) {
      throw std::runtime_error(
          "Model has vertices but no faces - cannot render wireframe");
    }

    ctrl_.FitToView();
    current_model_path_ = file;
    UpdateModelInfo();
    canvas_->Redraw();

    const auto edges_count = ctrl_.model().edges().size();
    if (edges_count == 0) {
      statusBar()->showMessage(
          QString("Warning: Model loaded but has no edges (V: %1, F: %2)")
              .arg(static_cast<qulonglong>(mesh.vertices.size()))
              .arg(static_cast<qulonglong>(mesh.faces.size())),
          10000);
    } else {
      statusBar()->showMessage(
          QString("Loaded: %1 (V: %2, E: %3)")
              .arg(samples_box_->itemText(idx))
              .arg(static_cast<qulonglong>(mesh.vertices.size()))
              .arg(static_cast<qulonglong>(edges_count)),
          5000);
    }
  } catch (const std::exception& e) {
    statusBar()->showMessage(QString("Error loading %1: %2")
                                 .arg(samples_box_->itemText(idx))
                                 .arg(e.what()),
                             10000);
    current_model_path_.clear();
    UpdateModelInfo();
    canvas_->Redraw();
  }

  progress.close();
}

void MainWindow::LineWidthChanged(double v) {
  ctrl_.model().settings().line_width = static_cast<float>(v);
  canvas_->Redraw();
}

void MainWindow::VertexSizeChanged(double v) {
  ctrl_.model().settings().vertex_size = static_cast<float>(v);
  canvas_->Redraw();
}

void MainWindow::LoadSettings() {
  QSettings s("s21", "3dviewer");

  restoreGeometry(s.value("win/geom").toByteArray());

  auto& st = ctrl_.model().settings();
  st.bg_rgb = s.value("render/bg", (uint)st.bg_rgb).toUInt();
  st.edge_rgb = s.value("render/edge", (uint)st.edge_rgb).toUInt();
  st.vert_rgb = s.value("render/vert", (uint)st.vert_rgb).toUInt();

  int proj = s.value("render/proj", 0).toInt();
  int line = s.value("render/line", 0).toInt();
  int vert = s.value("render/vertType", 1).toInt();
  double lw = s.value("render/lineWidth", st.line_width).toDouble();
  double vs = s.value("render/vertexSize", st.vertex_size).toDouble();

  st.projection =
      (proj == 0) ? ProjectionType::kParallel : ProjectionType::kPerspective;
  st.line_type = (line == 0) ? LineType::kSolid : LineType::kDashed;
  st.vertex_type = (vert == 0)   ? VertexType::kNone
                   : (vert == 1) ? VertexType::kCircle
                                 : VertexType::kSquare;
  st.line_width = static_cast<float>(lw);
  st.vertex_size = static_cast<float>(vs);

  if (proj_box_) proj_box_->setCurrentIndex(proj);
  if (line_box_) line_box_->setCurrentIndex(line);
  if (vert_box_) vert_box_->setCurrentIndex(vert);
  if (line_width_spin_) line_width_spin_->setValue(lw);
  if (vertex_size_spin_) vertex_size_spin_->setValue(vs);

  int speed_value = s.value("autoRotate/speed", 50).toInt();
  speed_value = qBound(1, speed_value, 100);
  auto_rotate_speed_ = speed_value * 0.1f;
  if (auto_rotate_speed_slider_) {
    auto_rotate_speed_slider_->setValue(speed_value);
  }

  const QString last = s.value("samples/last", "").toString();
  if (samples_box_ && !last.isEmpty()) {
    int idx = samples_box_->findText(last);
    if (idx >= 0) {
      samples_box_->setCurrentIndex(idx);
      LoadModelFromList(idx);

    } else {
      UpdateModelInfo();
    }
  } else {
    UpdateModelInfo();
  }

  canvas_->Redraw();
}

void MainWindow::SaveSettings() {
  QSettings s("s21", "3dviewer");
  s.setValue("win/geom", saveGeometry());

  const auto& st = ctrl_.model().settings();
  s.setValue("render/bg", (uint)st.bg_rgb);
  s.setValue("render/edge", (uint)st.edge_rgb);
  s.setValue("render/vert", (uint)st.vert_rgb);

  s.setValue("render/proj",
             (st.projection == ProjectionType::kParallel) ? 0 : 1);
  s.setValue("render/line", (st.line_type == LineType::kSolid) ? 0 : 1);
  int vt = 0;
  if (st.vertex_type == VertexType::kCircle)
    vt = 1;
  else if (st.vertex_type == VertexType::kSquare)
    vt = 2;
  s.setValue("render/vertType", vt);
  s.setValue("render/lineWidth", st.line_width);
  s.setValue("render/vertexSize", st.vertex_size);

  if (auto_rotate_speed_slider_) {
    s.setValue("autoRotate/speed", auto_rotate_speed_slider_->value());
  }

  if (samples_box_ && samples_box_->currentIndex() >= 0) {
    s.setValue("samples/last", samples_box_->currentText());
  }
}

void MainWindow::closeEvent(QCloseEvent* e) {
  SaveSettings();
  QMainWindow::closeEvent(e);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
  if (e->mimeData()->hasUrls()) {
    for (const QUrl& url : e->mimeData()->urls()) {
      const QString f = url.toLocalFile().toLower();
      if (f.endsWith(".obj") || f.endsWith(".stl")) {
        e->acceptProposedAction();
        return;
      }
    }
  }
  e->ignore();
}

void MainWindow::dropEvent(QDropEvent* e) {
  for (const QUrl& url : e->mimeData()->urls()) {
    const QString path = url.toLocalFile();
    if (path.endsWith(".obj", Qt::CaseInsensitive) ||
        path.endsWith(".stl", Qt::CaseInsensitive)) {
      try {
        ctrl_.Load(path.toUtf8().constData());

        const auto& mesh = ctrl_.model().mesh();
        if (mesh.vertices.empty()) {
          throw std::runtime_error("Model loaded but has no vertices");
        }

        if (mesh.faces.empty()) {
          throw std::runtime_error(
              "Model has vertices but no faces - cannot render wireframe");
        }

        ctrl_.FitToView();
        current_model_path_ = path;
        UpdateModelInfo();
        canvas_->Redraw();

        const auto edges_count = ctrl_.model().edges().size();
        if (edges_count == 0) {
          statusBar()->showMessage(
              QString("Warning: Model loaded but has no edges (V: %1, F: %2)")
                  .arg(static_cast<qulonglong>(mesh.vertices.size()))
                  .arg(static_cast<qulonglong>(mesh.faces.size())),
              10000);
        } else {
          statusBar()->showMessage(
              QString("Loaded (drop): %1 (V: %2, E: %3)")
                  .arg(path)
                  .arg(static_cast<qulonglong>(mesh.vertices.size()))
                  .arg(static_cast<qulonglong>(edges_count)),
              5000);
        }
      } catch (const std::exception& ex) {
        statusBar()->showMessage(
            QString("Error loading %1: %2").arg(path).arg(ex.what()), 10000);
        current_model_path_.clear();
        UpdateModelInfo();
        canvas_->Redraw();
      }
      break;
    }
  }
  e->acceptProposedAction();
}

void MainWindow::OnFrameStats(double ms, quint64 lines) {
  const auto& m = ctrl_.model().mesh();
  const auto e = ctrl_.model().edges().size();
  perf_label_->setText(QString("V=%1  E=%2  drawn=%3  |  %4 ms")
                           .arg(static_cast<qulonglong>(m.vertices.size()))
                           .arg(static_cast<qulonglong>(e))
                           .arg(static_cast<qulonglong>(lines))
                           .arg(ms, 0, 'f', 1));
}

void MainWindow::UpdateModelInfo() {
  if (current_model_path_.isEmpty() || ctrl_.model().mesh().vertices.empty()) {
    if (model_filename_label_) {
      model_filename_label_->setText("File: —");
      model_vertices_label_->setText("Vertices: —");
      model_edges_label_->setText("Edges: —");
    }
    return;
  }

  QFileInfo fileInfo(current_model_path_);
  QString filename = fileInfo.fileName();
  if (model_filename_label_) {
    model_filename_label_->setText(QString("File: %1").arg(filename));
  }

  const auto& mesh = ctrl_.model().mesh();
  const auto edges_count = ctrl_.model().edges().size();

  if (model_vertices_label_) {
    model_vertices_label_->setText(
        QString("Vertices: %1")
            .arg(static_cast<qulonglong>(mesh.vertices.size())));
  }

  if (model_edges_label_) {
    model_edges_label_->setText(
        QString("Edges: %1").arg(static_cast<qulonglong>(edges_count)));
  }
}

void MainWindow::RecordGif() {
  if (gif_recorder_.IsRecording()) {
    if (gif_timer_) {
      gif_timer_->stop();
      delete gif_timer_;
      gif_timer_ = nullptr;
    }
    gif_recorder_.StopRecording();

    QString path = QFileDialog::getSaveFileName(this, "Save GIF Animation", "",
                                                "GIF Files (*.gif)");
    if (!path.isEmpty()) {
      if (gif_recorder_.SaveToFile(path)) {
        statusBar()->showMessage(
            QString("GIF saved: %1 frames").arg(gif_recorder_.FramesCount()),
            3000);
      } else {
        statusBar()->showMessage("Failed to save GIF", 3000);
      }
    }
  } else {
    if (ctrl_.model().mesh().vertices.empty()) {
      statusBar()->showMessage("No model loaded", 2000);
      return;
    }

    gif_recorder_.StartRecording();

    if (!gif_timer_) {
      gif_timer_ = new QTimer(this);
      connect(gif_timer_, &QTimer::timeout, this, &MainWindow::OnGifFrame);
    }
    gif_timer_->start(100);

    statusBar()->showMessage("Recording GIF... (5 seconds)", 100);

    QTimer::singleShot(50, this, [this]() { OnGifFrame(); });
  }
}

void MainWindow::OnGifFrame() {
  if (!canvas_ || !gif_recorder_.IsRecording()) {
    if (gif_timer_) {
      gif_timer_->stop();
    }
    return;
  }

  QPixmap pixmap(640, 480);
  pixmap.fill(Qt::black);

  QPainter painter(&pixmap);
  canvas_->RenderToPainter(&painter, 640, 480);
  painter.end();

  gif_recorder_.AddFrame(pixmap);

  if (!gif_recorder_.IsRecording()) {
    if (gif_timer_) {
      gif_timer_->stop();
    }

    QString path = QFileDialog::getSaveFileName(this, "Save GIF Animation", "",
                                                "GIF Files (*.gif)");
    if (!path.isEmpty()) {
      if (gif_recorder_.SaveToFile(path)) {
        statusBar()->showMessage(
            QString("GIF saved: %1 frames").arg(gif_recorder_.FramesCount()),
            3000);
      } else {
        statusBar()->showMessage("Failed to save GIF", 3000);
      }
    } else {
      statusBar()->showMessage("Recording cancelled", 2000);
    }
  }
}

void MainWindow::ToggleAutoRotate() {
  auto_rotating_ = !auto_rotating_;

  if (auto_rotating_) {
    if (ctrl_.model().mesh().vertices.empty()) {
      statusBar()->showMessage("Please load a model first", 2000);
      auto_rotating_ = false;
      return;
    }

    if (canvas_) {
      canvas_->SetAutoRotating(true);
    }

    auto_rotate_timer_->start();
    statusBar()->showMessage("Auto rotation: ON", 2000);
  } else {
    if (canvas_) {
      canvas_->SetAutoRotating(false);
    }

    auto_rotate_timer_->stop();
    statusBar()->showMessage("Auto rotation: OFF", 2000);
  }
}

void MainWindow::OnAutoRotateFrame() {
  if (!auto_rotating_ || ctrl_.model().mesh().vertices.empty()) {
    auto_rotate_timer_->stop();
    auto_rotating_ = false;
    return;
  }

  auto& tr = ctrl_.model().transform();
  float new_ry = tr.ry() + auto_rotate_speed_;

  if (new_ry >= 360.0f) {
    new_ry -= 360.0f;
  }

  ctrl_.SetRotation(tr.rx(), new_ry, tr.rz());
  canvas_->Redraw();
}

void MainWindow::AutoRotateSpeedChanged(int value) {
  auto_rotate_speed_ = value * 0.1f;
}

}  // namespace s21