#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QImage>
#include <QPixmap>
#include <QMessageBox>
#include <opencv2/opencv.hpp>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->checkBox_threshold, &QCheckBox::toggled, this, [=](bool checked){
        ui->groupBox_threshold->setVisible(checked);
    });

    connect(ui->checkBox_piecewise, &QCheckBox::toggled, this, [=](bool checked){
        ui->groupBox_piecewise->setVisible(checked);
    });

    connect(ui->checkBox_unsharp, &QCheckBox::toggled, this, [=](bool checked){
        ui->groupBox_Unsharp_Masking->setVisible(checked);
    });

    ui->groupBox_threshold->setVisible(false);
    ui->groupBox_piecewise->setVisible(false);
    ui->groupBox_Unsharp_Masking->setVisible(false);

    connect(ui->loadImage, &QPushButton::clicked, this, &MainWindow::on_pushButton_clicked);
    connect(ui->processImage, &QPushButton::clicked, this, &MainWindow::on_processImage_clicked);
    connect(ui->thresholdvalue, &QSlider::valueChanged, this, &MainWindow::updateThresholdPreview);
    connect(ui->slider_unsharp, &QSlider::valueChanged, this, [=](int value){
        float strength = value / 100.0f;  // Convert from 0–300 to 0.0–3.0
        ui->label_unsharp->setText(QString("Strength: %1").arg(strength, 0, 'f', 2));
        updateUnsharpPreview();  // Live update, optional
    });
    connect(ui->thresholdvalue, &QSlider::valueChanged, this, [=](int value){
        ui->thresholdValueLabel->setText(QString("Threshold: %1").arg(value));
        if (ui->filterCombo->currentText() == "Threshold")
            on_processImage_clicked();  // Real-time update
    });

    connect(ui->Slider_r1, &QSlider::valueChanged, this, [=](int value){
        ui->label_r1->setText(QString("r1: %1").arg(value));
    });
    connect(ui->Slider_r2, &QSlider::valueChanged, this, [=](int value){
        ui->label_r2->setText(QString("r2: %1").arg(value));
    });
    connect(ui->Slider_s1, &QSlider::valueChanged, this, [=](int value){
        ui->label_s1->setText(QString("s1: %1").arg(value));
    });
    connect(ui->Slider_s2, &QSlider::valueChanged, this, [=](int value){
        ui->label_s2->setText(QString("s2: %1").arg(value));
    });

    connect(ui->Slider_r1, &QSlider::valueChanged, this, &MainWindow::updatePiecewisePreview);
    connect(ui->Slider_r2, &QSlider::valueChanged, this, &MainWindow::updatePiecewisePreview);
    connect(ui->Slider_s1, &QSlider::valueChanged, this, &MainWindow::updatePiecewisePreview);
    connect(ui->Slider_s2, &QSlider::valueChanged, this, &MainWindow::updatePiecewisePreview);

    connect(ui->thresholdvalue, &QSlider::valueChanged, this, &MainWindow::updateUnsharpPreview);
    connect(ui->thresholdvalue, &QSlider::valueChanged, this, &MainWindow::updateNormalizationPreview);

    connect(ui->button_reset, &QPushButton::clicked, this, &MainWindow::on_button_reset_clicked);
    connect(ui->button_undo, &QPushButton::clicked, this, &MainWindow::on_button_undo_clicked);

    ui->checkBox_normalize->setChecked(false);
    ui->checkBox_clahe->setChecked(false);
    ui->checkBox_piecewise->setChecked(false);
    ui->checkBox_unsharp->setChecked(false);
    ui->checkBox_threshold->setChecked(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_pushButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open Image"), QDir::homePath(), tr("Image Files (*.png *.jpg *.bmp *.gif *.jpeg)"));

    if (!fileName.isEmpty()) {
        originalImage = cv::imread(fileName.toStdString(), cv::IMREAD_COLOR);
        if (originalImage.empty()) {
            QMessageBox::warning(this, tr("Load Image"), tr("Failed to load image."));
            return;
        }

        // Convert to QImage for display
        cv::Mat rgbImage;
        cv::cvtColor(originalImage, rgbImage, cv::COLOR_BGR2RGB);
        QImage qimg(rgbImage.data, rgbImage.cols, rgbImage.rows, rgbImage.step, QImage::Format_RGB888);
        ui->imageLabel->setPixmap(QPixmap::fromImage(qimg));
        ui->imageLabel->adjustSize();
    }
}

cv::Mat MainWindow::applyPiecewiseLinear(const cv::Mat &input, int r1, int r2, int s1, int s2)
{
    cv::Mat inputGray, output;
    if (input.channels() == 3)
        cv::cvtColor(input, inputGray, cv::COLOR_BGR2GRAY);
    else
        inputGray = input.clone();

    output = inputGray.clone();

    for (int i = 0; i < inputGray.rows; ++i) {
        for (int j = 0; j < inputGray.cols; ++j) {
            uchar pixel = inputGray.at<uchar>(i, j);
            if (pixel < r1)
                output.at<uchar>(i, j) = (s1 / (float)r1) * pixel;
            else if (pixel <= r2)
                output.at<uchar>(i, j) = ((s2 - s1) / (float)(r2 - r1)) * (pixel - r1) + s1;
            else
                output.at<uchar>(i, j) = ((255 - s2) / (float)(255 - r2)) * (pixel - r2) + s2;
        }
    }
    return output;
}

