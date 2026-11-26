#include "ImageProcessor.h"
#include <QtGui/QColor>
#include <omp.h>

QImage ImageProcessor::adjustBrightness(const QImage& source, int offset)
{
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	for (int y = 0; y < result.height(); y++) {
		for (int x = 0; x < result.width(); x++) {
			QColor color = result.pixelColor(x, y);
			color.setRed(qBound(0, color.red() + offset, 255));
			color.setGreen(qBound(0, color.green() + offset, 255));
			color.setBlue(qBound(0, color.blue() + offset, 255));
			result.setPixelColor(x, y, color);
		}
	}
	return result;
}

QImage ImageProcessor::adjustBrightnessRows(const QImage& source, int offset)
{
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

QImage ImageProcessor::adjustBrightnessParallel(const QImage& source, int offset, int threads = 4) {
	if (threads <= 0) threads = 4;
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

bool ImageProcessor::isEqual(const QImage& source)
{
	if (source.isNull()) return false;
	
	int offsets[] = { 0, 50, -50, 255, -255 };
	QImage ideal, test;

	for (int i = 0; i < 5; i++) {
		ideal = adjustBrightness(source, offsets[i]);
		test = adjustBrightnessRows(source, offsets[i]);
		if (ideal != test) return false;
		test = adjustBrightnessParallel(source, offsets[i]);
		if (ideal != test) return false;
	}

	return true;
}