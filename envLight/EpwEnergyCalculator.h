#ifndef EPWENERGYCALCULATOR_H
#define EPWENERGYCALCULATOR_H

#include "SunSky.hpp"

#include <QDate>
#include <QVector3D>

#include <algorithm>
#include <cmath>

/** 输入一条 EPW 记录计算太阳位置与太阳方向能量所需的参数。 */
struct EpwSunEnergyInput
{
    int year = 2001;
    int month = 1;
    int day = 1;
    int hour = 1;
    int minute = 0;
    int recordsPerHour = 1;
    double latitudeDeg = 0.0;
    double longitudeDeg = 0.0;
    double timeZoneHours = 0.0;
    double dhiWhPerM2 = 0.0;
    double dniWhPerM2 = 0.0;
    double ghiWhPerM2 = 0.0;
    int cieSkyType = 11;
};

/** EPW 地理/时间输入计算得到的太阳位置与能量结果。 */
struct EpwSunEnergyResult
{
    bool valid = false;
    double decimalHour = 0.0;
    double sunAzimuthDeg = 0.0;
    double sunAltitudeDeg = 0.0;
    double diffuseSkyRadianceWPerM2Sr = 0.0;
    double dhiWPerM2 = 0.0;
    double dniWPerM2 = 0.0;
    double ghiWPerM2 = 0.0;
    double estimatedGhiWPerM2 = 0.0;
    QVector3D sunDirectionEnu;
};


/**
 * @brief 计算指定天空方向的绝对散射天空辐亮度。
 * @param azimuthDeg 查询方向的方位角，北=0°、东=90°、南=180°、西=270°。
 * @param altitudeDeg 查询方向的高度角，地平线=0°、天顶=90°。
 * @param dhiWPerM2 当前时刻的水平面散射辐照度，单位 W/m²。
 * @param cieSkyType CIE Standard Sky 类型。
 * @param sunDirectionEnu 当前太阳方向，ENU 坐标系下的单位向量。
 * @return 查询方向的天空散射辐亮度，单位 W/(m²·sr)。DHI<=0 或输入无效时返回 0。
 * @note 本函数只做方向辐亮度计算，不负责 EPW 时间、经纬度到太阳位置的换算。
 */
inline double calculateDirectionalSkyRadiance(double azimuthDeg, double altitudeDeg, double dhiWPerM2, int cieSkyType, const QVector3D& sunDirectionEnu)
{
    if (!std::isfinite(azimuthDeg) || !std::isfinite(altitudeDeg) || !std::isfinite(dhiWPerM2) || dhiWPerM2 <= 0.0 || altitudeDeg < 0.0 || altitudeDeg > 90.0 || sunDirectionEnu.lengthSquared() <= 1.0e-12f) return 0.0;

    const double pi = 3.14159265358979323846;
    QVector3D normalizedSun = sunDirectionEnu.normalized();
    const SSLib::Vec3f sun(normalizedSun.x(), normalizedSun.y(), normalizedSun.z());
    const int altitudeSteps = 72;
    const int azimuthSteps = 288;
    const double dAltitude = (0.5 * pi) / static_cast<double>(altitudeSteps);
    const double dAzimuth = (2.0 * pi) / static_cast<double>(azimuthSteps);
    double projectedIntegral = 0.0;

    for (int altitudeIndex = 0; altitudeIndex < altitudeSteps; ++altitudeIndex) {
        const double altitude = (altitudeIndex + 0.5) * dAltitude;
        const double sinAltitude = std::sin(altitude);
        const double cosAltitude = std::cos(altitude);
        for (int azimuthIndex = 0; azimuthIndex < azimuthSteps; ++azimuthIndex) {
            const double azimuth = (azimuthIndex + 0.5) * dAzimuth;
            const SSLib::Vec3f direction(static_cast<float>(cosAltitude * std::sin(azimuth)), static_cast<float>(cosAltitude * std::cos(azimuth)), static_cast<float>(sinAltitude));
            const double relativeValue = std::max(0.0, static_cast<double>(SSLib::CIEStandardSky(cieSkyType, direction, sun, 1.0f)));
            projectedIntegral += relativeValue * sinAltitude * cosAltitude * dAltitude * dAzimuth;
        }
    }

    if (projectedIntegral <= 1.0e-12) return 0.0;
    const double azimuth = azimuthDeg * pi / 180.0;
    const double altitude = altitudeDeg * pi / 180.0;
    const double cosAltitude = std::cos(altitude);
    const SSLib::Vec3f queryDirection(static_cast<float>(cosAltitude * std::sin(azimuth)), static_cast<float>(cosAltitude * std::cos(azimuth)), static_cast<float>(std::sin(altitude)));
    const double relativeAtQuery = std::max(0.0, static_cast<double>(SSLib::CIEStandardSky(cieSkyType, queryDirection, sun, 1.0f)));
    return relativeAtQuery * (dhiWPerM2 / projectedIntegral);
}

