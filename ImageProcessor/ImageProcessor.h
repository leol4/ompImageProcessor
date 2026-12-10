#pragma once
#include <QtGui/QImage>
#include <array>
#include <cstdint>
#include <vector>

class ImageProcessor
{
public:
	static QImage adjustBrightnessRows(const QImage& source, int offset);

	static QImage adjustBrightnessParallel(const QImage& source, int offset, int threads);

	static QImage inGrayShades(const QImage& source);

	static QImage inGrayShadesParallel(const QImage& source, int threads);

	static QImage blurImage(const QImage& source, int radius);

	static QImage blurImageParallel(const QImage& source, int radius, int threads);

	static QImage blurImageRows(const QImage& source, int radius);

	static QImage blurImageRowsParallel(const QImage& source, int radius, int threads);

	static QImage convolutionFilter(const QImage& sourse, const std::vector<int>& kernel, int kernelSize, int divisor);

	static QImage convolutionFilterParallel(const QImage& sourse, const std::vector<int>& kernel, int kernelSize, int divisor, int threads);

	static std::array<std::uint32_t, 256> calculateHistogramm(const QImage& source);

	static std::array<std::uint32_t, 256> calculateHistogrammParallel(const QImage& source, int threads);
};
