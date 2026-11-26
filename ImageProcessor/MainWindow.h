#pragma once

#include <QtWidgets/QMainWindow>
#include <QtGui/QImage>

class QSlider;
class QLabel;

class ImagePreview : public QWidget
{
public:
    explicit ImagePreview(QWidget* parent = nullptr);

    void setImage(const QImage& image);

    const QImage& getImage() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
	QImage image;
};

class QPushButton;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void openImage();
    void saveCopy();
    void onBrightnessChanged(int value);

    ImagePreview* preview;
    QPushButton* saveButton;
    QString sourcePath;
    QSlider* brightnessSlider;
    QLabel* brightnessValue;
    QImage original;
};
