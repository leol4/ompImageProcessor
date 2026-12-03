#include "ImageProcessor.h"
#include <QtGui/QColor>
#include <omp.h>
#include <vector>

QImage ImageProcessor::adjustBrightnessRows(const QImage& source, int offset){
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.bits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int r = qBound(0, qRed(row[x]) + offset, 255),
				g = qBound(0, qGreen(row[x]) + offset, 255),
				b = qBound(0, qBlue(row[x]) + offset, 255),
				a = qAlpha(row[x]);
			row[x] = qRgba(r, g, b, a);
		}
	}
	return result;
}

QImage ImageProcessor::adjustBrightnessParallel(const QImage& source, int offset, int threads = 1) {
	if (threads <= 0) threads = 1;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.bits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
#pragma omp parallel for schedule(static) num_threads(threads)
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int r = qBound(0, qRed(row[x]) + offset, 255),
				g = qBound(0, qGreen(row[x]) + offset, 255),
				b = qBound(0, qBlue(row[x]) + offset, 255),
				a = qAlpha(row[x]);
			row[x] = qRgba(r, g, b, a);
		}
	}
	return result;
}

QImage ImageProcessor::inGrayShades(const QImage& source) {
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.bits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int r = qRed(row[x]),
				g = qGreen(row[x]),
				b = qBlue(row[x]),
				a = qAlpha(row[x]);
			int gray = (299 * r + 587 * g + 114 * b + 500) / 1000;
			row[x] = qRgba(gray, gray, gray, a);
		}
	}
	return result;
}

QImage ImageProcessor::inGrayShadesParallel(const QImage& source, int threads = 1) {
	if (threads <= 0) threads = 1;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.bits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
#pragma omp parallel for schedule(static) num_threads(threads)
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int r = qRed(row[x]),
				g = qGreen(row[x]),
				b = qBlue(row[x]),
				a = qAlpha(row[x]);
			int gray = (299 * r + 587 * g + 114 * b + 500) / 1000;
			row[x] = qRgba(gray, gray, gray, a);
		}
	}
	return result;
}

std::array<std::uint32_t, 256> ImageProcessor::calculateHistogramm(const QImage& source) {
	QImage image = source.convertToFormat(QImage::Format_ARGB32);
	std::array<std::uint32_t, 256> histogram = {};
	auto* data = image.constBits();
	const auto stride = image.bytesPerLine();
	const int width = image.width();
	const int height = image.height();
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<const QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int r = qRed(row[x]),
				g = qGreen(row[x]),
				b = qBlue(row[x]);
			int gray = (299 * r + 587 * g + 114 * b + 500) / 1000;
			histogram[gray]++;
		}
	}
	return histogram;
}

std::array<std::uint32_t, 256> ImageProcessor::calculateHistogrammParallel(const QImage& source, int threads) {
	if (threads <= 0) threads = 1;
	QImage image = source.convertToFormat(QImage::Format_ARGB32);
	std::array<std::uint32_t, 256> histogram = {};
	auto* data = image.constBits();
	const auto stride = image.bytesPerLine();
	const int width = image.width();
	const int height = image.height();
#pragma omp parallel num_threads(threads) shared(histogram)
	{
		uint32_t local_histogram[256] = {};
#pragma	omp for schedule(static)
		for (int y = 0; y < height; y++) {
			auto* row = reinterpret_cast<const QRgb*>(data + qsizetype(y) * stride);
			for (int x = 0; x < width; x++) {
				int r = qRed(row[x]),
					g = qGreen(row[x]),
					b = qBlue(row[x]);
				int gray = (299 * r + 587 * g + 114 * b + 500) / 1000;
				local_histogram[gray]++;
			}
		}
		for (int i = 0; i < 256; i++) {
#pragma omp atomic
			histogram[i] += local_histogram[i];
		}
	}
	return histogram;
}