#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "opencv2/core/mat.hpp"
#include <QMainWindow>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_clicked();

    void on_processImage_clicked();

    void on_saveImage_clicked();

    void on_button_undo_clicked();

    void on_button_reset_clicked();

private:
    Ui::MainWindow *ui;

private:
    cv::Mat originalImage;
    cv::Mat processedImage;
    cv::Mat lastImage;

    cv::Mat applyPiecewiseLinear(const cv::Mat &input, int r1, int r2, int s1, int s2);
    void updatePiecewisePreview();
    QImage createHistogramImage(const cv::Mat& image);
    void updateHistograms();  // Call this after updating image
    void updateThresholdPreview();
    void updateCLAHEThresholdPreview();
    void updateUnsharpPreview();
    void updateNormalizationPreview();
    cv::Mat applyFilterPipeline(const cv::Mat &input);

};
#endif // MAINWINDOW_H
