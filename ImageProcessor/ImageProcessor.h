#pragma once
#include <QtGui/QImage>

class ImageProcessor
{
public:
	static QImage adjustBrightness(const QImage& source, int offset);

	static QImage adjustBrightnessRows(const QImage& source, int offset);

	static QImage adjustBrightnessParallel(const QImage& source, int offset, int threads);

	static bool isEqual(const QImage& source);
};
