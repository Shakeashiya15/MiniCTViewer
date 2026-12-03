
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QDir>
#include <QMessageBox>
#include <QPixmap>
#include <QPainter>
#include <QScrollBar>
#include <QWidget>
#include <QApplication>
#include <QColor>
#include <QPen>
#include <QLineF>
#include <QRectF>
#include <QtGlobal>
#include <QFrame>

// ---------------- CT Image Viewer ----------------

CTImageView::CTImageView(QWidget *parent)
    : QGraphicsView(parent)
{
    scene = new QGraphicsScene(this);
    setScene(scene);

    setRenderHint(QPainter::SmoothPixmapTransform);

    setDragMode(QGraphicsView::ScrollHandDrag);

    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    setCursor(Qt::OpenHandCursor);
}

// Display or update CT image
void CTImageView::setImage(const QPixmap &pixmap)
{
    if (!imageItem)
    {
        imageItem = scene->addPixmap(pixmap);

        scene->setSceneRect(pixmap.rect());

        fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
    }
    else
    {
        bool sizeChanged =
            imageItem->pixmap().size() != pixmap.size();

        imageItem->setPixmap(pixmap);

        scene->setSceneRect(pixmap.rect());

        // Refit only when image dimensions change
        if (sizeChanged)
        {
            resetTransform();
            fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
        }
    }
}

// Select annotation mode
void CTImageView::setAnnotationMode(AnnotationMode mode)
{
    annotationMode = mode;

    // Disable Qt's built-in dragging.
    // We will handle panning manually.
    setDragMode(QGraphicsView::NoDrag);

    if (mode == AnnotationMode::None) {
        setCursor(Qt::OpenHandCursor);
    } else {
        setCursor(Qt::CrossCursor);
    }
}

// Set measurement result callback
void CTImageView::setMeasurementCallback(
    std::function<void(const QString &)> callback)
{
    measurementCallback = callback;
}

// Remove annotations
void CTImageView::clearAnnotations()
{
    drawing = false;

    currentLine = nullptr;
    currentRect = nullptr;

    for (int i = 0; i < annotationItems.size(); i++)
    {
        QGraphicsItem *item = annotationItems.at(i);

        scene->removeItem(item);
        delete item;
    }

    annotationItems.clear();

    if (measurementCallback)
    {
        measurementCallback("Measurement: None");
    }
}

// Zoom and touchpad pan
void CTImageView::wheelEvent(QWheelEvent *event)
{
    int delta = event->angleDelta().y();

    // Shift + two-finger scroll = PAN
    if (event->modifiers() & Qt::ShiftModifier)
    {
        verticalScrollBar()->setValue(
            verticalScrollBar()->value() - delta
            );

        horizontalScrollBar()->setValue(
            horizontalScrollBar()->value()
            - event->angleDelta().x()
            );

        event->accept();
        return;
    }

    // Normal scrolling = ZOOM
    if (delta > 0)
    {
        scale(1.2, 1.2);
    }
    else if (delta < 0)
    {
        scale(1.0 / 1.2, 1.0 / 1.2);
    }

    event->accept();
}

// Start drawing annotation
void CTImageView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton &&
        annotationMode != AnnotationMode::None &&
        imageItem != nullptr)
    {
        annotationStart = mapToScene(event->pos());

        drawing = true;

        QPen pen(Qt::yellow);
        pen.setWidth(2);

        if (annotationMode == AnnotationMode::Line)
        {
            currentLine = scene->addLine(
                QLineF(annotationStart, annotationStart),
                pen
                );

            annotationItems.append(currentLine);
        }
        else if (annotationMode == AnnotationMode::Rectangle)
        {
            currentRect = scene->addRect(
                QRectF(annotationStart, annotationStart),
                pen
                );

            annotationItems.append(currentRect);
        }

        event->accept();
        return;
    }

    QGraphicsView::mousePressEvent(event);
}