/**
 * @brief 根据 EPW 的经纬度、时区、日期时间和辐射字段，自动计算太阳位置及太阳方向上的天空散射辐亮度。
 * @param input EPW 输入。hour/minute 按 EPW 区间结束时刻解释；DHI/DNI/GHI 传入 EPW 原始 Wh/m²。
 * @return 太阳 a/h、ENU 方向、换算后的 DHI/DNI/GHI 和太阳方向散射辐亮度。valid=false 表示输入日期时间无效。
 * @note diffuseSkyRadianceWPerM2Sr 是天空散射辐亮度 W/(m²·sr)，不包含 DNI；DNI 是直射辐照度 W/m²，两者单位不同不能直接相加。
 */
inline EpwSunEnergyResult calculateEpwSunEnergy(const EpwSunEnergyInput& input)
{
    EpwSunEnergyResult result;
    const QDate date(input.year, input.month, input.day);
    if (!date.isValid() || input.hour < 1 || input.hour > 24 || input.minute < 0 || input.minute > 60 || input.recordsPerHour < 1) return result;

    const double pi = 3.14159265358979323846;
    const int recordsPerHour = std::max(1, input.recordsPerHour);
    const double intervalHours = 1.0 / static_cast<double>(recordsPerHour);
    const double endHour = static_cast<double>(input.hour - 1) + static_cast<double>(input.minute) / 60.0;
    result.decimalHour = endHour - intervalHours * 0.5;
    result.dhiWPerM2 = std::isfinite(input.dhiWhPerM2) && input.dhiWhPerM2 >= 0.0 ? input.dhiWhPerM2 * recordsPerHour : 0.0;
    result.dniWPerM2 = std::isfinite(input.dniWhPerM2) && input.dniWhPerM2 >= 0.0 ? input.dniWhPerM2 * recordsPerHour : 0.0;
    result.ghiWPerM2 = std::isfinite(input.ghiWhPerM2) && input.ghiWhPerM2 >= 0.0 ? input.ghiWhPerM2 * recordsPerHour : 0.0;

    const SSLib::Vec3f sun = SSLib::SunDirection(static_cast<float>(result.decimalHour), static_cast<float>(input.timeZoneHours), date.dayOfYear(), static_cast<float>(input.latitudeDeg), static_cast<float>(input.longitudeDeg));
    result.sunDirectionEnu = QVector3D(sun[0], sun[1], sun[2]);
    if (result.sunDirectionEnu.lengthSquared() > 1.0e-12f) result.sunDirectionEnu.normalize();
    result.sunAzimuthDeg = std::atan2(static_cast<double>(result.sunDirectionEnu.x()), static_cast<double>(result.sunDirectionEnu.y())) * 180.0 / pi;
    if (result.sunAzimuthDeg < 0.0) result.sunAzimuthDeg += 360.0;
    result.sunAltitudeDeg = std::asin(std::max(-1.0, std::min(1.0, static_cast<double>(result.sunDirectionEnu.z())))) * 180.0 / pi;
    result.estimatedGhiWPerM2 = result.dhiWPerM2 + result.dniWPerM2 * std::max(0.0, std::sin(result.sunAltitudeDeg * pi / 180.0));

    if (result.dhiWPerM2 > 0.0 && result.sunAltitudeDeg >= 0.0) result.diffuseSkyRadianceWPerM2Sr = calculateDirectionalSkyRadiance(result.sunAzimuthDeg, result.sunAltitudeDeg, result.dhiWPerM2, input.cieSkyType, result.sunDirectionEnu);

    result.valid = true;
    return result;
}

#endif // EPWENERGYCALCULATOR_H
