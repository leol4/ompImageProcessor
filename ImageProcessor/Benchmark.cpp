#include "Benchmark.h"
#include "ImageProcessor.h"
#include <omp.h>

double Benchmark::measureBrightness(const QImage& source, int offset, bool parallel, int repeats, int threads) {
	if (source.isNull()) return 0.0;
	double totalTime = 0.0;
	if(parallel)
		ImageProcessor::adjustBrightnessParallel(source, offset, threads);
	else
		ImageProcessor::adjustBrightnessRows(source, offset);

	for(int i = 0; i < repeats; i++) {
		double startTime = omp_get_wtime();
		if(parallel)
			ImageProcessor::adjustBrightnessParallel(source, offset, threads);
		else
			ImageProcessor::adjustBrightnessRows(source, offset);
		double endTime = omp_get_wtime();
		totalTime += (endTime - startTime);
	}
	return totalTime * 1000 / repeats;
}