void MainWindow::updatePiecewisePreview()
{
    if (originalImage.empty() || ui->filterCombo->currentText() != "Piecewise Linear")
        return;

    int r1 = ui->Slider_r1->value();
    int r2 = ui->Slider_r2->value();
    int s1 = ui->Slider_s1->value();
    int s2 = ui->Slider_s2->value();

    processedImage = applyPiecewiseLinear(originalImage, r1, r2, s1, s2);

    cv::Mat displayImage;
    if (processedImage.channels() == 1) {
        displayImage = processedImage.clone();
        QImage qimg(displayImage.data, displayImage.cols, displayImage.rows, displayImage.step, QImage::Format_Grayscale8);
        ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    }

    ui->imageLabel_2->adjustSize();

    updateHistograms();
}

void MainWindow::updateThresholdPreview()
{
    if (originalImage.empty() || ui->filterCombo->currentText() != "Threshold")
        return;

    int thresholdValue = ui->thresholdvalue->value();

    cv::Mat grayImage;
    cv::cvtColor(originalImage, grayImage, cv::COLOR_BGR2GRAY);

    cv::Mat thresholdedImage;
    cv::threshold(grayImage, thresholdedImage, thresholdValue, 255, cv::THRESH_BINARY);

    processedImage = thresholdedImage;

    QImage qimg(thresholdedImage.data, thresholdedImage.cols, thresholdedImage.rows, thresholdedImage.step, QImage::Format_Grayscale8);
    ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    ui->imageLabel_2->adjustSize();

    updateHistograms(); // Optional: keep histogram updated too
}

void MainWindow::updateUnsharpPreview()
{
    if (originalImage.empty() || ui->filterCombo->currentText() != "Unsharp Masking")
        return;

    float alpha = ui->slider_unsharp->value() / 100.0f;

    cv::Mat gray, blurred, mask;
    cv::cvtColor(originalImage, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 1.0);
    mask = gray - blurred;

    processedImage = gray + alpha * mask;
    cv::normalize(processedImage, processedImage, 0, 255, cv::NORM_MINMAX);
    processedImage.convertTo(processedImage, CV_8U);

    QImage qimg(processedImage.data, processedImage.cols, processedImage.rows, processedImage.step, QImage::Format_Grayscale8);
    ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    ui->imageLabel_2->adjustSize();
    updateHistograms();
}

void MainWindow::updateNormalizationPreview()
{
    if (originalImage.empty() || ui->filterCombo->currentText() != "Normalization")
        return;

    cv::Mat gray;
    cv::cvtColor(originalImage, gray, cv::COLOR_BGR2GRAY);

    double minVal, maxVal;
    cv::minMaxLoc(gray, &minVal, &maxVal);
    gray.convertTo(processedImage, CV_8U, 255.0 / (maxVal - minVal), -minVal * 255.0 / (maxVal - minVal));

    QImage qimg(processedImage.data, processedImage.cols, processedImage.rows, processedImage.step, QImage::Format_Grayscale8);
    ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    ui->imageLabel_2->adjustSize();
    updateHistograms();
}

void MainWindow::on_processImage_clicked()
{
    if (originalImage.empty()) {
        QMessageBox::warning(this, tr("Process Image"), tr("No image loaded."));
        return;
    }

    lastImage = processedImage.clone();  // Save for undo
    processedImage = applyFilterPipeline(originalImage);

    QImage qimg(processedImage.data, processedImage.cols, processedImage.rows, processedImage.step, QImage::Format_Grayscale8);
    ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    ui->imageLabel_2->adjustSize();

    updateHistograms();
}

cv::Mat MainWindow::applyFilterPipeline(const cv::Mat &input)
{
    cv::Mat current = input.clone();

    // Convert to grayscale first
    if (current.channels() == 3)
        cv::cvtColor(current, current, cv::COLOR_BGR2GRAY);

    // Step 1: Normalization
    if (ui->checkBox_normalize->isChecked()) {
        double minVal, maxVal;
        cv::minMaxLoc(current, &minVal, &maxVal);
        current.convertTo(current, CV_8U, 255.0 / (maxVal - minVal), -minVal * 255.0 / (maxVal - minVal));
    }

    // Step 2: CLAHE
    if (ui->checkBox_clahe->isChecked()) {
        cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
        clahe->apply(current, current);
    }

    // Step 3: Piecewise Linear
    if (ui->checkBox_piecewise->isChecked()) {
        int r1 = ui->Slider_r1->value();
        int r2 = ui->Slider_r2->value();
        int s1 = ui->Slider_s1->value();
        int s2 = ui->Slider_s2->value();
        current = applyPiecewiseLinear(current, r1, r2, s1, s2);
    }

    // Step 4: Unsharp Masking
    if (ui->checkBox_unsharp->isChecked()) {
        cv::Mat blurred, mask;
        cv::GaussianBlur(current, blurred, cv::Size(5, 5), 1.0);
        mask = current - blurred;
        float alpha = ui->slider_unsharp->value() / 100.0f;
        current = current + alpha * mask;
        cv::normalize(current, current, 0, 255, cv::NORM_MINMAX);
        current.convertTo(current, CV_8U);
    }

    // Step 5: Thresholding
    if (ui->checkBox_threshold->isChecked()) {
        int thresholdValue = ui->thresholdvalue->value();
        cv::threshold(current, current, thresholdValue, 255, cv::THRESH_BINARY);
    }

    return current;
}

