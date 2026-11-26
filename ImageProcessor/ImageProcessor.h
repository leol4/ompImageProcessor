#pragma once
#include <QtGui/QImage>

class ImageProcessor
{
public:
	static QImage adjustBrightnessRows(const QImage& source, int offset);

	static QImage adjustBrightnessParallel(const QImage& source, int offset, int threads);

	static QImage inGrayShades(const QImage& source);

	static QImage inGrayShadesParallel(const QImage& source, int threads);
};
