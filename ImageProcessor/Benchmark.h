#pragma once
#include <QtGui/QImage>

class Benchmark {
public:
	static double measureBrightness(const QImage& source, int offset = 50, bool parallel = false, int repeats = 10, int threads = 4);
};