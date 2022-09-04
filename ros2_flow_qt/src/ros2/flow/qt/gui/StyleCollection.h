#pragma once

#include <QtCore/QJsonObject>
#include <QColor>
#include <QRandomGenerator>

namespace ros2::flow::qt::gui {

namespace ComponentStyle {

static double ConnectionPointDiameter = 16.0;
static double Width_space = 20.0;
static QColor SelectedBoundaryColor = QColor(255, 165, 0);
static QColor NormalBoundaryColor = QColor(255, 255, 255);
static double PenWidth = 1.0;
static QColor GradientColor0 = QColor(211,211,211);
static QColor GradientColor1 = QColor(80, 80, 80);
static QColor GradientColor2= QColor(64, 64, 64);
static QColor GradientColor3 = QColor(58, 58, 58);
static QColor ErrorColor = QColor(255,0,0);
static QColor WarningColor = QColor(255,127,0);
static double Opacity = 0.8f;
static QColor FontColor = QColor(255,255,255);
static QColor ShadowColor = QColor(20, 20, 20);

static inline QColor normalColor(QString typeId) {
    uint hash = qHash(typeId);

    std::size_t const hue_range = 0xFF;

    QRandomGenerator gen(hash);
    unsigned hue = gen.generate() % hue_range;

    unsigned sat = 120 + hash % 129;

    return QColor::fromHsl(hue,
                         sat,
                         160);
}

}

namespace GridStyle {

static QColor BackgroundColor = QColor(53, 53, 53);
static QColor FineGridColor = QColor(60, 60, 60);
static QColor CoarseGridColor = QColor(25, 25, 25);

}

namespace ConnectionStyle {

static QColor NormalColor = QColor::fromHsl(76,120,160);
static QColor SelectedColor = QColor(211,211,211);
static QColor SelectedHaloColor = QColor(0,191,255);
static QColor ConstructionColor = QColor(211,211,211);

static double LineWidth = 3.0;

}

}
