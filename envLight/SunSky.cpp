#include "SunSky.hpp"

#include <algorithm>
#include <cmath>


namespace SSLib {

namespace {

constexpr float PI =
    3.14159265358979323846f;
constexpr float HALF_PI = PI * 0.5f;
constexpr float DEG2RAD = PI / 180.0f;


// CIE S 011/E:2003 / ISO 15469:2004.
// Rows are CIE sky types 1-15; API remains 0-based.
const float kCoefficients[15][5] = {
    // a,     b,      c,     d,      e
    { 4.0f,  -0.70f,  0.0f, -1.0f,  0.00f }, // 1
    { 4.0f,  -0.70f,  2.0f, -1.5f,  0.15f }, // 2
    { 1.1f,  -0.80f,  0.0f, -1.0f,  0.00f }, // 3
    { 1.1f,  -0.80f,  2.0f, -1.5f,  0.15f }, // 4
    { 0.0f,  -1.00f,  0.0f, -1.0f,  0.00f }, // 5
    { 0.0f,  -1.00f,  2.0f, -1.5f,  0.15f }, // 6
    { 0.0f,  -1.00f,  5.0f, -2.5f,  0.30f }, // 7
    { 0.0f,  -1.00f, 10.0f, -3.0f,  0.45f }, // 8
    {-1.0f,  -0.55f,  2.0f, -1.5f,  0.15f }, // 9
    {-1.0f,  -0.55f,  5.0f, -2.5f,  0.30f }, // 10
    {-1.0f,  -0.55f, 10.0f, -3.0f,  0.45f }, // 11
    {-1.0f,  -0.32f, 10.0f, -3.0f,  0.45f }, // 12
    {-1.0f,  -0.32f, 16.0f, -3.0f,  0.30f }, // 13
    {-1.0f,  -0.15f, 16.0f, -3.0f,  0.30f }, // 14
    {-1.0f,  -0.15f, 24.0f, -2.8f,  0.15f }  // 15
};

/**
 * @brief 限制数值范围Float。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 value、low、high；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
//clampFloat(15.0f, 0.0f, 10.0f);  //  10.0f
//clampFloat(-3.0f, 0.0f, 10.0f);  //  0.0f
//clampFloat(5.0f, 0.0f, 10.0f);  //  5.0f
float clampFloat(float value, float low, float high)
{
	return std::max(low, std::min(value, high));
}

/**
 * @brief 执行 vector Length，用于太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 value；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
float vectorLength(const Vec3f& value)
{
    return std::sqrt(
        value.v[0] * value.v[0]
        + value.v[1] * value.v[1]
        + value.v[2] * value.v[2]);
}

/**
 * @brief 归一化d。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 value；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 Vec3f 结果。
 */
Vec3f normalized(const Vec3f& value)
{
    const float length = vectorLength(value);

    if (length <= 1.0e-8f)
        return {0.0f, 0.0f, 1.0f};

    return {
        value.v[0] / length,
        value.v[1] / length,
        value.v[2] / length
    };
}
/**
 * @brief 执行 luminance Gradation，用于太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 zenithAngle、a、b；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
//춥ǵȽ亯,ڴɢ / Ⱦ PreethamHosekBruneton ģ
//춥ļнǣһϵգ̫ȴ춥ƽһƽָɡ
//춥ļнǣȣ0 = Ϸ춥/2 = ƽ
//ϵaƽǿȣ / ٣
//ָϵbƽ䡰խĿһȡֵ
float luminanceGradation(float zenithAngle, float a, float b)
{
	if (zenithAngle >= HALF_PI)
		return 1.0f;

	const float cosZenith = std::max(1.0e-5f, std::cos(zenithAngle));
	//Perez
	return 1.0f + a * std::exp(b / cosZenith);
}

/**
 * @brief 执行 scattering Indicatrix，用于太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 angularDistance、c、d、e；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
//CIE ׼ͨģͣISO 15469 / CIE S 011 Լ Perez ȫģ еɢָʾScattering IndicatrixǰǸ luminanceGradation ʹõ
//ǣš۲췽̫֮ļнǣɢǣα仯Ҳ̫ΧĹΡԼɢɵȷֲ
//luminanceGradation ֱȱ仯춥  ƽߣ
//scatteringIndicatrix ˮƽ / Ƕȷȱ仯̫  Զ̫
float scatteringIndicatrix(float angularDistance, float c, float d, float e)
{
	const float cosine = std::cos(angularDistance);

	// Standard form:
	// 1 + c[exp(d*chi) - exp(d*pi/2)] + e*cos^2(chi)
	return 1.0f + c * (std::exp(d * angularDistance) - std::exp(d * HALF_PI)) + e * cosine * cosine;
}

/**
 * @brief 执行 relative Luminance，用于太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 rawDirection、rawSunDirection、a、b、c、d；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
//һշһ̫򣬷ظ÷ϵȣ춥ȹһ
float relativeLuminance(const Vec3f& rawDirection, const Vec3f& rawSunDirection, float a, float b, float c, float d, float e)
{
	const Vec3f direction = normalized(rawDirection);
	const Vec3f sunDirection = normalized(rawSunDirection);

	if (direction.v[2] <= 0.0f)
		return 0.0f;

	const float zenithAngle = std::acos(clampFloat(direction.v[2], -1.0f, 1.0f));

	const float sunZenithAngle = std::acos(clampFloat(sunDirection.v[2], -1.0f, 1.0f));

	const float cosineDistance = clampFloat(direction.dot(sunDirection), -1.0f, 1.0f);

	const float angularDistance = std::acos(cosineDistance);

	const float numerator = luminanceGradation(zenithAngle, a, b)        * scatteringIndicatrix(angularDistance, c, d, e);

	const float denominator = luminanceGradation(0.0f, a, b)        * scatteringIndicatrix(sunZenithAngle, c, d, e);

	if (std::abs(denominator) <= 1.0e-8f)
		return 0.0f;

	return std::max(0.0f, numerator / denominator);
}

/**
 * @brief 根据日期、地点和本地时间计算太阳在ENU坐标系中的单位方向。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 decimalHour、timeZone、dayOfYear、latitudeDeg、longitudeDeg；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 Vec3f 结果。
 */
} // namespace

//ڡʱ䡢γȼ̫ ĺõ NOAAҺʹ֣̫λý㷨һӹ۲ָ̫ĵλϵ --ϣEast-North-UpENU
Vec3f SunDirection(float decimalHour, float timeZone, int dayOfYear, float latitudeDeg, float longitudeDeg)
{
	const float latitude = latitudeDeg * DEG2RAD;

	// Fractional year and NOAA-style engineering approximation.
	const float gamma = 2.0f * PI / 365.0f * (static_cast<float>(dayOfYear - 1) + (decimalHour - 12.0f) / 24.0f);

	const float equationOfTime = 229.18f * (0.000075f + 0.001868f * std::cos(gamma) - 0.032077f * std::sin(gamma) - 0.014615f * std::cos(2.0f * gamma) - 0.040849f * std::sin(2.0f * gamma));

	const float declination =
		0.006918f
		- 0.399912f * std::cos(gamma)
		+ 0.070257f * std::sin(gamma)
		- 0.006758f * std::cos(2.0f * gamma)
		+ 0.000907f * std::sin(2.0f * gamma)
		- 0.002697f * std::cos(3.0f * gamma)
		+ 0.001480f * std::sin(3.0f * gamma);

	float trueSolarMinutes = decimalHour * 60.0f + equationOfTime + 4.0f * longitudeDeg - 60.0f * timeZone;

	while (trueSolarMinutes < 0.0f)
		trueSolarMinutes += 1440.0f;

	while (trueSolarMinutes >= 1440.0f)
		trueSolarMinutes -= 1440.0f;

	const float hourAngle = (trueSolarMinutes / 4.0f - 180.0f) * DEG2RAD;

	const float cosDeclination = std::cos(declination);
	const float sinDeclination = std::sin(declination);
	const float cosLatitude = std::cos(latitude);
	const float sinLatitude = std::sin(latitude);
	const float cosHourAngle = std::cos(hourAngle);
	const float sinHourAngle = std::sin(hourAngle);

	// Local East-North-Up coordinates.
	const float east = -cosDeclination * sinHourAngle;

	const float north = cosLatitude * sinDeclination - sinLatitude * cosDeclination * cosHourAngle;

	const float up = sinLatitude * sinDeclination + cosLatitude * cosDeclination * cosHourAngle;

	const Vec3f direction = { east, north, up };
	return normalized(direction);
}

/**
 * @brief 计算CIE相关量Standard Sky。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 type、direction、toSun、zenithValue；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
float CIEStandardSky(
    int type,
    const Vec3f& direction,
    const Vec3f& toSun,
    float zenithValue)
{
    if (type < 0 || type >= 15)
        type = 0;

    const float* coefficients =
        kCoefficients[type];

    return relativeLuminance(
        direction,
        toSun,
        coefficients[0],
        coefficients[1],
        coefficients[2],
        coefficients[3],
        coefficients[4])
        * zenithValue;
}

/**
 * @brief 计算CIE相关量Standard Sky Coefficients。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 type；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 CIESkyCoefficients 结果。
 */
CIESkyCoefficients
CIEStandardSkyCoefficients(int type)
{
    if (type < 0 || type >= 15)
        type = 0;

    const float* coefficients =
        kCoefficients[type];

    return {
        coefficients[0],
        coefficients[1],
        coefficients[2],
        coefficients[3],
        coefficients[4]
    };
}

/**
 * @brief 计算CIE相关量Custom Sky。
 * @details 所属模块：太阳位置、CIE标准天空亮度分布及相关数学计算。
 * @param 参数 coefficients、direction、toSun、zenithValue；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 float 结果。
 */
float CIECustomSky(
    const CIESkyCoefficients& coefficients,
    const Vec3f& direction,
    const Vec3f& toSun,
    float zenithValue)
{
    return relativeLuminance(
        direction,
        toSun,
        coefficients.a,
        coefficients.b,
        coefficients.c,
        coefficients.d,
        coefficients.e)
        * zenithValue;
}

} // namespace SSLib