QImage MainWindow::createHistogramImage(const cv::Mat& image)
{
    cv::Mat gray;
    if (image.channels() == 3)
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    else
        gray = image.clone();

    int histSize = 256;
    float range[] = {0, 256};
    const float* histRange = {range};
    cv::Mat hist;

    cv::calcHist(&gray, 1, 0, cv::Mat(), hist, 1, &histSize, &histRange);
    cv::normalize(hist, hist, 0, 100, cv::NORM_MINMAX);

    int hist_w = 256, hist_h = 100;
    cv::Mat histImage(hist_h, hist_w, CV_8UC1, cv::Scalar(255));

    for (int i = 1; i < histSize; i++) {
        cv::line(histImage,
                 cv::Point(i - 1, hist_h - cvRound(hist.at<float>(i - 1))),
                 cv::Point(i, hist_h - cvRound(hist.at<float>(i))),
                 cv::Scalar(0), 1);
    }

    return QImage(histImage.data, histImage.cols, histImage.rows, histImage.step, QImage::Format_Grayscale8).copy();
}

void MainWindow::updateHistograms()
{
    auto updateSingle = [](const cv::Mat& image, QLabel* histLabel, QLabel* statsLabel) {
        cv::Mat gray;
        if (image.channels() == 3)
            cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        else
            gray = image.clone();

        // Histogram
        int histSize = 256;
        float range[] = {0, 256};
        const float* histRange = {range};
        cv::Mat hist;
        cv::calcHist(&gray, 1, 0, cv::Mat(), hist, 1, &histSize, &histRange);
        cv::normalize(hist, hist, 0, 100, cv::NORM_MINMAX);

        int hist_w = 256, hist_h = 100;
        cv::Mat histImage(hist_h, hist_w, CV_8UC1, cv::Scalar(255));
        for (int i = 1; i < histSize; i++) {
            cv::line(histImage,
                     cv::Point(i - 1, hist_h - cvRound(hist.at<float>(i - 1))),
                     cv::Point(i, hist_h - cvRound(hist.at<float>(i))),
                     cv::Scalar(0), 1);
        }

        // Stats
        cv::Scalar mean, stddev;
        cv::meanStdDev(gray, mean, stddev);
        double minVal, maxVal;
        cv::minMaxLoc(gray, &minVal, &maxVal);

        QString statsText = QString("Min: %1 | Max: %2 | Mean: %3 | Std: %4")
                                .arg(minVal).arg(maxVal).arg(mean[0], 0, 'f', 2).arg(stddev[0], 0, 'f', 2);

        histLabel->setPixmap(QPixmap::fromImage(QImage(histImage.data, histImage.cols, histImage.rows, histImage.step, QImage::Format_Grayscale8).copy()));
        statsLabel->setText(statsText);
    };

    if (!originalImage.empty())
        updateSingle(originalImage, ui->label_histogram_original, ui->label_stats_original);

    if (!processedImage.empty())
        updateSingle(processedImage, ui->label_histogram_processed, ui->label_stats_processed);
}

void MainWindow::on_saveImage_clicked()
{
    if (processedImage.empty()) {
        QMessageBox::warning(this, tr("Save Image"), tr("No processed image to save."));
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    tr("Save Image"), QDir::homePath(), tr("PNG Image (*.png);;JPEG Image (*.jpg);;Bitmap Image (*.bmp)"));

    if (!fileName.isEmpty()) {
        if (!cv::imwrite(fileName.toStdString(), processedImage)) {
            QMessageBox::warning(this, tr("Save Image"), tr("Failed to save image."));
        }
    }
}

void MainWindow::on_button_undo_clicked()
{
    if (!lastImage.empty()) {
        processedImage = lastImage.clone();

        QImage qimg(processedImage.data, processedImage.cols, processedImage.rows, processedImage.step, QImage::Format_Grayscale8);
        ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
        ui->imageLabel_2->adjustSize();

        updateHistograms();
    } else {
        QMessageBox::information(this, "Undo", "No previous image to undo.");
    }
}

void MainWindow::on_button_reset_clicked()
{
    processedImage = originalImage.clone();

    cv::Mat rgbImage;
    cv::cvtColor(processedImage, rgbImage, cv::COLOR_BGR2RGB);
    QImage qimg(rgbImage.data, rgbImage.cols, rgbImage.rows, rgbImage.step, QImage::Format_RGB888);
    ui->imageLabel_2->setPixmap(QPixmap::fromImage(qimg.copy()));
    ui->imageLabel_2->adjustSize();

    updateHistograms();
}

