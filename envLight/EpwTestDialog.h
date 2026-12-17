#ifndef EPWTESTDIALOG_H
#define EPWTESTDIALOG_H

#include "EpwData.hpp"
#include "EpwReader.h"
#include "SkyPolarWidget.h"
#include "SkyPerspectiveWidget.h"
#include "SunSky.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QList>
#include <QMessageBox>
#include <QPushButton>
#include <QPainter>
#include <QStackedLayout>
#include <QSpinBox>
#include <QSizePolicy>
#include <QSplitter>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <QVector3D>

#include <algorithm>
#include <array>
#include <cmath>


#include "EpwEnergyCalculator.h"

class EpwPerspectiveQueryOverlay final : public QWidget
{
public:
    explicit EpwPerspectiveQueryOverlay(QWidget* parent = nullptr) : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
    }

    void setQuery(double azimuthDeg, double altitudeDeg)
    {
        m_hasQuery = true;
        m_azimuthDeg = azimuthDeg;
        m_altitudeDeg = altitudeDeg;
        update();
    }

    void clearQuery()
    {
        m_hasQuery = false;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!m_hasQuery) return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF center(width() * 0.5, height() * 0.5);
        painter.setPen(QPen(QColor(255, 45, 45), 3.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, 11.0, 11.0);
        painter.drawLine(QPointF(center.x() - 18.0, center.y()), QPointF(center.x() + 18.0, center.y()));
        painter.drawLine(QPointF(center.x(), center.y() - 18.0), QPointF(center.x(), center.y() + 18.0));
        painter.setPen(QColor(255, 255, 255));
        const QString text = QString::fromUtf8("定位点  a=%1°  h=%2°").arg(m_azimuthDeg, 0, 'f', 2).arg(m_altitudeDeg, 0, 'f', 2);
        const QRectF labelRect(center.x() + 16.0, center.y() - 25.0, qMax(180.0, width() * 0.45), 24.0);
        painter.fillRect(labelRect.adjusted(-4.0, -2.0, 4.0, 2.0), QColor(0, 0, 0, 140));
        painter.drawText(labelRect, Qt::AlignLeft | Qt::AlignVCenter, text);
    }

private:
    bool m_hasQuery = false;
    double m_azimuthDeg = 0.0;
    double m_altitudeDeg = 0.0;
};