// Update annotation while dragging
void CTImageView::mouseMoveEvent(QMouseEvent *event)
{
    if (drawing)
    {
        QPointF currentPosition = mapToScene(event->pos());

        if (currentLine)
        {
            currentLine->setLine(
                QLineF(annotationStart, currentPosition)
                );
        }

        if (currentRect)
        {
            currentRect->setRect(
                QRectF(annotationStart, currentPosition).normalized()
                );
        }

        event->accept();
        return;
    }

    QGraphicsView::mouseMoveEvent(event);
}

// Finish annotation and calculate measurement
void CTImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (drawing && event->button() == Qt::LeftButton)
    {
        QPointF endPosition = mapToScene(event->pos());

        if (currentLine)
        {
            currentLine->setLine(
                QLineF(annotationStart, endPosition)
                );

            double distance = QLineF(
                                  annotationStart,
                                  endPosition
                                  ).length();

            if (measurementCallback)
            {
                measurementCallback(
                    QString("Distance: %1 px")
                        .arg(distance, 0, 'f', 2)
                    );
            }
        }

        if (currentRect)
        {
            QRectF rectangle =
                QRectF(annotationStart, endPosition).normalized();

            currentRect->setRect(rectangle);

            double width = rectangle.width();
            double height = rectangle.height();

            if (measurementCallback)
            {
                measurementCallback(
                    QString("Rectangle: %1 x %2 px")
                        .arg(width, 0, 'f', 2)
                        .arg(height, 0, 'f', 2)
                    );
            }
        }

        currentLine = nullptr;
        currentRect = nullptr;

        drawing = false;

        event->accept();
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

// ---------------- Main Window ----------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("CT VISION | Medical Image Viewer");
    resize(1250, 800);
    setMinimumSize(950, 650);

    // ---------------- MAIN WINDOW STYLE ----------------
    setStyleSheet(R"(
        QMainWindow { background-color: #101820; }
        QWidget {
            color: #E2E8F0;
            font-family: "Segoe UI";
            font-size: 10pt;
        }
        QFrame#header, QFrame#sidePanel {
            background-color: #17232F;
            border: 1px solid #263746;
            border-radius: 8px;
        }
        QFrame#viewerPanel {
            background-color: #020617;
            border: 1px solid #263746;
            border-radius: 8px;
        }
        QLabel#appTitle {
            color: #38BDF8;
            font-size: 22pt;
            font-weight: bold;
        }
        QLabel#sectionTitle {
            color: #38BDF8;
            font-size: 11pt;
            font-weight: bold;
        }
        QLabel#infoLabel {
            color: #94A3B8;
            font-size: 9pt;
        }
        QLabel#measurementLabel {
            color: #FACC15;
            font-weight: bold;
            padding: 8px;
            background-color: #263746;
            border-radius: 5px;
        }
        QPushButton {
            background-color: #263746;
            color: #E2E8F0;
            border: 1px solid #3B5063;
            border-radius: 6px;
            padding: 9px;
            min-height: 22px;
        }
        QPushButton:hover {
            background-color: #334F66;
            border: 1px solid #38BDF8;
        }
        QPushButton:pressed { background-color: #075985; }
        QPushButton#primaryButton {
            background-color: #0284C7;
            color: white;
            font-weight: bold;
            border: none;
        }
        QPushButton#primaryButton:hover { background-color: #0369A1; }
        QPushButton#toolButton {
            text-align: left;
            padding-left: 14px;
        }
        QSlider::groove:horizontal {
            height: 5px;
            background: #334155;
            border-radius: 2px;
        }
        QSlider::handle:horizontal {
            background: #38BDF8;
            width: 14px;
            margin: -5px 0;
            border-radius: 7px;
        }
        QSlider::sub-page:horizontal {
            background: #0284C7;
            border-radius: 2px;
        }
        QScrollBar:vertical {
            background: #17232F;
            width: 10px;
        }
        QScrollBar::handle:vertical {
            background: #475569;
            border-radius: 4px;
        }
    )");

    // ---------------- CENTRAL WIDGET ----------------
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(12);

    // ---------------- TOP HEADER ----------------
    QFrame *header = new QFrame;
    header->setObjectName("header");
    header->setFixedHeight(75);

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(18, 8, 18, 8);

    QLabel *title = new QLabel("CT VISION");
    title->setObjectName("appTitle");

    QLabel *subtitle = new QLabel("MEDICAL IMAGE VIEWER");
    subtitle->setObjectName("infoLabel");

    QVBoxLayout *titleLayout = new QVBoxLayout;
    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);
    titleLayout->setSpacing(0);

    QPushButton *openButton = new QPushButton("Open CT Folder");
    openButton->setObjectName("primaryButton");
    openButton->setMinimumWidth(145);


    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();

    headerLayout->addSpacing(15);
    headerLayout->addWidget(openButton);

    mainLayout->addWidget(header);

    // ---------------- MAIN WORKSPACE ----------------
    QHBoxLayout *workspaceLayout = new QHBoxLayout;
    workspaceLayout->setSpacing(12);

    // LEFT TOOL PANEL
    QFrame *toolPanel = new QFrame;
    toolPanel->setObjectName("sidePanel");
    toolPanel->setFixedWidth(175);

    QVBoxLayout *toolLayout = new QVBoxLayout(toolPanel);
    toolLayout->setContentsMargins(12, 15, 12, 15);
    toolLayout->setSpacing(10);

    QLabel *toolsTitle = new QLabel("VIEWER TOOLS");
    toolsTitle->setObjectName("sectionTitle");
    toolLayout->addWidget(toolsTitle);

    QLabel *navigationHeading = new QLabel("Navigation");
    navigationHeading->setObjectName("infoLabel");
    toolLayout->addWidget(navigationHeading);

    QPushButton *panButton = new QPushButton("  Pan / Navigate");
    panButton->setObjectName("toolButton");

    QPushButton *zoomButton = new QPushButton("  Zoom In");
    zoomButton->setObjectName("toolButton");

    toolLayout->addWidget(panButton);
    toolLayout->addWidget(zoomButton);

    QLabel *annotationHeading = new QLabel("Annotations");
    annotationHeading->setObjectName("infoLabel");
    toolLayout->addWidget(annotationHeading);

    QPushButton *lineButton = new QPushButton("  Line Measure");
    lineButton->setObjectName("toolButton");

    QPushButton *rectangleButton = new QPushButton("  Rectangle");
    rectangleButton->setObjectName("toolButton");

    QPushButton *clearButton = new QPushButton("  Clear Annotation");
    clearButton->setObjectName("toolButton");

    toolLayout->addWidget(lineButton);
    toolLayout->addWidget(rectangleButton);
    toolLayout->addWidget(clearButton);
    toolLayout->addStretch();

    QLabel *toolInfo = new QLabel("Select a tool to interact with the CT image.");
    toolInfo->setObjectName("infoLabel");
    toolInfo->setWordWrap(true);
    toolLayout->addWidget(toolInfo);

    workspaceLayout->addWidget(toolPanel);

    // CENTRAL IMAGE VIEWER
    QFrame *viewerPanel = new QFrame;
    viewerPanel->setObjectName("viewerPanel");

    QVBoxLayout *viewerLayout = new QVBoxLayout(viewerPanel);
    viewerLayout->setContentsMargins(5, 5, 5, 5);

    imageView = new CTImageView(this);
    imageView->setMinimumSize(450, 350);
    imageView->setStyleSheet("background-color: #020617; border: none;");
    viewerLayout->addWidget(imageView, 1);

    workspaceLayout->addWidget(viewerPanel, 1);

    // RIGHT IMAGE CONTROL PANEL
    QFrame *settingsPanel = new QFrame;
    settingsPanel->setObjectName("sidePanel");
    settingsPanel->setFixedWidth(195);

    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPanel);
    settingsLayout->setContentsMargins(12, 15, 12, 15);
    settingsLayout->setSpacing(12);

    QLabel *imageSettingsTitle = new QLabel("IMAGE SETTINGS");
    imageSettingsTitle->setObjectName("sectionTitle");
    settingsLayout->addWidget(imageSettingsTitle);

    QLabel *brightnessLabel = new QLabel("Brightness");
    brightnessLabel->setObjectName("infoLabel");

    brightnessSlider = new QSlider(Qt::Horizontal);
    brightnessSlider->setRange(-100, 100);
    brightnessSlider->setValue(0);

    settingsLayout->addWidget(brightnessLabel);
    settingsLayout->addWidget(brightnessSlider);

    QLabel *contrastLabel = new QLabel("Contrast");
    contrastLabel->setObjectName("infoLabel");

    contrastSlider = new QSlider(Qt::Horizontal);
    contrastSlider->setRange(0, 200);
    contrastSlider->setValue(100);

    settingsLayout->addWidget(contrastLabel);
    settingsLayout->addWidget(contrastSlider);

    QLabel *measurementHeading = new QLabel("MEASUREMENT");
    measurementHeading->setObjectName("sectionTitle");
    settingsLayout->addSpacing(10);
    settingsLayout->addWidget(measurementHeading);

    measurementLabel = new QLabel("Measurement: None");
    measurementLabel->setObjectName("measurementLabel");
    measurementLabel->setWordWrap(true);
    settingsLayout->addWidget(measurementLabel);
    settingsLayout->addStretch();

    workspaceLayout->addWidget(settingsPanel);
    mainLayout->addLayout(workspaceLayout, 1);

    // ---------------- BOTTOM SLICE NAVIGATION ----------------
    QFrame *navigationPanel = new QFrame;
    navigationPanel->setObjectName("header");

    QVBoxLayout *bottomLayout = new QVBoxLayout(navigationPanel);
    bottomLayout->setContentsMargins(15, 10, 15, 10);
    bottomLayout->setSpacing(8);

    QHBoxLayout *navigationButtons = new QHBoxLayout;

    QPushButton *previousButton = new QPushButton("Previous Slice");
    QPushButton *nextButton = new QPushButton("Next Slice");

    sliceLabel = new QLabel("Slice: 0 / 0");
    sliceLabel->setAlignment(Qt::AlignCenter);
    sliceLabel->setStyleSheet(
        "color: #38BDF8; font-size: 11pt; font-weight: bold;"
        );

    navigationButtons->addWidget(previousButton);
    navigationButtons->addStretch();
    navigationButtons->addWidget(sliceLabel);
    navigationButtons->addStretch();
    navigationButtons->addWidget(nextButton);

    bottomLayout->addLayout(navigationButtons);

    sliceSlider = new QSlider(Qt::Horizontal);
    sliceSlider->setRange(0, 0);
    bottomLayout->addWidget(sliceSlider);

    mainLayout->addWidget(navigationPanel);

    // ---------------- SIGNAL CONNECTIONS ----------------
    connect(openButton, &QPushButton::clicked,
            this, &MainWindow::openFolder);

    connect(previousButton, &QPushButton::clicked,
            this, [this]() {
                displaySlice(currentSlice - 1);
            });

    connect(nextButton, &QPushButton::clicked,
            this, [this]() {
                displaySlice(currentSlice + 1);
            });

    connect(sliceSlider, &QSlider::valueChanged,
            this, &MainWindow::displaySlice);

    connect(brightnessSlider, &QSlider::valueChanged,
            this, &MainWindow::adjustImage);

    connect(contrastSlider, &QSlider::valueChanged,
            this, &MainWindow::adjustImage);

    connect(lineButton, &QPushButton::clicked,
            this, [this]() {
                imageView->setAnnotationMode(
                    CTImageView::AnnotationMode::Line
                    );
                measurementLabel->setText("Draw a line on the CT image");
            });

    connect(rectangleButton, &QPushButton::clicked,
            this, [this]() {
                imageView->setAnnotationMode(
                    CTImageView::AnnotationMode::Rectangle
                    );
                measurementLabel->setText("Draw a rectangle on the CT image");
            });

    connect(panButton, &QPushButton::clicked,
            this, [this]() {
                imageView->setAnnotationMode(
                    CTImageView::AnnotationMode::None
                    );
                measurementLabel->setText("Pan / Navigate mode");
            });

    connect(zoomButton, &QPushButton::clicked,
            this, [this]() {
                imageView->setAnnotationMode(
                    CTImageView::AnnotationMode::None
                    );
                imageView->scale(1.2, 1.2);
                measurementLabel->setText("Zoomed in");
            });

    connect(clearButton, &QPushButton::clicked,
            this, [this]() {
                imageView->clearAnnotations();
            });

    imageView->setMeasurementCallback(
        [this](const QString &result) {
            measurementLabel->setText(result);
        }
        );
}

