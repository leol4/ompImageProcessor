#include "ImageProcessor.h"
#include <QtGui/QColor>
#include <omp.h>
#include <vector>
#include <algorithm>
#include <cstdint>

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

QImage ImageProcessor::blurImage(const QImage& source, int radius) {
	if (radius <= 0) return source;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.bits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	std::vector<QRgb> buffer(width * height);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int rSum = 0, gSum = 0, bSum = 0, aSum = 0, 
				count = (1 + radius * 2) * (1 + radius * 2);
			for (int dy = -radius; dy <= radius; dy++) {
				int ny = y + dy;
				if (ny < 0) ny = 0;
				if (ny >= height) ny = height - 1;
				auto* row = reinterpret_cast<QRgb*>(data + qsizetype(ny) * stride);
				for (int dx = -radius; dx <= radius; dx++) {
					int nx = x + dx;
					if (nx < 0) nx = 0;
					if (nx >= width) nx = width - 1;
					rSum += qRed(row[nx]);
					gSum += qGreen(row[nx]);
					bSum += qBlue(row[nx]);
					aSum += qAlpha(row[nx]);
				}
			}
			buffer[y * width + x] = qRgba(rSum / count, gSum / count, bSum / count, aSum / count);
		}
	}
	memcpy(data, buffer.data(), buffer.size() * sizeof(QRgb));
	return result;
}

QImage ImageProcessor::blurImageParallel(const QImage& source, int radius, int threads) {
	if (radius <= 0) return source;
	if (threads <= 0) threads = 1;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.constBits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	std::vector<QRgb> buffer(width * height);
#pragma omp parallel for schedule(static) num_threads(threads) shared(buffer)
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int rSum = 0, gSum = 0, bSum = 0, aSum = 0,
				count = (1 + radius * 2) * (1 + radius * 2);
			for (int dy = -radius; dy <= radius; dy++) {
				int ny = y + dy;
				if (ny < 0) ny = 0;
				if (ny >= height) ny = height - 1;
				auto* row = reinterpret_cast<const QRgb*>(data + qsizetype(ny) * stride);
				for (int dx = -radius; dx <= radius; dx++) {
					int nx = x + dx;
					if (nx < 0) nx = 0;
					if (nx >= width) nx = width - 1;
					rSum += qRed(row[nx]);
					gSum += qGreen(row[nx]);
					bSum += qBlue(row[nx]);
					aSum += qAlpha(row[nx]);
				}
			}
			buffer[y * width + x] = qRgba(rSum / count, gSum / count, bSum / count, aSum / count);
		}
	}
	auto imageData = result.bits();
	memcpy(imageData, buffer.data(), buffer.size() * sizeof(QRgb));
	return result;
}

struct CustomPixel
{
	int R = 0;
	int G = 0;
	int B = 0;
	int A = 0;
	CustomPixel() = default;
	CustomPixel(int r, int g, int b, int a) : R(r), G(g), B(b), A(a) {}
};