class EpwTestDialog final : public QDialog
{
public:
    explicit EpwTestDialog(QWidget* parent = nullptr) : QDialog(parent)
    {
        setWindowTitle(tr("EPW Test"));
        setWindowFlags(windowFlags() | Qt::WindowMinMaxButtonsHint);
        resize(960, 640);

        QGridLayout* root = new QGridLayout(this);
        root->setContentsMargins(8, 8, 8, 8);
        root->setHorizontalSpacing(6);
        root->setVerticalSpacing(6);
        QHBoxLayout* fileRow = new QHBoxLayout;
        QPushButton* loadButton = new QPushButton(tr("加载 EPW"), this);
        m_fileLabel = new QLabel(tr("未加载文件"), this);
        m_fileLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        fileRow->addWidget(loadButton);
        fileRow->addWidget(m_fileLabel, 1);
        root->addLayout(fileRow, 0, 0);

        QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
        root->addWidget(splitter, 1, 0);
        root->setRowStretch(1, 1);

        QWidget* left = new QWidget(splitter);
        QGridLayout* leftLayout = new QGridLayout(left);
        leftLayout->setContentsMargins(0, 0, 0, 0);
        leftLayout->setHorizontalSpacing(6);
        leftLayout->setVerticalSpacing(6);

        QGroupBox* recordGroup = new QGroupBox(tr("EPW 记录"), left);
        QFormLayout* recordForm = new QFormLayout(recordGroup);
        recordForm->setContentsMargins(8, 6, 8, 6);
        recordForm->setHorizontalSpacing(6);
        recordForm->setVerticalSpacing(3);
        m_recordSpin = new QSpinBox(recordGroup);
        m_recordSpin->setRange(1, 1);
        m_recordSpin->setEnabled(false);
        m_cieTypeCombo = new QComboBox(recordGroup);
        for (int type = 1; type <= 15; ++type) m_cieTypeCombo->addItem(tr("CIE Type %1").arg(type), type - 1);
        m_cieTypeCombo->setCurrentIndex(11);
        m_locationLabel = new QLabel("-", recordGroup);
        m_timeLabel = new QLabel("-", recordGroup);
        m_radiationLabel = new QLabel("-", recordGroup);
        m_radiationLabel->setWordWrap(true);
        m_sunLabel = new QLabel("-", recordGroup);
        recordForm->addRow(tr("记录序号:"), m_recordSpin);
        recordForm->addRow(tr("天空类型:"), m_cieTypeCombo);
        recordForm->addRow(tr("LOCATION:"), m_locationLabel);
        recordForm->addRow(tr("日期时间:"), m_timeLabel);
        recordForm->addRow(tr("辐照度:"), m_radiationLabel);
        recordForm->addRow(tr("太阳位置:"), m_sunLabel);
        leftLayout->addWidget(recordGroup, 0, 0);

        m_fieldTable = new QTableWidget(left);
        m_fieldTable->setColumnCount(5);
        m_fieldTable->setHorizontalHeaderLabels(QStringList() << tr("序号") << tr("字段") << tr("定义") << tr("值") << tr("单位"));
        m_fieldTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_fieldTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_fieldTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_fieldTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        m_fieldTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        m_fieldTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_fieldTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_fieldTable->verticalHeader()->setDefaultSectionSize(22);
        leftLayout->addWidget(m_fieldTable, 1, 0);
        leftLayout->setRowStretch(1, 1);

        QWidget* right = new QWidget(splitter);
        QGridLayout* rightLayout = new QGridLayout(right);
        rightLayout->setContentsMargins(0, 0, 0, 0);
        rightLayout->setHorizontalSpacing(6);
        rightLayout->setVerticalSpacing(6);
        m_viewTabs = new QTabWidget(right);

        QWidget* polarTab = new QWidget(m_viewTabs);
        QVBoxLayout* polarLayout = new QVBoxLayout(polarTab);
        polarLayout->setContentsMargins(0, 0, 0, 0);
        m_polar = new SkyPolarWidget(polarTab);
        m_polar->setMinimumSize(0, 0);
        m_polar->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        m_polar->setShowSunPaths(true);
        m_polar->setShowSegmentOutlines(true);
        polarLayout->addWidget(m_polar, 1);

        QWidget* perspectiveTab = new QWidget(m_viewTabs);
        QVBoxLayout* perspectiveTabLayout = new QVBoxLayout(perspectiveTab);
        perspectiveTabLayout->setContentsMargins(0, 0, 0, 0);
        QWidget* perspectiveContainer = new QWidget(perspectiveTab);
        QStackedLayout* perspectiveStack = new QStackedLayout(perspectiveContainer);
        perspectiveStack->setStackingMode(QStackedLayout::StackAll);
        perspectiveStack->setContentsMargins(0, 0, 0, 0);
        m_perspective = new SkyPerspectiveWidget(perspectiveContainer);
        m_perspective->setMinimumSize(0, 0);
        m_perspective->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        m_perspectiveQueryOverlay = new EpwPerspectiveQueryOverlay(perspectiveContainer);
        perspectiveStack->addWidget(m_perspective);
        perspectiveStack->addWidget(m_perspectiveQueryOverlay);
        perspectiveStack->setCurrentWidget(m_perspectiveQueryOverlay);
        m_perspectiveQueryOverlay->raise();
        perspectiveTabLayout->addWidget(perspectiveContainer, 1);

        m_viewTabs->addTab(polarTab, tr("Polar 图"));
        m_viewTabs->addTab(perspectiveTab, tr("Perspective View"));
        rightLayout->addWidget(m_viewTabs, 0, 0, 1, 2);
        rightLayout->setRowStretch(0, 1);

        QGroupBox* cameraGroup = new QGroupBox(tr("Local Camera"), right);
        QGridLayout* cameraLayout = new QGridLayout(cameraGroup);
        cameraLayout->setContentsMargins(8, 6, 8, 6);
        cameraLayout->setHorizontalSpacing(5);
        cameraLayout->setVerticalSpacing(4);
        m_localCameraCheck = new QCheckBox(tr("Local Camera"), cameraGroup);
        m_localCameraCheck->setToolTip(tr("勾选后 Xc/Yc/Zc 使用相机局部坐标；取消后使用世界 ENU 坐标。定位 a/h 时自动切换到 ENU 导航模式，以保证查询方向位于画面中心。"));
        m_cameraXSpin = makeCameraPositionSpin(cameraGroup);
        m_cameraYSpin = makeCameraPositionSpin(cameraGroup);
        m_cameraZSpin = makeCameraPositionSpin(cameraGroup);
        m_cameraAzimuthSpin = makeCameraAngleSpin(cameraGroup, -180.0, 359.9, 180.0);
        m_cameraPitchSpin = makeCameraAngleSpin(cameraGroup, -89.0, 89.0, 25.0);
        m_cameraRollSpin = makeCameraAngleSpin(cameraGroup, -180.0, 180.0, 0.0);
        m_cameraHfovSpin = makeCameraAngleSpin(cameraGroup, 1.0, 179.0, 100.0);
        m_cameraVfovSpin = makeCameraAngleSpin(cameraGroup, 1.0, 179.0, 80.0);
        cameraLayout->addWidget(m_localCameraCheck, 0, 0, 1, 2);
        cameraLayout->addWidget(new QLabel(tr("Xc:"), cameraGroup), 0, 2);
        cameraLayout->addWidget(m_cameraXSpin, 0, 3);
        cameraLayout->addWidget(new QLabel(tr("Yc:"), cameraGroup), 0, 4);
        cameraLayout->addWidget(m_cameraYSpin, 0, 5);
        cameraLayout->addWidget(new QLabel(tr("Zc:"), cameraGroup), 0, 6);
        cameraLayout->addWidget(m_cameraZSpin, 0, 7);
        cameraLayout->addWidget(new QLabel(tr("Yaw/Az:"), cameraGroup), 1, 0);
        cameraLayout->addWidget(m_cameraAzimuthSpin, 1, 1);
        cameraLayout->addWidget(new QLabel(tr("Pitch/Alt:"), cameraGroup), 1, 2);
        cameraLayout->addWidget(m_cameraPitchSpin, 1, 3);
        cameraLayout->addWidget(new QLabel(tr("Roll:"), cameraGroup), 1, 4);
        cameraLayout->addWidget(m_cameraRollSpin, 1, 5);
        cameraLayout->addWidget(new QLabel(tr("HFOV:"), cameraGroup), 1, 6);
        cameraLayout->addWidget(m_cameraHfovSpin, 1, 7);
        cameraLayout->addWidget(new QLabel(tr("VFOV:"), cameraGroup), 1, 8);
        cameraLayout->addWidget(m_cameraVfovSpin, 1, 9);
        rightLayout->addWidget(cameraGroup, 1, 0, 1, 2);

        QGroupBox* queryGroup = new QGroupBox(tr("指定天空位置查询"), right);
        QGridLayout* queryLayout = new QGridLayout(queryGroup);
        queryLayout->setContentsMargins(8, 6, 8, 6);
        queryLayout->setHorizontalSpacing(6);
        queryLayout->setVerticalSpacing(4);
        m_azimuthSpin = new QDoubleSpinBox(queryGroup);
        m_azimuthSpin->setRange(0.0, 359.999);
        m_azimuthSpin->setDecimals(3);
        m_azimuthSpin->setSuffix(QString::fromUtf8("°"));
        m_altitudeSpin = new QDoubleSpinBox(queryGroup);
        m_altitudeSpin->setRange(0.0, 90.0);
        m_altitudeSpin->setDecimals(3);
        m_altitudeSpin->setSuffix(QString::fromUtf8("°"));
        m_queryIntensityLabel = new QLabel(tr("光强：-- W/(m²·sr)"), queryGroup);
        m_queryIntensityLabel->setMinimumWidth(150);
        m_queryIntensityLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        QPushButton* queryButton = new QPushButton(tr("计算并定位"), queryGroup);
        QPushButton* epwSunButton = new QPushButton(tr("按 EPW 太阳位置计算"), queryGroup);
        epwSunButton->setToolTip(tr("使用当前 EPW 行的经纬度、时区、日期时间先计算太阳 a/h，再结合 DHI/DNI/GHI 计算能量。仅有经纬度和时间只能确定方向，不能确定真实辐射强度。"));
        m_epwEnergyLabel = new QLabel(tr("EPW太阳方向：--"), queryGroup);
        m_epwEnergyLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        queryLayout->addWidget(new QLabel(tr("方位角 a:"), queryGroup), 0, 0);
        queryLayout->addWidget(m_azimuthSpin, 0, 1);
        queryLayout->addWidget(new QLabel(tr("高度角 h:"), queryGroup), 0, 2);
        queryLayout->addWidget(m_altitudeSpin, 0, 3);
        queryLayout->addWidget(m_queryIntensityLabel, 0, 4);
        queryLayout->addWidget(queryButton, 0, 5);
        queryLayout->addWidget(m_epwEnergyLabel, 1, 0, 1, 5);
        queryLayout->addWidget(epwSunButton, 1, 5);
        queryLayout->setColumnStretch(4, 1);
        rightLayout->addWidget(queryGroup, 2, 0, 1, 2);

        m_queryResult = new QLabel(tr("光强：请先加载 EPW，然后输入 a/h。这里直接计算该天空方向的连续辐亮度，不从 Polar cell 取值；DNI 为太阳直射，单独显示。"), right);
        m_queryResult->setWordWrap(true);
        m_queryResult->setTextInteractionFlags(Qt::TextSelectableByMouse);
        rightLayout->addWidget(m_queryResult, 3, 0, 1, 2);

        splitter->addWidget(left);
        splitter->addWidget(right);
        splitter->setStretchFactor(0, 2);
        splitter->setStretchFactor(1, 3);
        splitter->setChildrenCollapsible(false);
        splitter->setSizes(QList<int>() << 250 << 370);

        connect(loadButton, &QPushButton::clicked, this, [this]() { loadEpw(); });
        connect(m_recordSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateRecord(); });
        connect(m_cieTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { updateRecord(); });
        connect(queryButton, &QPushButton::clicked, this, [this]() { queryPosition(); });
        connect(epwSunButton, &QPushButton::clicked, this, [this]() { calculateFromCurrentEpwInformation(); });
        connect(m_localCameraCheck, &QCheckBox::toggled, this, [this](bool) { applyCameraControls(); });
        const auto connectCameraSpin = [this](QDoubleSpinBox* spin) { connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double) { applyCameraControls(); }); };
        connectCameraSpin(m_cameraXSpin);
        connectCameraSpin(m_cameraYSpin);
        connectCameraSpin(m_cameraZSpin);
        connectCameraSpin(m_cameraAzimuthSpin);
        connectCameraSpin(m_cameraPitchSpin);
        connectCameraSpin(m_cameraRollSpin);
        connectCameraSpin(m_cameraHfovSpin);
        connectCameraSpin(m_cameraVfovSpin);

        populateFieldDefinitions(QStringList());
    }

