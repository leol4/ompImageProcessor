#pragma once

#include <QtWidgets/QMainWindow>
#include <QtGui/QImage>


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

    ImagePreview* preview;
    QPushButton* saveButton;
    QString sourcePath;
};
