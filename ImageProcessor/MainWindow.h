#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QDialog>
#include <QtWidgets/QWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtCore/QFile>
#include <array>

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

class ConvolutionDialog : public QDialog
{
public:
    explicit ConvolutionDialog(QWidget* parent = nullptr);

	int getWidth() const { return width; }
	int getDivisor() const { return divisorInput->value(); }
    const std::vector<int> getKernel() const;
private:
    void updateActiveCells();

	int width, height;
    QComboBox* widthSelector;
    QComboBox* heightSelector;
    QSpinBox* divisorInput;
    std::array<QSpinBox*, 81> cells = {};
};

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
	void convolutionFilter();

	void test();

    void ApplyChanges();

    ImagePreview* preview;
    HistogramWidget* histogramWidget;
	ConvolutionDialog* convolutionDialog = nullptr;

    QPushButton * saveButton, 
                * benchmarkButton,
                * inGrayShades,
                * blurButton,
                * convolutionButton;
    QString sourcePath;
    QSlider * brightnessSlider,
            * threadsSlider;
    QLabel * brightnessValue,
           * threadsValue;
    QImage original;
	ProjectSettings settings;
};