private:
    struct FieldDefinition {
        const char* name;
        const char* description;
        const char* unit;
    };

    static const std::array<FieldDefinition, 35>& fieldDefinitions()
    {
        static const std::array<FieldDefinition, 35> definitions = {{
            {"Year", "年份", "-"}, {"Month", "月份", "-"}, {"Day", "日期", "-"}, {"Hour", "EPW 区间结束小时，范围 1~24", "h"}, {"Minute", "EPW 区间结束分钟", "min"},
            {"Data Source and Uncertainty Flags", "数据来源与不确定性标志", "-"}, {"Dry Bulb Temperature", "室外空气干球温度", "°C"}, {"Dew Point Temperature", "露点温度", "°C"}, {"Relative Humidity", "相对湿度", "%"}, {"Atmospheric Station Pressure", "气象站大气压力", "Pa"},
            {"Extraterrestrial Horizontal Radiation", "大气层外水平面太阳辐射", "Wh/m²"}, {"Extraterrestrial Direct Normal Radiation", "大气层外法向直射辐射", "Wh/m²"}, {"Horizontal Infrared Radiation from Sky", "天空水平红外辐射", "Wh/m²"}, {"Global Horizontal Radiation (GHI)", "水平面总太阳辐射", "Wh/m²"}, {"Direct Normal Radiation (DNI)", "垂直太阳光线平面的直射辐射", "Wh/m²"},
            {"Diffuse Horizontal Radiation (DHI)", "水平面天空散射辐射", "Wh/m²"}, {"Global Horizontal Illuminance", "水平面总照度", "lux"}, {"Direct Normal Illuminance", "法向直射照度", "lux"}, {"Diffuse Horizontal Illuminance", "水平面散射照度", "lux"}, {"Zenith Luminance", "天顶亮度", "cd/m²"},
            {"Wind Direction", "风向，表示风从哪个方向吹来", "°"}, {"Wind Speed", "风速", "m/s"}, {"Total Sky Cover", "总云量，0~10", "tenths"}, {"Opaque Sky Cover", "不透明云量，0~10", "tenths"}, {"Visibility", "能见度", "km"},
            {"Ceiling Height", "云底高度", "m"}, {"Present Weather Observation", "当前天气观测标记", "-"}, {"Present Weather Codes", "当前天气代码", "-"}, {"Precipitable Water", "可降水量", "mm"}, {"Aerosol Optical Depth", "气溶胶光学厚度", "-"},
            {"Snow Depth", "地面积雪深度", "cm"}, {"Days Since Last Snowfall", "距上次降雪天数", "day"}, {"Albedo", "地表反照率", "-"}, {"Liquid Precipitation Depth", "液态降水深度", "mm"}, {"Liquid Precipitation Quantity", "液态降水累计时段", "h"}
        }};
        return definitions;
    }

    static QDoubleSpinBox* makeCameraPositionSpin(QWidget* parent)
    {
        QDoubleSpinBox* spin = new QDoubleSpinBox(parent);
        spin->setRange(-0.95, 0.95);
        spin->setDecimals(3);
        spin->setSingleStep(0.05);
        spin->setValue(0.0);
        return spin;
    }

    static QDoubleSpinBox* makeCameraAngleSpin(QWidget* parent, double minimum, double maximum, double value)
    {
        QDoubleSpinBox* spin = new QDoubleSpinBox(parent);
        spin->setRange(minimum, maximum);
        spin->setDecimals(2);
        spin->setSingleStep(1.0);
        spin->setSuffix(QString::fromUtf8("°"));
        spin->setValue(value);
        return spin;
    }

    void applyCameraControls()
    {
        if (!m_perspective) return;
        SkyPerspectiveParameters parameters = m_perspective->parameters();
        parameters.localCamera = m_localCameraCheck && m_localCameraCheck->isChecked();
        parameters.cameraPositionLocal = QVector3D(static_cast<float>(m_cameraXSpin->value()), static_cast<float>(m_cameraYSpin->value()), static_cast<float>(m_cameraZSpin->value()));
        parameters.cameraAzimuthDeg = m_cameraAzimuthSpin->value();
        parameters.cameraPitchDeg = m_cameraPitchSpin->value();
        parameters.cameraRollDeg = m_cameraRollSpin->value();
        parameters.horizontalFovDeg = m_cameraHfovSpin->value();
        parameters.verticalFovDeg = m_cameraVfovSpin->value();
        parameters.useFiniteSkySphere = true;
        m_perspective->setParameters(parameters);
        if (m_perspectiveQueryOverlay) m_perspectiveQueryOverlay->raise();
    }

    void loadEpw()
    {
        const QString path = QFileDialog::getOpenFileName(this, tr("加载 EPW 文件"), QString(), tr("EnergyPlus Weather (*.epw);;所有文件 (*.*)"));
        if (path.isEmpty()) return;

        EpwDocument document;
        if (!EpwReader::read(path, document)) {
            QMessageBox::warning(this, tr("EPW Test"), tr("EPW 文件读取失败。"));
            return;
        }

        QFile rawFile(path);
        if (!rawFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("EPW Test"), tr("无法读取 EPW 原始字段。"));
            return;
        }

        QTextStream stream(&rawFile);
        for (int i = 0; i < 8 && !stream.atEnd(); ++i) stream.readLine();
        QVector<QStringList> rawRows;
        while (!stream.atEnd()) {
            const QString line = stream.readLine();
            if (line.trimmed().isEmpty()) continue;
            const QStringList fields = line.split(',');
            if (fields.size() >= 35) rawRows.push_back(fields);
        }

        m_document = document;
        m_rawRows = rawRows;
        m_fileLabel->setText(path);
        const int count = std::min(m_document.records.size(), m_rawRows.size());
        if (count <= 0) {
            m_recordSpin->setEnabled(false);
            QMessageBox::warning(this, tr("EPW Test"), tr("文件中没有有效逐时记录。"));
            return;
        }

        m_recordSpin->blockSignals(true);
        m_recordSpin->setRange(1, count);
        m_recordSpin->setValue(1);
        m_recordSpin->setEnabled(true);
        m_recordSpin->blockSignals(false);
        m_hasDocument = true;
        updateRecord();
    }

    double midpointHour(const EpwRecord& record) const
    {
        const double intervalHours = 1.0 / std::max(1, m_document.recordsPerHour);
        const double endHour = static_cast<double>(record.hour - 1) + static_cast<double>(record.minute) / 60.0;
        return endHour - intervalHours * 0.5;
    }

    static double validRadiation(double value, int recordsPerHour)
    {
        return std::isfinite(value) && value >= 0.0 ? value * std::max(1, recordsPerHour) : 0.0;
    }

    void updateRecord()
    {
        if (!m_hasDocument || m_document.records.isEmpty()) return;
        const int index = std::max(0, std::min(m_recordSpin->value() - 1, m_document.records.size() - 1));
        const EpwRecord& record = m_document.records[index];
        const double decimalHour = midpointHour(record);
        const QDate date(record.year, record.month, record.day);
        const double factor = std::max(1, m_document.recordsPerHour);
        const double ghi = validRadiation(record.ghi, m_document.recordsPerHour);
        const double dni = validRadiation(record.dni, m_document.recordsPerHour);
        const double dhi = validRadiation(record.dhi, m_document.recordsPerHour);

        m_locationLabel->setText(tr("%1, %2, %3 | Lat %4°, Lon %5°, TZ %6").arg(m_document.location.city).arg(m_document.location.stateProvince).arg(m_document.location.country).arg(m_document.location.latitude, 0, 'f', 4).arg(m_document.location.longitude, 0, 'f', 4).arg(m_document.location.timeZone, 0, 'f', 1));
        m_timeLabel->setText(tr("%1-%2-%3  EPW=%4:%5  中点=%6 h  records/hour=%7").arg(record.year).arg(record.month, 2, 10, QLatin1Char('0')).arg(record.day, 2, 10, QLatin1Char('0')).arg(record.hour, 2, 10, QLatin1Char('0')).arg(record.minute, 2, 10, QLatin1Char('0')).arg(decimalHour, 0, 'f', 3).arg(m_document.recordsPerHour));

        const SSLib::Vec3f sun = SSLib::SunDirection(static_cast<float>(decimalHour), static_cast<float>(m_document.location.timeZone), date.dayOfYear(), static_cast<float>(m_document.location.latitude), static_cast<float>(m_document.location.longitude));
        QVector3D sunDirection(sun[0], sun[1], sun[2]);
        if (sunDirection.lengthSquared() > 1.0e-12f) sunDirection.normalize();
        double sunAzimuth = std::atan2(static_cast<double>(sunDirection.x()), static_cast<double>(sunDirection.y())) * 180.0 / 3.14159265358979323846;
        if (sunAzimuth < 0.0) sunAzimuth += 360.0;
        const double sunAltitude = std::asin(std::max(-1.0, std::min(1.0, static_cast<double>(sunDirection.z())))) * 180.0 / 3.14159265358979323846;
        const double calculatedGhi = dhi + dni * std::max(0.0, std::sin(sunAltitude * 3.14159265358979323846 / 180.0));

        m_radiationLabel->setText(tr("GHI=%1 W/m², DNI=%2 W/m², DHI=%3 W/m²；由 DNI·sin(h)+DHI 估算 GHI=%4 W/m²。原 EPW 辐射字段按区间为 Wh/m²，本界面乘 records/hour 转为平均 W/m²（factor=%5）。").arg(ghi, 0, 'f', 3).arg(dni, 0, 'f', 3).arg(dhi, 0, 'f', 3).arg(calculatedGhi, 0, 'f', 3).arg(factor, 0, 'f', 0));
        m_sunLabel->setText(tr("a=%1°, h=%2°，ENU=(%3, %4, %5)").arg(sunAzimuth, 0, 'f', 3).arg(sunAltitude, 0, 'f', 3).arg(sunDirection.x(), 0, 'f', 5).arg(sunDirection.y(), 0, 'f', 5).arg(sunDirection.z(), 0, 'f', 5));

        m_polar->setCieSkyType(m_cieTypeCombo->currentData().toInt());
        m_polar->setLocation(m_document.location.latitude, m_document.location.longitude, m_document.location.timeZone);
        m_polar->setDateTime(date, decimalHour);
        m_polar->setDiffuseHorizontalIrradiance(dhi);
        m_polar->clearQueryMarker();

        SkyPerspectiveParameters perspectiveParameters = m_perspective->parameters();
        perspectiveParameters.cieSkyType = m_cieTypeCombo->currentData().toInt();
        perspectiveParameters.customCoefficients = false;
        perspectiveParameters.scaleMode = SkyAbsoluteScaleMode::DiffuseHorizontalIrradiance;
        perspectiveParameters.targetValue = dhi;
        perspectiveParameters.directNormalValue = dni;
        perspectiveParameters.sunDirection = sunDirection;
        perspectiveParameters.colorMode = SkyColorMode::NaturalPreview;
        perspectiveParameters.localCamera = false;
        perspectiveParameters.cameraPositionLocal = QVector3D(0.0f, 0.0f, 0.0f);
        perspectiveParameters.cameraAzimuthDeg = 180.0;
        perspectiveParameters.cameraPitchDeg = 25.0;
        perspectiveParameters.cameraRollDeg = 0.0;
        perspectiveParameters.horizontalFovDeg = 100.0;
        perspectiveParameters.verticalFovDeg = 80.0;
        perspectiveParameters.useFiniteSkySphere = true;
        perspectiveParameters.showSunDisk = true;
        perspectiveParameters.showSunGlow = true;
        m_perspective->setParameters(perspectiveParameters);
        if (m_localCameraCheck) m_localCameraCheck->setChecked(false);
        if (m_cameraXSpin) m_cameraXSpin->setValue(0.0);
        if (m_cameraYSpin) m_cameraYSpin->setValue(0.0);
        if (m_cameraZSpin) m_cameraZSpin->setValue(0.0);
        if (m_cameraAzimuthSpin) m_cameraAzimuthSpin->setValue(180.0);
        if (m_cameraPitchSpin) m_cameraPitchSpin->setValue(25.0);
        if (m_cameraRollSpin) m_cameraRollSpin->setValue(0.0);
        if (m_cameraHfovSpin) m_cameraHfovSpin->setValue(100.0);
        if (m_cameraVfovSpin) m_cameraVfovSpin->setValue(80.0);
        m_perspectiveQueryOverlay->clearQuery();
        m_perspectiveQueryOverlay->raise();
        m_queryIntensityLabel->setText(tr("光强：-- W/(m²·sr)"));
        if (m_epwEnergyLabel) m_epwEnergyLabel->setText(tr("EPW太阳方向：--"));
        m_queryResult->setText(tr("输入方位角 a 和高度角 h 后点击“计算并定位”；或者点击“按 EPW 太阳位置计算”，直接由当前 EPW 行的经纬度、时区、日期时间自动计算太阳 a/h 和太阳方向散射辐亮度。"));

        if (index < m_rawRows.size()) populateFieldDefinitions(m_rawRows[index]);
    }

    void populateFieldDefinitions(const QStringList& values)
    {
        const auto& definitions = fieldDefinitions();
        m_fieldTable->setRowCount(static_cast<int>(definitions.size()));
        for (int row = 0; row < static_cast<int>(definitions.size()); ++row) {
            const FieldDefinition& definition = definitions[static_cast<std::size_t>(row)];
            const QString value = row < values.size() ? values[row].trimmed() : QString();
            m_fieldTable->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
            m_fieldTable->setItem(row, 1, new QTableWidgetItem(QString::fromUtf8(definition.name)));
            m_fieldTable->setItem(row, 2, new QTableWidgetItem(QString::fromUtf8(definition.description)));
            m_fieldTable->setItem(row, 3, new QTableWidgetItem(value));
            m_fieldTable->setItem(row, 4, new QTableWidgetItem(QString::fromUtf8(definition.unit)));
        }
    }

    static QVector3D directionFromAzimuthAltitude(double azimuthDeg, double altitudeDeg)
    {
        const double pi = 3.14159265358979323846;
        const double azimuth = azimuthDeg * pi / 180.0;
        const double altitude = altitudeDeg * pi / 180.0;
        const double cosAltitude = std::cos(altitude);
        return QVector3D(static_cast<float>(cosAltitude * std::sin(azimuth)), static_cast<float>(cosAltitude * std::cos(azimuth)), static_cast<float>(std::sin(altitude)));
    }

    /**
     * @brief 计算指定 a/h 方向的天空散射辐亮度。
     * @param azimuthDeg 查询方向方位角，北=0°、东=90°、南=180°、西=270°。
     * @param altitudeDeg 查询方向高度角，地平线=0°、天顶=90°。
     * @param record 当前 EPW 记录，用于取得时间和 DHI。
     * @return 查询方向的散射天空辐亮度，单位 W/(m²·sr)。
     * @note 太阳位置由当前 EPW 记录的时间、经纬度和时区计算；实际方向辐亮度计算复用 calculateDirectionalSkyRadiance()，不在此重复半球积分代码。
     */
    double directionalSkyRadiance(double azimuthDeg, double altitudeDeg, const EpwRecord& record) const
    {
        const QDate date(record.year, record.month, record.day);
        const double dhi = validRadiation(record.dhi, m_document.recordsPerHour);
        if (!date.isValid() || dhi <= 0.0) return 0.0;

        const double decimalHour = midpointHour(record);
        const SSLib::Vec3f sun = SSLib::SunDirection(static_cast<float>(decimalHour), static_cast<float>(m_document.location.timeZone), date.dayOfYear(), static_cast<float>(m_document.location.latitude), static_cast<float>(m_document.location.longitude));
        const QVector3D sunDirectionEnu(sun[0], sun[1], sun[2]);
        return calculateDirectionalSkyRadiance(azimuthDeg, altitudeDeg, dhi, m_cieTypeCombo->currentData().toInt(), sunDirectionEnu);
    }

    /** 使用当前 EPW 记录的地理位置、时间和辐射字段计算太阳位置及太阳方向能量。 */
    void calculateFromCurrentEpwInformation()
    {
        if (!m_hasDocument) {
            QMessageBox::information(this, tr("EPW Test"), tr("请先加载 EPW 文件。"));
            return;
        }

        const int index = std::max(0, std::min(m_recordSpin->value() - 1, m_document.records.size() - 1));
        const EpwRecord& record = m_document.records[index];
        EpwSunEnergyInput input;
        input.year = record.year;
        input.month = record.month;
        input.day = record.day;
        input.hour = record.hour;
        input.minute = record.minute;
        input.recordsPerHour = m_document.recordsPerHour;
        input.latitudeDeg = m_document.location.latitude;
        input.longitudeDeg = m_document.location.longitude;
        input.timeZoneHours = m_document.location.timeZone;
        input.dhiWhPerM2 = record.dhi;
        input.dniWhPerM2 = record.dni;
        input.ghiWhPerM2 = record.ghi;
        input.cieSkyType = m_cieTypeCombo->currentData().toInt();

        const EpwSunEnergyResult result = calculateEpwSunEnergy(input);
        if (!result.valid) {
            QMessageBox::warning(this, tr("EPW Test"), tr("当前 EPW 记录的日期时间参数无效。"));
            return;
        }

        m_azimuthSpin->setValue(result.sunAzimuthDeg);
        m_altitudeSpin->setValue(std::max(0.0, std::min(90.0, result.sunAltitudeDeg)));
        m_polar->setQueryMarker(result.sunAzimuthDeg, result.sunAltitudeDeg);
        SkyPerspectiveParameters perspectiveParameters = m_perspective->parameters();
        perspectiveParameters.localCamera = false;
        perspectiveParameters.cameraAzimuthDeg = result.sunAzimuthDeg;
        perspectiveParameters.cameraPitchDeg = std::max(-89.0, std::min(89.0, result.sunAltitudeDeg));
        perspectiveParameters.useFiniteSkySphere = true;
        m_perspective->setParameters(perspectiveParameters);
        if (m_localCameraCheck) m_localCameraCheck->setChecked(false);
        if (m_cameraAzimuthSpin) m_cameraAzimuthSpin->setValue(result.sunAzimuthDeg);
        if (m_cameraPitchSpin) m_cameraPitchSpin->setValue(std::max(-89.0, std::min(89.0, result.sunAltitudeDeg)));
        m_perspectiveQueryOverlay->setQuery(result.sunAzimuthDeg, result.sunAltitudeDeg);
        m_perspectiveQueryOverlay->raise();
        m_queryIntensityLabel->setText(tr("光强：%1 W/(m²·sr)").arg(result.diffuseSkyRadianceWPerM2Sr, 0, 'g', 10));
        m_epwEnergyLabel->setText(tr("EPW太阳方向：a=%1°, h=%2° | 散射辐亮度=%3 W/(m²·sr) | DNI=%4 W/m²").arg(result.sunAzimuthDeg, 0, 'f', 3).arg(result.sunAltitudeDeg, 0, 'f', 3).arg(result.diffuseSkyRadianceWPerM2Sr, 0, 'g', 10).arg(result.dniWPerM2, 0, 'f', 3));
        //if (m_viewTabs) m_viewTabs->setCurrentIndex(1);

        m_queryResult->setText(tr("API calculateEpwSunEnergy() 已直接使用当前 EPW 行：Lat=%1°, Lon=%2°, TZ=%3, %4-%5-%6 %7:%8。先计算太阳 a/h，再用 DHI=%9 W/m² 对 CIE 天空做半球积分标定，得到太阳方向天空散射辐亮度 %10 W/(m²·sr)。DNI=%11 W/m² 为太阳直射分量，单位不同，不与散射辐亮度直接相加；EPW GHI=%12 W/m²，DHI+DNI·sin(h)=%13 W/m²。")
            .arg(input.latitudeDeg, 0, 'f', 4).arg(input.longitudeDeg, 0, 'f', 4).arg(input.timeZoneHours, 0, 'f', 1)
            .arg(input.year).arg(input.month, 2, 10, QLatin1Char('0')).arg(input.day, 2, 10, QLatin1Char('0')).arg(input.hour, 2, 10, QLatin1Char('0')).arg(input.minute, 2, 10, QLatin1Char('0'))
            .arg(result.dhiWPerM2, 0, 'f', 3).arg(result.diffuseSkyRadianceWPerM2Sr, 0, 'g', 10).arg(result.dniWPerM2, 0, 'f', 3).arg(result.ghiWPerM2, 0, 'f', 3).arg(result.estimatedGhiWPerM2, 0, 'f', 3));
    }

    void queryPosition()
    {
        if (!m_hasDocument) {
            QMessageBox::information(this, tr("EPW Test"), tr("请先加载 EPW 文件。"));
            return;
        }

        const double azimuth = m_azimuthSpin->value();
        const double altitude = m_altitudeSpin->value();
        const int index = std::max(0, std::min(m_recordSpin->value() - 1, m_document.records.size() - 1));
        const EpwRecord& record = m_document.records[index];
        const double intensity = directionalSkyRadiance(azimuth, altitude, record);

        m_polar->setQueryMarker(azimuth, altitude);
        SkyPerspectiveParameters perspectiveParameters = m_perspective->parameters();
        perspectiveParameters.localCamera = false;
        perspectiveParameters.cameraAzimuthDeg = azimuth;
        perspectiveParameters.cameraPitchDeg = altitude;
        perspectiveParameters.useFiniteSkySphere = true;
        m_perspective->setParameters(perspectiveParameters);
        if (m_localCameraCheck) m_localCameraCheck->setChecked(false);
        if (m_cameraAzimuthSpin) m_cameraAzimuthSpin->setValue(azimuth);
        if (m_cameraPitchSpin) m_cameraPitchSpin->setValue(altitude);
        m_perspectiveQueryOverlay->setQuery(azimuth, altitude);
        m_perspectiveQueryOverlay->raise();
        m_queryIntensityLabel->setText(tr("光强：%1 W/(m²·sr)").arg(intensity, 0, 'g', 10));
        //if (m_viewTabs) m_viewTabs->setCurrentIndex(1);

        m_queryResult->setText(tr("查询位置 a=%1°, h=%2°。该值直接由 CIE Sky 在这个精确方向上的相对辐亮度，经当前 EPW 行 DHI 半球积分标定后得到，不读取 Polar cell；单位为 W/(m²·sr)。Polar 仅用于显示定位点，Perspective View 已自动朝向该方向。DNI 太阳直射不包含在此天空散射方向值中。").arg(azimuth, 0, 'f', 3).arg(altitude, 0, 'f', 3));
    }

