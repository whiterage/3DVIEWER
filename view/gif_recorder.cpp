#include <gif_lib.h>

#include <QDataStream>
#include <QFile>
#include <QHash>
#include <QIODevice>
#include <QImage>
#include <QImageWriter>
#include <QList>
#include <QPainter>
#include <QPair>
#include <QVector>
#include <algorithm>
#include <climits>
#include <cstring>

#include "view/gif_recorder.h"

namespace s21 {

GifRecorder::GifRecorder() = default;

GifRecorder::~GifRecorder() = default;

void GifRecorder::StartRecording() {
  recording_ = true;
  frames_.clear();
  frames_.reserve(kTargetFrames);
}

void GifRecorder::AddFrame(const QPixmap& pixmap) {
  if (!recording_ || frames_.size() >= kTargetFrames) {
    return;
  }

  if (pixmap.size() == QSize(kWidth, kHeight)) {
    frames_.push_back(pixmap);
  } else {
    QPixmap frame = pixmap.scaled(kWidth, kHeight, Qt::IgnoreAspectRatio,
                                  Qt::SmoothTransformation);
    frames_.push_back(frame);
  }

  if (frames_.size() >= kTargetFrames) {
    recording_ = false;
  }
}

bool GifRecorder::SaveToFile(const QString& path) {
  if (frames_.empty()) return false;

  return WriteGif(path);
}

static QVector<QRgb> BuildColorTable(const std::vector<QPixmap>& frames) {
  QHash<QRgb, int> colorCount;

  for (const auto& frame : frames) {
    QImage img = frame.toImage();
    for (int y = 0; y < img.height(); ++y) {
      for (int x = 0; x < img.width(); ++x) {
        QRgb rgb = img.pixel(x, y);
        colorCount[rgb]++;
      }
    }
  }

  QList<QPair<int, QRgb>> sorted;
  for (auto it = colorCount.begin(); it != colorCount.end(); ++it) {
    sorted.append(qMakePair(it.value(), it.key()));
  }
  std::sort(sorted.begin(), sorted.end(),
            [](const QPair<int, QRgb>& a, const QPair<int, QRgb>& b) {
              return a.first > b.first;
            });

  QVector<QRgb> colorTable;
  colorTable.reserve(256);

  for (int i = 0; i < qMin(255, sorted.size()); ++i) {
    colorTable.append(sorted[i].second);
  }

  while (colorTable.size() < 256) {
    colorTable.append(qRgb(0, 0, 0));
  }

  return colorTable;
}

bool GifRecorder::WriteGif(const QString& path) const {
  if (frames_.empty()) return false;

  QByteArray pathBytes = path.toLocal8Bit();
  const char* filename = pathBytes.constData();

  int error = 0;
  GifFileType* gif = EGifOpenFileName(filename, false, &error);
  if (!gif) {
    return false;
  }

  QVector<QRgb> colorTable = BuildColorTable(frames_);

  ColorMapObject* colorMap = GifMakeMapObject(256, nullptr);
  if (!colorMap) {
    EGifCloseFile(gif, &error);
    return false;
  }

  for (int i = 0; i < 256; ++i) {
    QRgb rgb = colorTable[i];
    colorMap->Colors[i].Red = static_cast<GifByteType>(qRed(rgb));
    colorMap->Colors[i].Green = static_cast<GifByteType>(qGreen(rgb));
    colorMap->Colors[i].Blue = static_cast<GifByteType>(qBlue(rgb));
  }

  if (EGifPutScreenDesc(gif, kWidth, kHeight, 8, 0, colorMap) == GIF_ERROR) {
    GifFreeMapObject(colorMap);
    EGifCloseFile(gif, &error);
    return false;
  }

  unsigned char netscape_ext[] = "NETSCAPE2.0";
  unsigned char netscape_data[] = {0x01, 0x00, 0x00};
  EGifPutExtensionLeader(gif, APPLICATION_EXT_FUNC_CODE);
  EGifPutExtensionBlock(gif, 11, netscape_ext);
  EGifPutExtensionBlock(gif, 3, netscape_data);
  EGifPutExtensionTrailer(gif);

  for (const auto& frame : frames_) {
    QImage img = frame.toImage();

    if (img.width() != kWidth || img.height() != kHeight) {
      img = img.scaled(kWidth, kHeight, Qt::IgnoreAspectRatio,
                       Qt::SmoothTransformation);
    }

    GifByteType* raster = new GifByteType[kWidth * kHeight];
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        QRgb rgb = img.pixel(x, y);
        int idx = static_cast<int>(colorTable.indexOf(rgb));
        if (idx < 0) {
          int minDist = INT_MAX;
          idx = 0;
          for (int i = 0; i < colorTable.size(); ++i) {
            QRgb c = colorTable[i];
            int dist = qAbs(qRed(rgb) - qRed(c)) +
                       qAbs(qGreen(rgb) - qGreen(c)) +
                       qAbs(qBlue(rgb) - qBlue(c));
            if (dist < minDist) {
              minDist = dist;
              idx = i;
            }
          }
        }
        raster[y * kWidth + x] = static_cast<GifByteType>(idx);
      }
    }

    unsigned char gce_data[4];
    gce_data[0] = 0;
    gce_data[1] = (kDelay / 10) & 0xFF;
    gce_data[2] = ((kDelay / 10) >> 8) & 0xFF;
    gce_data[3] = 0;

    EGifPutExtensionLeader(gif, GRAPHICS_EXT_FUNC_CODE);
    EGifPutExtensionBlock(gif, 4, gce_data);
    EGifPutExtensionTrailer(gif);

    if (EGifPutImageDesc(gif, 0, 0, kWidth, kHeight, 0, nullptr) == GIF_ERROR) {
      delete[] raster;
      GifFreeMapObject(colorMap);
      EGifCloseFile(gif, &error);
      return false;
    }

    for (int y = 0; y < kHeight; ++y) {
      if (EGifPutLine(gif, raster + y * kWidth, kWidth) == GIF_ERROR) {
        delete[] raster;
        GifFreeMapObject(colorMap);
        EGifCloseFile(gif, &error);
        return false;
      }
    }

    delete[] raster;
  }

  GifFreeMapObject(colorMap);
  if (EGifCloseFile(gif, &error) == GIF_ERROR) {
    return false;
  }

  return true;
}

}  // namespace s21
