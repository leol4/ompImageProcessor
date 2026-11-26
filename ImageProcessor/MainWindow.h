#pragma once

#include <QtWidgets/QMainWindow>


class ImagePreview : public QWidget
{
public:
    explicit ImagePreview(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

class QPushButton;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void openImage();
    void saveCopy();

    ImagePreview* preview_;
    QPushButton* saveButton;
    QString sourcePath_;
};