private:
    EpwDocument m_document;
    QVector<QStringList> m_rawRows;
    bool m_hasDocument = false;
    QLabel* m_fileLabel = nullptr;
    QSpinBox* m_recordSpin = nullptr;
    QComboBox* m_cieTypeCombo = nullptr;
    QLabel* m_locationLabel = nullptr;
    QLabel* m_timeLabel = nullptr;
    QLabel* m_radiationLabel = nullptr;
    QLabel* m_sunLabel = nullptr;
    QTableWidget* m_fieldTable = nullptr;
    SkyPolarWidget* m_polar = nullptr;
    SkyPerspectiveWidget* m_perspective = nullptr;
    EpwPerspectiveQueryOverlay* m_perspectiveQueryOverlay = nullptr;
    QDoubleSpinBox* m_azimuthSpin = nullptr;
    QDoubleSpinBox* m_altitudeSpin = nullptr;
    QLabel* m_queryResult = nullptr;
    QLabel* m_queryIntensityLabel = nullptr;
    QLabel* m_epwEnergyLabel = nullptr;
    QCheckBox* m_localCameraCheck = nullptr;
    QDoubleSpinBox* m_cameraXSpin = nullptr;
    QDoubleSpinBox* m_cameraYSpin = nullptr;
    QDoubleSpinBox* m_cameraZSpin = nullptr;
    QDoubleSpinBox* m_cameraAzimuthSpin = nullptr;
    QDoubleSpinBox* m_cameraPitchSpin = nullptr;
    QDoubleSpinBox* m_cameraRollSpin = nullptr;
    QDoubleSpinBox* m_cameraHfovSpin = nullptr;
    QDoubleSpinBox* m_cameraVfovSpin = nullptr;
    QTabWidget* m_viewTabs = nullptr;
};

#endif // EPWTESTDIALOG_H
