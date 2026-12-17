#ifndef PANORAMA_PROCESSOR_H
#define PANORAMA_PROCESSOR_H

#include <string>
#include <vector>
#include <cstdint>
class QPointF;
class QVector3D;
// 8-bit display image. RGB values are expected in [0, 255].
struct sRGB {
/**
 * @brief 执行 s RGB，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 r_、g_、b_、b_；具体类型、单位和默认值以函数签名为准。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    double r, g, b;
    sRGB(double r_ = 0.0, double g_ = 0.0, double b_ = 0.0) : r(r_), g(g_), b(b_) {}

    sRGB operator*(double s) const { return sRGB(r * s, g * s, b * s); }
    sRGB operator+(const sRGB& other) const { return sRGB(r + other.r, g + other.g, b + other.b); }
};

struct Image {
    int width, height;
/**
 * @brief 执行 Image，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 无显式参数。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    std::vector<std::vector<sRGB>> data; // data[y][x], display-only 8-bit range
/**
 * @brief 执行 Image，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 w、h；具体类型、单位和默认值以函数签名为准。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    Image() : width(0), height(0) {}
    Image(int w, int h) : width(w), height(h) {
        data.resize(static_cast<size_t>(h), std::vector<sRGB>(static_cast<size_t>(w)));
    }
/**
 * @brief 执行 at，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 x、y；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 sRGB& 结果。
 */
    sRGB& at(int x, int y) { return data[static_cast<size_t>(y)][static_cast<size_t>(x)]; }
/**
 * @brief 执行 at，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 x、y；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 sRGB& 结果。
 */
    const sRGB& at(int x, int y) const { return data[static_cast<size_t>(y)][static_cast<size_t>(x)]; }
};

// Scene-linear floating-point RGB. Values are intentionally NOT clamped to [0,1] or [0,255].
// HDR/EXR radiance ratios are preserved in this representation.
struct LinearRGB {
/**
 * @brief 执行 Linear RGB，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 r_、g_、b_、b_；具体类型、单位和默认值以函数签名为准。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    float r, g, b;
    LinearRGB(float r_ = 0.0f, float g_ = 0.0f, float b_ = 0.0f) : r(r_), g(g_), b(b_) {}

    LinearRGB operator*(float s) const { return LinearRGB(r * s, g * s, b * s); }
    LinearRGB operator+(const LinearRGB& other) const { return LinearRGB(r + other.r, g + other.g, b + other.b); }
};

struct HDRImage {
    int width, height;
/**
 * @brief 执行 HDRImage，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 无显式参数。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    std::vector<LinearRGB> data; // contiguous row-major scene-linear pixels

/**
 * @brief 执行 HDRImage，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 w；具体类型、单位和默认值以函数签名为准。
 * @return 无返回值；通过对象状态或输出参数体现结果。
 */
    HDRImage() : width(0), height(0) {}
    HDRImage(int w, int h)
        : width(w), height(h),
          data(static_cast<size_t>(w) * static_cast<size_t>(h)) {}

/**
 * @brief 执行 at，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 x、y；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 LinearRGB& 结果。
 */
    LinearRGB& at(int x, int y) {
        return data[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
    }
/**
 * @brief 执行 at，用于全景图像数据结构、读取与投影处理接口。
 * @details 所属模块：全景图像数据结构、读取与投影处理接口。
 * @param 参数 x、y；具体类型、单位和默认值以函数签名为准。
 * @return 返回函数签名声明的 LinearRGB& 结果。
 */
    const LinearRGB& at(int x, int y) const {
        return data[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
    }
};
struct PanoramaBasis
{
	// Source panorama coordinate axes expressed in ENU world space.
	//
	// source u=0.50 -> north
	// source u=0.75 -> east
	// source v=0.00 -> up
	//
	// Default is identical to the current northPanoramaDeg = 180 deg.
	double east[3] = { 1.0, 0.0, 0.0 };
	double north[3] = { 0.0, 1.0, 0.0 };
	double up[3] = { 0.0, 0.0, 1.0 };
};
class PanoramaProcessor {
public:
    // Load all supported formats into a scene-linear floating-point image.
    // HDR/EXR values remain unclamped. LDR formats are decoded from sRGB to linear [0,1].
    static bool loadImageHDR(const std::string& filename, HDRImage& img);
    static bool loadImageLDR(const std::string& filename, HDRImage& img);
    static bool loadImageEXR(const std::string& filename, HDRImage& img);
    static bool loadImage(const std::string& filename, HDRImage& img);

	// 根据用户输入的 North / Up 自动产生正交右手坐标系。
	static bool makePanoramaBasisFromNorthUp(
		double nx, double ny, double nz,
		double ux, double uy, double uz,
		PanoramaBasis& basis);
	// world direction -> source panorama UV
	static bool directionToPanoramaUV(
		const double worldDir[3],
		const PanoramaBasis& basis,
		double& u,
		double& v);
	// source panorama UV -> world direction
	static void panoramaUVToWorldDirection(
		double u,
		double v,
		const PanoramaBasis& basis,
		double worldDir[3]);

    // Generate a perspective view while preserving HDR floating-point values.
    static HDRImage perspectiveFromPanorama(const HDRImage& pano,
        double cx, double cy, double cz,
        double yaw_deg, double pitch_deg, double roll_deg,
        double hfov_deg, double vfov_deg,
        int outW, int outH, int aa,
		const PanoramaBasis& basis,
        //double northPanoramaDeg = 180.0,
        bool flipVertical = false,
        bool localCamera = true);

    // Display-only conversion: tone map scene-linear HDR to 8-bit sRGB.
    // This never modifies the source HDR image.
    static Image toneMapForDisplay(const HDRImage& src,
        float exposure = 1.0f, float gamma = 2.2f);

    std::vector<QPointF> computeCornerUVs(
        double cx, double cy, double cz,
        double yaw_deg, double pitch_deg, double roll_deg,
        double hfov_deg, double vfov_deg,
        int outW, int outH,
        //double northPanoramaDeg = 180.0,
		const PanoramaBasis& basis,
        bool flipVertical = false,
        bool localCamera = true);

    // Helper: ray intersection with unit sphere.
    //static bool raySphereIntersection(const double origin[3], const double dir[3],
    //    double& hit_u, double& hit_v);
	static bool raySphereIntersection(
		const double origin[3],
		const double dir[3],
		const PanoramaBasis& basis,
		double& hit_u,
		double& hit_v);

	static void cameraToPanoramaXYZ(
        double cameraX, double cameraY, double cameraZ,
        double& panoX, double& panoY, double& panoZ);

	static bool worldDirectionToPanoramaUV(
		const QVector3D& worldDir,
		const PanoramaBasis& basis,
		QPointF& uv);

    //static double applyNorthPanoramaOffset(double worldU, double northPanoramaDeg);
};

#endif // PANORAMA_PROCESSOR_H