QImage ImageProcessor::blurImageRows(const QImage& source, int radius) {
	if (radius <= 0) return source;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.constBits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	const int count = (radius * 2 + 1) * (radius * 2 + 1);
	const int addition = count / 2;
	std::vector<CustomPixel> rows(width * height);
	std::vector<QRgb> buffer(width * height);
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<const QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int rSum = 0, gSum = 0, bSum = 0, aSum = 0;
			for (int dx = -radius; dx <= radius; dx++) {
				int nx = x + dx;
				if (nx < 0) nx = 0;
				if (nx >= width) nx = width - 1;
				rSum += qRed(row[nx]);
				gSum += qGreen(row[nx]);
				bSum += qBlue(row[nx]);
				aSum += qAlpha(row[nx]);
			}
			rows[y * width + x] = CustomPixel(rSum, gSum, bSum, aSum);
		}
	}
	auto* outputData = result.bits();

	std::vector<CustomPixel> rowSums(width);
	for (int dy = -radius - 1; dy < radius; dy++)
		for (int x = 0; x < width; x++) {
			int ny = dy;
			if (ny < 0) ny = 0;
			if (ny >= height) ny = height - 1;
			rowSums[x].R += rows[ny * width + x].R;
			rowSums[x].G += rows[ny * width + x].G;
			rowSums[x].B += rows[ny * width + x].B;
			rowSums[x].A += rows[ny * width + x].A;
		}

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int dy = y - radius - 1;
			if (dy < 0) dy = 0;
			rowSums[x].R -= rows[dy * width + x].R;
			rowSums[x].G -= rows[dy * width + x].G;
			rowSums[x].B -= rows[dy * width + x].B;
			rowSums[x].A -= rows[dy * width + x].A;
			dy = y + radius;
			if (dy >= height) dy = height - 1;
			rowSums[x].R += rows[dy * width + x].R;
			rowSums[x].G += rows[dy * width + x].G;
			rowSums[x].B += rows[dy * width + x].B;
			rowSums[x].A += rows[dy * width + x].A;
			buffer[y * width + x] = qRgba((rowSums[x].R + addition) / count, (rowSums[x].G + addition) / count,
				(rowSums[x].B + addition) / count, (rowSums[x].A + addition) / count);
		}
	}
	memcpy(outputData, buffer.data(), buffer.size() * sizeof(QRgb));
	return result;
}

QImage ImageProcessor::blurImageRowsParallel(const QImage& source, int radius, int threads) {
	if (radius <= 0) return source;
	QImage result = source.convertToFormat(QImage::Format_ARGB32);
	auto* data = result.constBits();
	const auto stride = result.bytesPerLine();
	const int width = result.width();
	const int height = result.height();
	const int count = (radius * 2 + 1) * (radius * 2 + 1);
	const int addition = count / 2;
	std::vector<CustomPixel> rows(width * height);
	std::vector<QRgb> buffer(width * height);
#pragma omp parallel for num_threads(threads) shared(rows)
	for (int y = 0; y < height; y++) {
		auto* row = reinterpret_cast<const QRgb*>(data + qsizetype(y) * stride);
		for (int x = 0; x < width; x++) {
			int rSum = 0, gSum = 0, bSum = 0, aSum = 0;
			for (int dx = -radius; dx <= radius; dx++) {
				int nx = x + dx;
				if (nx < 0) nx = 0;
				if (nx >= width) nx = width - 1;
				rSum += qRed(row[nx]);
				gSum += qGreen(row[nx]);
				bSum += qBlue(row[nx]);
				aSum += qAlpha(row[nx]);
			}
			rows[y * width + x] = CustomPixel(rSum, gSum, bSum, aSum);
		}
	}

	auto* outputData = result.bits();
	std::vector<CustomPixel> rowSums(width);
	for (int dy = -radius - 1; dy < radius; dy++)
		for (int x = 0; x < width; x++) {
			int ny = dy;
			if (ny < 0) ny = 0;
			if (ny >= height) ny = height - 1;
			rowSums[x].R += rows[ny * width + x].R;
			rowSums[x].G += rows[ny * width + x].G;
			rowSums[x].B += rows[ny * width + x].B;
			rowSums[x].A += rows[ny * width + x].A;
		}

#pragma omp parallel for num_threads(threads) shared(rows, buffer)
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int dy = y - radius - 1;
			if (dy < 0) dy = 0;
			rowSums[x].R -= rows[dy * width + x].R;
			rowSums[x].G -= rows[dy * width + x].G;
			rowSums[x].B -= rows[dy * width + x].B;
			rowSums[x].A -= rows[dy * width + x].A;
			dy = y + radius;
			if (dy >= height) dy = height - 1;
			rowSums[x].R += rows[dy * width + x].R;
			rowSums[x].G += rows[dy * width + x].G;
			rowSums[x].B += rows[dy * width + x].B;
			rowSums[x].A += rows[dy * width + x].A;
			buffer[y * width + x] = qRgba((rowSums[x].R + addition) / count, (rowSums[x].G + addition) / count,
				(rowSums[x].B + addition) / count, (rowSums[x].A + addition) / count);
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