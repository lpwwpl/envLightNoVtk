#ifndef SUNSKY_HPP
#define SUNSKY_HPP

#include "VL234f.hpp"

namespace SSLib {

    // CIE ģϵ
    struct CIESkyCoefficients {
        float a = 0.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 0.0f;
        float e = 0.0f;
    };

    // ̫+X +Y +Z 춥
    // decimalHour (̫ʱ 10.5)timeZone (UTC ƫ)dayOfYear (1-366)latitude/longitude ()
    Vec3f SunDirection(float decimalHour, float timeZone, int dayOfYear,
        float latitudeDeg, float longitudeDeg);

    // CIE ׼ȣ춥 zenithValue
    float CIEStandardSky(int type, const Vec3f& direction, const Vec3f& toSun, float zenithValue);

    // ȡ׼յϵ
    CIESkyCoefficients CIEStandardSkyCoefficients(int type);

    // Զϵ
    float CIECustomSky(const CIESkyCoefficients& coeff, const Vec3f& direction,
        const Vec3f& toSun, float zenithValue);

} // namespace SSLib

#endif // SUNSKY_HPP
