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
    painter.drawText(rect(), Qt::AlignCenter, tr("Откройте PNG"));
}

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

	saveButton->setEnabled(false);

	buttons->addWidget(openButton);
	buttons->addWidget(saveButton);
	buttons->addStretch();
    layout->addLayout(buttons);

    preview_ = new ImagePreview(central);
	layout->addWidget(preview_, 1);

    setCentralWidget(central);

}

void MainWindow::openImage()
{
	QMessageBox::information(this, tr("Открыть PNG"), tr("Кнопка была нажата"));
}