// ---------------- Open CT Folder ----------------

void MainWindow::openFolder()
{
    QString folder = QFileDialog::getExistingDirectory(
        this,
        "Select CT Image Folder"
        );

    if (folder.isEmpty())
        return;

    QDir directory(folder);

    imageFiles = directory.entryList(
        QStringList() << "*.png" << "*.jpg"
                      << "*.jpeg" << "*.bmp",
        QDir::Files,
        QDir::Name
        );

    // Convert filenames into full paths
    for (QString &file : imageFiles)
    {
        file = folder + "/" + file;
    }

    if (imageFiles.isEmpty())
    {
        QMessageBox::warning(
            this,
            "No Images",
            "No supported images found."
            );

        return;
    }

    currentSlice = 0;

    sliceSlider->setRange(
        0,
        imageFiles.size() - 1
        );

    displaySlice(0);
}

// ---------------- Display CT Slice ----------------

void MainWindow::displaySlice(int index)
{
    if (imageFiles.isEmpty())
        return;

    if (index < 0 || index >= imageFiles.size())
        return;

    currentSlice = index;

    QPixmap pixmap(imageFiles[index]);

    if (pixmap.isNull())
    {
        QMessageBox::warning(
            this,
            "Error",
            "Unable to load image."
            );

        return;
    }

    // Store original image
    originalImage = pixmap.toImage().convertToFormat(
        QImage::Format_ARGB32
        );

    // Reset annotations for new slice
    imageView->clearAnnotations();

    // Reset brightness and contrast
    brightnessSlider->blockSignals(true);
    contrastSlider->blockSignals(true);

    brightnessSlider->setValue(0);
    contrastSlider->setValue(100);

    brightnessSlider->blockSignals(false);
    contrastSlider->blockSignals(false);

    // Display image
    adjustImage();

    // Update slice label
    sliceLabel->setText(
        QString("Slice: %1 / %2")
            .arg(currentSlice + 1)
            .arg(imageFiles.size())
        );

    // Update slider without triggering another signal
    sliceSlider->blockSignals(true);

    sliceSlider->setValue(currentSlice);

    sliceSlider->blockSignals(false);
}

