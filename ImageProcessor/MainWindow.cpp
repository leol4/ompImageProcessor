#include "MainWindow.h"

#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <QtGui/QImageReader>
#include <QtGui/QImageWriter>
#include <QtGui/QKeySequence>
#include <QtGui/QPainter>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QVBoxLayout>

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

	auto* openButton = new QPushButton(tr("Открыть PNG"), central);
	connect(openButton, &QPushButton::clicked, this, &MainWindow::openImage);

	saveButton = new QPushButton(tr("Сохранить копию"), central);
	connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveCopy);
	saveButton->setEnabled(false);

	buttons->addWidget(openButton);
	buttons->addWidget(saveButton);
	buttons->addStretch();
    layout->addLayout(buttons);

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

	preview->setImage(image);
}

void MainWindow::saveCopy()
{
	QImage image = preview->getImage();

	if (image.isNull()) return;

	QFileInfo info(sourcePath);

	QString startPath = info.absoluteDir().filePath(info.completeBaseName() + "_copy." + info.suffix());

	QString newPath = QFileDialog::getSaveFileName(this, tr("Сохранить копию"), startPath);

	if (newPath.isEmpty()) return;

	image.save(newPath, "png");
}