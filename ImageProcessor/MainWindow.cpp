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
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QTextStream>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <omp.h>

#include <utility>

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

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("Редактор фото");
    resize(1920, 1080);
    setMinimumSize(640, 360);

    auto* central = new QWidget(this);
	auto* layout = new QVBoxLayout(central);
	auto* buttons = new QHBoxLayout();
	auto* brightnessRow = new QHBoxLayout();

	auto* openButton = new QPushButton(tr("Открыть PNG"), central);
	connect(openButton, &QPushButton::clicked, this, &MainWindow::openImage);

	benchmarkButton = new QPushButton(tr("Бенчмарк"), central);
	connect(benchmarkButton, &QPushButton::clicked, this, &MainWindow::startBenchmark);
	benchmarkButton->setEnabled(false);

	saveButton = new QPushButton(tr("Сохранить копию"), central);
	connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveCopy);
	saveButton->setEnabled(false);

	inGrayShades = new QPushButton(tr("Преобразовать в чернобелое фото"), central);
	connect(inGrayShades, &QPushButton::clicked, this, &MainWindow::toGraySpectrum);
	inGrayShades->setEnabled(false);

	buttons->addWidget(openButton);
	buttons->addWidget(benchmarkButton);
	buttons->addWidget(inGrayShades);
	buttons->addWidget(saveButton);
	buttons->addStretch();
    layout->addLayout(buttons);

	brightnessSlider = new QSlider(Qt::Horizontal, central);
	brightnessSlider->setRange(-255, 255);
	brightnessSlider->setValue(0);
	brightnessSlider->setSingleStep(1);
	brightnessSlider->setEnabled(false);

	brightnessValue = new QLabel("0", central);
	connect(brightnessSlider, &QSlider::valueChanged, this, &MainWindow::onBrightnessChanged);

	brightnessRow->addWidget(new QLabel(tr("Яркость:"), central));
	brightnessRow->addWidget(brightnessSlider);
	brightnessRow->addWidget(brightnessValue);
	layout->addLayout(brightnessRow);

    preview = new ImagePreview(central);
	layout->addWidget(preview, 1);

    setCentralWidget(central);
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

	brightnessSlider->setEnabled(true);
	brightnessSlider->setValue(0);
	brightnessValue->setText("0");

	benchmarkButton->setEnabled(true);

	inGrayShades->setEnabled(true);

	preview->setImage(image);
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
	if (original.isNull()) return;
	QImage image = ImageProcessor::adjustBrightnessParallel(original, value, omp_get_num_threads() - 2);
	preview->setImage(image);
}

void MainWindow::startBenchmark()
{
	if (original.isNull()) return;

	double threads[] = { 1, 4, 8, 12, 14, 16 };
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
	preview->setImage(ImageProcessor::inGrayShadesParallel(original, omp_get_num_threads() - 2));
}