// ---------------- Brightness and Contrast ----------------

void MainWindow::adjustImage()
{
    if (originalImage.isNull())
        return;

    int brightness = brightnessSlider->value();

    double contrast =
        contrastSlider->value() / 100.0;

    QImage adjustedImage = originalImage.copy();

    for (int y = 0; y < adjustedImage.height(); y++)
    {
        QRgb *line = reinterpret_cast<QRgb *>(
            adjustedImage.scanLine(y)
            );

        for (int x = 0; x < adjustedImage.width(); x++)
        {
            int red = qBound(
                0,
                int((qRed(line[x]) - 128) * contrast
                    + 128 + brightness),
                255
                );

            int green = qBound(
                0,
                int((qGreen(line[x]) - 128) * contrast
                    + 128 + brightness),
                255
                );

            int blue = qBound(
                0,
                int((qBlue(line[x]) - 128) * contrast
                    + 128 + brightness),
                255
                );

            line[x] = qRgba(
                red,
                green,
                blue,
                qAlpha(line[x])
                );
        }
    }

    imageView->setImage(
        QPixmap::fromImage(adjustedImage)
        );
}

// ---------------- Keyboard Navigation ----------------

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key())
    {
    case Qt::Key_Right:
    case Qt::Key_PageDown:
        displaySlice(currentSlice + 1);
        break;

    case Qt::Key_Left:
    case Qt::Key_PageUp:
        displaySlice(currentSlice - 1);
        break;

    case Qt::Key_Home:
        displaySlice(0);
        break;

    case Qt::Key_End:
        if (!imageFiles.isEmpty())
            displaySlice(imageFiles.size() - 1);
        break;

    default:
        QMainWindow::keyPressEvent(event);
        break;
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}
