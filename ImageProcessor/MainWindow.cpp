#include "MainWindow.h"
#include "ImageProcessor.h"
#include "Benchmark.h"

#include <QtGui/QImageReader>
#include <QtGui/QImageWriter>
#include <QtGui/QKeySequence>
#include <QtGui/QPainter>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QInputDialog>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QTextStream>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <omp.h>
#include <algorithm>
#include <utility>
#include <vector>
#include <numeric>

void MainWindow::test() {
	double start, end, sum1 = 0., sum2 = 0.;
	std::vector<int> kernel ={
		1, 1, 1, 
		0, 0, 0, 
		-1, -1, -1 
	};
	QImage image = ImageProcessor::convolutionFilter(original, kernel, 3, 1);
	QImage image2 = ImageProcessor::convolutionFilterParallel(original, kernel, 3, 1, 4);
	QMessageBox::information(this, tr("Test"), tr("Images are equal: %1").arg(image == image2));
}
	

HistogramWidget::HistogramWidget(QWidget* parent) : QWidget(parent)
{
	setMinimumHeight(150);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void HistogramWidget::setHistogram(const std::array<std::uint32_t, 256>& histogram)
{
	this->histogram = histogram;
	update();
}

void HistogramWidget::paintEvent(QPaintEvent* event){
	QPainter painter(this);
	painter.fillRect(rect(), palette().brush(QPalette::Base)); 
	
	std::uint32_t maxValue = *std::max_element(histogram.begin(), histogram.end());

	if (maxValue == 0) {
		painter.drawText(rect(), Qt::AlignCenter, tr("Гистограмма пуста"));
		return;
	}

	QRect available = rect().adjusted(12, 12, -12, -12);
	int barWidth = available.width() / 256;
	for (int i = 0; i < 256; i++) {
		int barHeight = static_cast<int>(static_cast<double>(histogram[i] * available.height()) / static_cast<double>(maxValue) + 0.49);
		QRect barRect(available.x() + i * barWidth, available.y() + (available.height() - barHeight), barWidth, barHeight);
		painter.fillRect(barRect, Qt::gray);
	}
}

ImagePreview::ImagePreview(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(240, 180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ImagePreview::paintEvent(QPaintEvent* event){
    QPainter painter(this);

    painter.fillRect(rect(), palette().brush(QPalette::Base));
	if (image.isNull()) {
		painter.drawText(rect(), Qt::AlignCenter, tr("Откройте PNG"));
		return;
	}

	QRect available = rect().adjusted(12, 12, -12, -12);
	QSize imgSize = image.size().scaled(available.size(), Qt::KeepAspectRatio);
	QRect target(QPoint(available.x() + (available.width() - imgSize.width())/2, 
		available.y() + (available.height() - imgSize.height())/2), imgSize);

	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	painter.drawImage(target, image);
}

void ImagePreview::setImage(const QImage& image)
{
	this->image = image;
	update();
}

const QImage& ImagePreview::getImage() const { return image; }

ConvolutionDialog::ConvolutionDialog(QWidget* parent) : QDialog(parent)
{
	setWindowTitle(tr("Фильтр свертки"));
	setModal(true);
	setMinimumSize(400, 300);
	auto* layout = new QVBoxLayout(this);
	auto* gridLayout = new QGridLayout();
	gridLayout->setSpacing(4);

	widthSelector = new QComboBox(this);
	widthSelector->addItems({"1", "3", "5", "7", "9"});
	widthSelector->setCurrentIndex(1);
	width = 3;
	connect(widthSelector, &QComboBox::currentTextChanged, this, &ConvolutionDialog::updateActiveCells);
	heightSelector = new QComboBox(this);
	heightSelector->addItems({ "1", "3", "5", "7", "9"});
	heightSelector->setCurrentIndex(1);
	height = 3;
	connect(heightSelector, &QComboBox::currentTextChanged, this, &ConvolutionDialog::updateActiveCells);

	for (int i = 0; i < 81; i++) {
		cells[i] = new QSpinBox(this);
		cells[i]->setRange(-1000, 1000);
		cells[i]->setValue(0);
		cells[i]->setEnabled(false);
		gridLayout->addWidget(cells[i], i / 9, i % 9);
	}
	cells[4 * 9 + 4]->setValue(1);
	layout->addWidget(new QLabel(tr("Ширина:"), this));
	layout->addWidget(widthSelector);
	layout->addWidget(new QLabel(tr("Высота:"), this));
	layout->addWidget(heightSelector);
	layout->addLayout(gridLayout);

	divisorInput = new QSpinBox(this);
	divisorInput->setRange(1, 100000);
	divisorInput->setValue(1);

	auto* divisorRow = new QHBoxLayout();
	divisorRow->addWidget(new QLabel(tr("Делитель:"), this));
	divisorRow->addWidget(divisorInput);
	layout->addLayout(divisorRow);

	auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	layout->addWidget(buttonBox);

	updateActiveCells();
}

void ConvolutionDialog::updateActiveCells()
{
	for(int i = 0; i < 81; i++) {
		cells[i]->setEnabled(false);
	}

	width = widthSelector->currentText().toInt();
	height = heightSelector->currentText().toInt();
	int halfW = width / 2, halfH = height / 2;

	for(int posy = 4 - halfH; posy <= 4 + halfH; posy++) {
		for(int posx = 4 - halfW; posx <= 4 + halfW; posx++) {
			cells[posy * 9 + posx]->setEnabled(true);
		}
	}
}

const std::vector<int> ConvolutionDialog::getKernel() const
{
	std::vector<int> kernel(width * height);
	int halfW = width / 2, halfH = height / 2;
	for(int posy = 4 - halfH; posy <= 4 + halfH; posy++) {
		for(int posx = 4 - halfW; posx <= 4 + halfW; posx++) {
			kernel[(posy - (4 - halfH)) * width + (posx - (4 - halfW))] = cells[posy * 9 + posx]->value();
		}
	}
	return kernel;
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("Редактор фото");
    resize(1920, 1080);
    setMinimumSize(640, 360);

    auto* central = new QWidget(this);
	auto* layout = new QVBoxLayout(central);
	auto* buttons = new QHBoxLayout();
	auto* slidersRow = new QHBoxLayout();

	auto* openButton = new QPushButton(tr("Открыть PNG"), central);
	connect(openButton, &QPushButton::clicked, this, &MainWindow::openImage);

	benchmarkButton = new QPushButton(tr("Бенчмарк"), central);
	connect(benchmarkButton, &QPushButton::clicked, this, &MainWindow::startBenchmark);
	benchmarkButton->setEnabled(false);

	saveButton = new QPushButton(tr("Сохранить копию"), central);
	connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveCopy);
	saveButton->setEnabled(false);

	inGrayShades = new QPushButton(tr("Режим Ч/Б"), central);
	connect(inGrayShades, &QPushButton::clicked, this, &MainWindow::toGraySpectrum);
	inGrayShades->setEnabled(false);
	inGrayShades->setCheckable(true);

	blurButton = new QPushButton(tr("Размытие"), central);
	connect(blurButton, &QPushButton::clicked, this, &MainWindow::blurImage);
	blurButton->setEnabled(false);
	blurButton->setCheckable(true);

	convolutionButton = new QPushButton(tr("Фильтр"), central);
	connect(convolutionButton, &QPushButton::clicked, this, &MainWindow::convolutionFilter);
	convolutionButton->setEnabled(false);
		
	auto* testButton = new QPushButton(tr("Тест"), central);
	connect(testButton, &QPushButton::clicked, this, &MainWindow::test);

	buttons->addWidget(openButton);
	buttons->addWidget(benchmarkButton);
	buttons->addWidget(inGrayShades);
	buttons->addWidget(saveButton);
	buttons->addWidget(blurButton);
	buttons->addWidget(convolutionButton);
	buttons->addWidget(testButton);
	buttons->addStretch();
    layout->addLayout(buttons);

	brightnessSlider = new QSlider(Qt::Horizontal, central);
	brightnessSlider->setRange(-255, 255);
	brightnessSlider->setValue(0);
	brightnessSlider->setSingleStep(1);
	brightnessSlider->setEnabled(false);

	brightnessValue = new QLabel("0", central);
	connect(brightnessSlider, &QSlider::valueChanged, this, &MainWindow::onBrightnessChanged);

	threadsSlider = new QSlider(Qt::Horizontal, central);
	threadsSlider->setRange(1, std::max(1, omp_get_max_threads() - 1));
	threadsSlider->setValue(1);
	threadsSlider->setSingleStep(1);

	threadsValue = new QLabel("1", central);
	connect(threadsSlider, &QSlider::valueChanged, this, &MainWindow::onThreadsChanged);

	slidersRow->addWidget(new QLabel(tr("Яркость:"), central));
	slidersRow->addWidget(brightnessSlider);
	slidersRow->addWidget(brightnessValue);
	slidersRow->addSpacing(24);
	slidersRow->addWidget(new QLabel(tr("Потоки:"), central));
	slidersRow->addWidget(threadsSlider);
	slidersRow->addWidget(threadsValue);
	layout->addLayout(slidersRow);

    preview = new ImagePreview(central);
	layout->addWidget(preview, 1);
    setCentralWidget(central);

	histogramWidget = new HistogramWidget(central);
	layout->addWidget(histogramWidget);

	settings.grayEnabled = false;
	settings.brightnessOffset = 0;
	settings.threads = 1;
}

void MainWindow::openImage()
{
	QString newPath = QFileDialog::getOpenFileName(this, tr("Открыть изображение"), QString(), tr("*.png"));

	if(newPath.isEmpty()) return;

	QImageReader reader(newPath, "png");

	QImage image = reader.read();

	if (image.isNull()) {
		QMessageBox::warning(this, tr("Ошибка при открытии файла"), reader.errorString());
		return;
	}

	saveButton->setEnabled(true);

	sourcePath = std::move(newPath);

	original = image;

	if (!brightnessSlider->isEnabled()) {
		brightnessSlider->setEnabled(true);
		benchmarkButton->setEnabled(true);
		inGrayShades->setEnabled(true);
		blurButton->setEnabled(true);
		convolutionButton->setEnabled(true);
	}

	{
		const QSignalBlocker brightnessBlocker(brightnessSlider);
		const QSignalBlocker grayBlocker(inGrayShades);
		const QSignalBlocker blurBlocker(blurButton);

		brightnessSlider->setValue(0);
		brightnessValue->setText("0");
		inGrayShades->setChecked(false);
		blurButton->setChecked(false);
	}

	settings.brightnessOffset = 0;
	settings.grayEnabled = false;
	settings.blurEnabled = false;

	preview->setImage(image);
	if(settings.threads != 1)
		histogramWidget->setHistogram(ImageProcessor::calculateHistogrammParallel(image, settings.threads));
	else 
		histogramWidget->setHistogram(ImageProcessor::calculateHistogramm(image));
}

void MainWindow::saveCopy()
{
	QImage image = preview->getImage();

	if (image.isNull()) return;

	QFileInfo info(sourcePath);

	QString startPath = info.absoluteDir().filePath(info.completeBaseName() + "_copy." + info.suffix());

	QString newPath = QFileDialog::getSaveFileName(this, tr("Сохранить копию"), startPath);

	if (newPath.isEmpty() || QFileInfo(newPath).canonicalFilePath() == QFileInfo(sourcePath).canonicalFilePath())
		return;

	if (!image.save(newPath, "png")) {
		QMessageBox::warning(this, tr("Ошибка при сохранении файла"), tr("Не удалось сохранить файл %1").arg(newPath));
	};
}

void MainWindow::onBrightnessChanged(int value)
{
	brightnessValue->setText(QString::number(value));
	settings.brightnessOffset = value;
	ApplyChanges();
}

void MainWindow::onThreadsChanged(int value)
{
	threadsValue->setText(QString::number(value));
	settings.threads = value;
}

void MainWindow::startBenchmark()
{
	if (original.isNull()) return;

	int threads[] = { 1, 4, 8, 12, 14, 16 };
	int repeats = 16, offset = 50;
	double times[] = {
		Benchmark::measureBrightness(original, offset, false, repeats),
		Benchmark::measureBrightness(original, offset, true, repeats, threads[1]),
		Benchmark::measureBrightness(original, offset, true, repeats, threads[2]),
		Benchmark::measureBrightness(original, offset, true, repeats, threads[3]),
		Benchmark::measureBrightness(original, offset, true, repeats, threads[4]),
		Benchmark::measureBrightness(original, offset, true, repeats, threads[5])
	};
	int timesCount = sizeof(times) / sizeof(times[0]);
	QFile log("benchmark.log");

#ifdef _DEBUG
	QString config = "Debug";
#else
	QString config = "Release";
#endif

#ifdef _WIN64
	QString arch = "x64";
#else
	QString arch = "x86";
#endif

	if (log.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
		QTextStream out(&log);
		out << "Build: " << config << ", Architecture: " << arch << "\n"
			<< "Benchmark results for image size " << original.width() << "x" << original.height() << "\n"
			<< "Repeats: " << repeats << ", offset: " << offset << Qt::endl;
		for (int i = 0; i < timesCount; i++) {
			out << "Threads: " << threads[i] << ", Time: " << times[i] << " ms\n";
		}
	}

	QMessageBox::information(this, tr("Бенчмарк завершен"), tr("Файл успешно сохранён по пути:\n") + QFileInfo(log).absoluteFilePath());
}

void MainWindow::toGraySpectrum() {
	settings.grayEnabled = inGrayShades->isChecked();
	ApplyChanges();
}

void MainWindow::blurImage() {
	settings.blurEnabled = blurButton->isChecked();
	if (settings.blurEnabled) {
		bool accepted = false;

		int radius = QInputDialog::getInt(this, tr("Размытие"), tr("Радиус:"), settings.blurRadius, 1, 31, 1, &accepted);
		if(accepted) {
			settings.blurRadius = radius;
		} else {
			blurButton->setChecked(false);
			settings.blurEnabled = false;
			return;
		}
	}
	ApplyChanges();	
}

void MainWindow::convolutionFilter() {
	if (original.isNull()) return;
	if (!convolutionDialog) {
		convolutionDialog = new ConvolutionDialog(this);
	}
	
	const int result = convolutionDialog->exec();

	if (result != QDialog::Accepted) return;

	const std::vector<int> kernel = convolutionDialog->getKernel();
	const int width = convolutionDialog->getWidth();
	const int divisor = convolutionDialog->getDivisor();

	QImage image;
	if(settings.threads == 1) image = ImageProcessor::convolutionFilter(original, kernel, width, divisor);
	else image = ImageProcessor::convolutionFilterParallel(original, kernel, width, divisor, settings.threads);
	preview->setImage(image);
}

void MainWindow::ApplyChanges() {
	if (original.isNull()) return;
	QImage image = original;

	if (settings.threads != 1) {
		if (settings.blurEnabled) {
			image = ImageProcessor::blurImageRowsParallel(image, settings.blurRadius, settings.threads);
		}
		if (settings.brightnessOffset != 0) {
			image = ImageProcessor::adjustBrightnessParallel(image, settings.brightnessOffset, settings.threads);
		}
		if (settings.grayEnabled) {
			image = ImageProcessor::inGrayShadesParallel(image, settings.threads);
		}
		histogramWidget->setHistogram(ImageProcessor::calculateHistogrammParallel(image, settings.threads));
	} 
	else {
		if(settings.blurEnabled) {
			image = ImageProcessor::blurImageRows(image, settings.blurRadius);
		}
		if (settings.brightnessOffset != 0) {
			image = ImageProcessor::adjustBrightnessRows(image, settings.brightnessOffset);
		}
		if (settings.grayEnabled) {
			image = ImageProcessor::inGrayShades(image);
		}
		histogramWidget->setHistogram(ImageProcessor::calculateHistogramm(image));
	}
	preview->setImage(image);
}