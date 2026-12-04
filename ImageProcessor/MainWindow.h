#pragma once

#include <QtWidgets/QMainWindow>
#include <QtGui/QImage>

class QSlider;
class QLabel;

class HistogramWidget : public QWidget
{
public:
    explicit HistogramWidget(QWidget* parent = nullptr);

    void setHistogram(const std::array<std::uint32_t, 256>& histogram);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::array<std::uint32_t, 256> histogram = {};
};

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

struct ProjectSettings
{
	bool blurEnabled = false;
    int blurRadius = 5;
    bool grayEnabled = false;
    int brightnessOffset = 0;
    int threads = 1;
};

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void openImage();
    void saveCopy();
    void onBrightnessChanged(int value);
    void onThreadsChanged(int value);
	void startBenchmark();
    void toGraySpectrum();
	void blurImage();

	void test();

    void ApplyChanges();

    ImagePreview* preview;
    HistogramWidget* histogramWidget;

    QPushButton * saveButton, 
                * benchmarkButton,
                * inGrayShades,
                * blurButton;
    QString sourcePath;
    QSlider * brightnessSlider,
            * threadsSlider;
    QLabel * brightnessValue,
           * threadsValue;
    QImage original;
	ProjectSettings settings;
};