
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringList>
#include <QSlider>
#include <QLabel>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPixmap>
#include <QImage>
#include <QVector>
#include <QPoint>
#include <QPointF>
#include <functional>

// Forward declaration
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// ---------------- CT Image Viewer ----------------

class CTImageView : public QGraphicsView
{
public:
    enum class AnnotationMode
    {
        None,
        Line,
        Rectangle
    };

    explicit CTImageView(QWidget *parent = nullptr);

    void setImage(const QPixmap &pixmap);

    void setAnnotationMode(AnnotationMode mode);

    void clearAnnotations();

    void setMeasurementCallback(
        std::function<void(const QString &)> callback
        );

protected:

    // Zoom
    void wheelEvent(QWheelEvent *event) override;

    // Mouse interactions: annotation and manual pan
    void mousePressEvent(QMouseEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

    void mouseReleaseEvent(QMouseEvent *event) override;

private:

    // Graphics scene
    QGraphicsScene *scene;

    QGraphicsPixmapItem *imageItem = nullptr;

    // Annotation items
    QGraphicsLineItem *currentLine = nullptr;

    QGraphicsRectItem *currentRect = nullptr;

    QVector<QGraphicsItem *> annotationItems;

    // Annotation mode
    AnnotationMode annotationMode = AnnotationMode::None;

    QPointF annotationStart;

    bool drawing = false;

    // Manual pan variables
    bool isPanning = false;

    QPoint lastMousePosition;

    // Measurement callback
    std::function<void(const QString &)> measurementCallback;
};

// ---------------- Main Window ----------------

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:

    explicit MainWindow(QWidget *parent = nullptr);

    ~MainWindow();

protected:

    // Keyboard slice navigation
    void keyPressEvent(QKeyEvent *event) override;

private:

    Ui::MainWindow *ui;

    // CT image information
    QStringList imageFiles;

    int currentSlice = 0;

    // UI components
    CTImageView *imageView;

    QLabel *sliceLabel;

    QLabel *measurementLabel;

    QSlider *sliceSlider;

    QSlider *brightnessSlider;

    QSlider *contrastSlider;

    // Original image
    QImage originalImage;

    // Application functions
    void openFolder();

    void displaySlice(int index);

    void adjustImage();
};

#endif
