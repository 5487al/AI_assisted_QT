#include "MainWindow.h"

#include <algorithm>
#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QPainter>
#include <QVBoxLayout>
#include <QTransform>
#include <QMouseEvent>
#include <QColor>
#include <QKeySequence>
#include <QStyle>
#include <QSizePolicy>

namespace {

class HistogramViewWidget : public QWidget
{
public:
    explicit HistogramViewWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(460, 260);
    }

    void setStats(const std::array<int, 256> &bins, int totalPixels, int maxCount, const QString &title)
    {
        m_bins = bins;
        m_totalPixels = totalPixels;
        m_maxCount = maxCount;
        m_title = title;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(rect(), Qt::white);

        const int marginLeft = 44;
        const int marginRight = 18;
        const int marginTop = 36;
        const int marginBottom = 38;

        const QRect plotRect(
            marginLeft,
            marginTop,
            std::max(1, width() - marginLeft - marginRight),
            std::max(1, height() - marginTop - marginBottom)
            );

        painter.setPen(QPen(Qt::black, 1));
        painter.drawText(QRect(marginLeft, 6, plotRect.width(), 24),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         tr("%1 | 總像素: %2 | 最高柱: %3")
                             .arg(m_title)
                             .arg(m_totalPixels)
                             .arg(m_maxCount));

        painter.drawRect(plotRect);

        if (m_totalPixels <= 0 || m_maxCount <= 0) {
            painter.drawText(plotRect, Qt::AlignCenter, tr("無可統計的像素資料"));
            return;
        }

        const double binWidth = static_cast<double>(plotRect.width()) / 256.0;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(60, 120, 200));

        for (int i = 0; i < 256; ++i) {
            const int count = m_bins[static_cast<size_t>(i)];
            if (count <= 0) {
                continue;
            }

            const int barHeight = std::max(
                1,
                static_cast<int>(
                    (static_cast<double>(count) / static_cast<double>(m_maxCount))
                    * static_cast<double>(plotRect.height() - 2)
                    )
                );
            const int x = plotRect.left() + static_cast<int>(i * binWidth);
            const int w = std::max(1, static_cast<int>((i + 1) * binWidth) - x);
            const int y = plotRect.bottom() - barHeight;

            painter.drawRect(x, y, w, barHeight);
        }

        painter.setPen(Qt::black);
        painter.drawText(QRect(0, plotRect.top() - 6, marginLeft - 6, 16),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(m_maxCount));
        painter.drawText(QRect(0, plotRect.bottom() - 10, marginLeft - 6, 16),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("0"));
        painter.drawText(QRect(plotRect.left(), plotRect.bottom() + 4, 40, 20),
                         Qt::AlignLeft, QStringLiteral("0"));
        painter.drawText(QRect(plotRect.center().x() - 20, plotRect.bottom() + 4, 40, 20),
                         Qt::AlignHCenter, QStringLiteral("128"));
        painter.drawText(QRect(plotRect.right() - 40, plotRect.bottom() + 4, 40, 20),
                         Qt::AlignRight, QStringLiteral("255"));
    }

private:
    std::array<int, 256> m_bins{};
    int m_totalPixels = 0;
    int m_maxCount = 0;
    QString m_title;
};

} // namespace

class HistogramDialog : public QDialog
{
public:
    explicit HistogramDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(tr("灰階直方圖"));
        resize(560, 340);

        auto *layout = new QVBoxLayout(this);
        m_view = new HistogramViewWidget(this);
        layout->addWidget(m_view);
    }

    void updateHistogram(const std::array<int, 256> &bins,
                         int totalPixels,
                         int maxCount,
                         const QString &title)
    {
        m_view->setStats(bins, totalPixels, maxCount, title);
    }

private:
    HistogramViewWidget *m_view = nullptr;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Qt 影像處理主視窗"));
    resize(960, 640);

    setupCentralCanvas();
    setupStatusBarWidgets();
    createActions();
    createMenus();
    createToolBars();
    updateActionStates();

    statusBar()->showMessage(tr("就緒"));
}

void MainWindow::setupCentralCanvas()
{
    m_canvasLabel = new QLabel(this);
    m_canvasLabel->setAlignment(Qt::AlignCenter);
    m_canvasLabel->setText(tr("請由 File -> Open 載入影像"));
    m_canvasLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_canvasLabel->setMouseTracking(true);
    m_canvasLabel->installEventFilter(this);
    setCentralWidget(m_canvasLabel);
}

void MainWindow::setupStatusBarWidgets()
{
    m_canvasPosLabel = new QLabel(tr("畫布：(—, —)"), this);
    m_canvasPosLabel->setMinimumWidth(130);

    m_pixelInfoLabel = new QLabel(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"), this);
    m_pixelInfoLabel->setMinimumWidth(290);

    statusBar()->addPermanentWidget(m_canvasPosLabel);
    statusBar()->addPermanentWidget(m_pixelInfoLabel);
}

QRect MainWindow::currentDisplayedImageRect() const
{
    if (m_currentImage.isNull() || m_canvasLabel == nullptr) {
        return QRect();
    }

    const int cellSize = 40;
    const QPoint origin(20, 10);
    const QSize displaySize(
        m_currentImage.width() * cellSize,
        m_currentImage.height() * cellSize
        );
    return QRect(origin, displaySize);
}

bool MainWindow::mapWidgetPosToImagePixel(const QPoint &widgetPos, QPoint &outImagePos) const
{
    const QRect imgRect = currentDisplayedImageRect();
    if (!imgRect.isValid() || !imgRect.contains(widgetPos) || m_currentImage.isNull()) {
        return false;
    }

    const double relX = static_cast<double>(widgetPos.x() - imgRect.left()) / static_cast<double>(imgRect.width());
    const double relY = static_cast<double>(widgetPos.y() - imgRect.top()) / static_cast<double>(imgRect.height());

    const int imgX = std::clamp(static_cast<int>(relX * m_currentImage.width()), 0, m_currentImage.width() - 1);
    const int imgY = std::clamp(static_cast<int>(relY * m_currentImage.height()), 0, m_currentImage.height() - 1);

    outImagePos = QPoint(imgX, imgY);
    return true;
}

void MainWindow::updatePixelInfoAt(const QPoint &widgetPos, bool isClick)
{
    if (m_canvasPosLabel != nullptr) {
        m_canvasPosLabel->setText(tr("畫布：(%1, %2)").arg(widgetPos.x()).arg(widgetPos.y()));
    }

    if (m_pixelInfoLabel == nullptr) {
        return;
    }

    if (m_currentImage.isNull()) {
        m_pixelInfoLabel->setText(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"));
        return;
    }

    QPoint imgPos;
    if (!mapWidgetPosToImagePixel(widgetPos, imgPos)) {
        m_hasLockedPixel = false;
        m_pixelInfoLabel->setText(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"));
        return;
    }

    const QColor color = m_currentImage.pixelColor(imgPos);
    const int grayValue = qGray(color.rgb());

    if (isClick) {
        m_hasLockedPixel = true;
        m_lockedPixelPos = imgPos;
    }

    const QString lockPrefix = m_hasLockedPixel
                                   ? tr("[鎖定 %1,%2] ").arg(m_lockedPixelPos.x()).arg(m_lockedPixelPos.y())
                                   : QString();

    m_pixelInfoLabel->setText(
        tr("%1像素：(%2, %3) | Gray=%4 | RGB(%5,%6,%7)")
            .arg(lockPrefix)
            .arg(imgPos.x())
            .arg(imgPos.y())
            .arg(grayValue)
            .arg(color.red())
            .arg(color.green())
            .arg(color.blue())
        );
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_canvasLabel && event != nullptr) {
        switch (event->type()) {
        case QEvent::MouseMove: {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const QPoint pos = mouseEvent->position().toPoint();
            updatePixelInfoAt(pos, false);

            const QString buttonState = (mouseEvent->buttons() & Qt::LeftButton)
                                            ? tr("左鍵按住")
                                            : tr("無按鍵");
            statusBar()->showMessage(tr("日誌：move（%1） @ (%2, %3)").arg(buttonState).arg(pos.x()).arg(pos.y()));
            break;
        }
        case QEvent::MouseButtonPress: {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const QPoint pos = mouseEvent->position().toPoint();
            if (mouseEvent->button() == Qt::LeftButton) {
                statusBar()->showMessage(tr("日誌：press（左鍵按住） @ (%1, %2)").arg(pos.x()).arg(pos.y()));
                updatePixelInfoAt(pos, true);
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const QPoint pos = mouseEvent->position().toPoint();
            if (mouseEvent->button() == Qt::LeftButton) {
                updatePixelInfoAt(pos, false);
                statusBar()->showMessage(tr("日誌：release（左鍵放開） @ (%1, %2)").arg(pos.x()).arg(pos.y()));
            }
            break;
        }
        case QEvent::Leave: {
            m_hasLockedPixel = false;
            if (m_canvasPosLabel != nullptr) {
                m_canvasPosLabel->setText(tr("畫布：(—, —)"));
            }
            if (m_pixelInfoLabel != nullptr) {
                m_pixelInfoLabel->setText(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"));
            }
            statusBar()->showMessage(tr("日誌：leave（影像外）"));
            break;
        }
        default:
            break;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateCanvasPixmap()
{
    if (m_currentImage.isNull() || m_canvasLabel == nullptr) {
        return;
    }

    const QSize targetSize = m_canvasLabel->size();
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        return;
    }

    QPixmap canvasPixmap(targetSize);
    canvasPixmap.fill(palette().color(QPalette::Window));

    const QRect targetRect = currentDisplayedImageRect();
    QPainter painter(&canvasPixmap);
    painter.drawPixmap(targetRect, QPixmap::fromImage(m_currentImage));
    m_canvasLabel->setPixmap(canvasPixmap);
}

void MainWindow::updateActionStates()
{
    const bool hasImage = !m_currentImage.isNull();
    m_saveAction->setEnabled(hasImage);
    m_flipHAction->setEnabled(hasImage);
    m_flipVAction->setEnabled(hasImage);
    m_flipBothAction->setEnabled(hasImage);
    m_rotate90Action->setEnabled(hasImage);
    m_grayscaleAction->setEnabled(hasImage);
    m_resetAction->setEnabled(hasImage && m_isModified);
    m_histogramAction->setEnabled(hasImage);
}

bool MainWindow::maybeSaveBeforeProceed()
{
    if (!m_isModified || m_currentImage.isNull()) {
        return true;
    }

    const QMessageBox::StandardButton choice = QMessageBox::question(
        this,
        tr("尚未儲存變更"),
        tr("目前的影像已有修改但尚未儲存，是否要儲存變更？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save
        );

    if (choice == QMessageBox::Save) {
        onSave();
        return !m_isModified;
    }
    if (choice == QMessageBox::Cancel) {
        return false;
    }

    return true;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateCanvasPixmap();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!maybeSaveBeforeProceed()) {
        event->ignore();
        return;
    }

    event->accept();
}

void MainWindow::createActions()
{
    m_openAction = new QAction(tr("&Open..."), this);
    m_openAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));
    m_openAction->setStatusTip(tr("開啟影像檔案"));
    m_openAction->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpen);

    m_saveAction = new QAction(tr("&Save..."), this);
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
    m_saveAction->setStatusTip(tr("儲存目前影像"));
    m_saveAction->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);

    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_exitAction->setStatusTip(tr("離開應用程式"));
    m_exitAction->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);

    m_flipHAction = new QAction(tr("Flip &Horizontal"), this);
    m_flipHAction->setStatusTip(tr("水平鏡射目前影像"));
    m_flipHAction->setIcon(style()->standardIcon(QStyle::SP_ArrowRight));
    connect(m_flipHAction, &QAction::triggered, this, &MainWindow::onFlipHorizontal);

    m_flipVAction = new QAction(tr("Flip &Vertical"), this);
    m_flipVAction->setStatusTip(tr("垂直鏡射目前影像"));
    m_flipVAction->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));
    connect(m_flipVAction, &QAction::triggered, this, &MainWindow::onFlipVertical);

    m_flipBothAction = new QAction(tr("Flip &Both"), this);
    m_flipBothAction->setStatusTip(tr("水平與垂直雙向鏡射目前影像"));
    connect(m_flipBothAction, &QAction::triggered, this, &MainWindow::onFlipBoth);

    m_rotate90Action = new QAction(tr("Rotate &90° CW"), this);
    m_rotate90Action->setStatusTip(tr("順時針旋轉 90 度"));
    m_rotate90Action->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    connect(m_rotate90Action, &QAction::triggered, this, &MainWindow::onRotateClockwise90);

    m_grayscaleAction = new QAction(tr("&Grayscale"), this);
    m_grayscaleAction->setStatusTip(tr("將目前影像轉換為灰階"));
    connect(m_grayscaleAction, &QAction::triggered, this, &MainWindow::onGrayscale);

    m_resetAction = new QAction(tr("&Reset to Original"), this);
    m_resetAction->setStatusTip(tr("還原至開啟時的原始影像"));
    m_resetAction->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    connect(m_resetAction, &QAction::triggered, this, &MainWindow::onResetImage);

    m_histogramAction = new QAction(tr("&Histogram"), this);
    m_histogramAction->setStatusTip(tr("統計並顯示目前影像的灰階直方圖"));
    m_histogramAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    connect(m_histogramAction, &QAction::triggered, this, &MainWindow::onHistogram);

    m_customOriginAction = new QAction(tr("Origin Override (30, 10)"), this);
    m_customOriginAction->setCheckable(true);
    m_customOriginAction->setStatusTip(tr("切換顯示原點為 (30, 10) 以對齊滑鼠座標"));
    connect(m_customOriginAction, &QAction::toggled, this, &MainWindow::onToggleCustomOrigin);
}

void MainWindow::createMenus()
{
    m_fileMenu = menuBar()->addMenu(tr("&File"));
    m_fileMenu->addAction(m_openAction);
    m_fileMenu->addAction(m_saveAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_exitAction);

    m_imageMenu = menuBar()->addMenu(tr("&Image"));
    m_imageMenu->addAction(m_flipHAction);
    m_imageMenu->addAction(m_flipVAction);
    m_imageMenu->addAction(m_flipBothAction);
    m_imageMenu->addSeparator();
    m_imageMenu->addAction(m_rotate90Action);
    m_imageMenu->addSeparator();
    m_imageMenu->addAction(m_grayscaleAction);
    m_imageMenu->addSeparator();
    m_imageMenu->addAction(m_histogramAction);

    m_editMenu = menuBar()->addMenu(tr("&Edit"));
    m_editMenu->addAction(m_resetAction);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_customOriginAction);
}

void MainWindow::createToolBars()
{
    m_mainToolBar = addToolBar(tr("Main ToolBar"));
    m_mainToolBar->setObjectName("MainToolBar");
    m_mainToolBar->addAction(m_openAction);
    m_mainToolBar->addAction(m_saveAction);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_flipHAction);
    m_mainToolBar->addAction(m_flipVAction);
    m_mainToolBar->addAction(m_rotate90Action);
    m_mainToolBar->addAction(m_histogramAction);
    m_mainToolBar->addAction(m_resetAction);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_exitAction);
}

MainWindow::HistogramStats MainWindow::computeHistogram(const QImage &image, const QString &sourceTitle) const
{
    HistogramStats stats;
    stats.sourceTitle = sourceTitle;

    if (image.isNull()) {
        return stats;
    }

    const QImage gray = image.convertToFormat(QImage::Format_Grayscale8);
    const int width = gray.width();
    const int height = gray.height();

    for (int y = 0; y < height; ++y) {
        const uchar *row = gray.constScanLine(y);
        for (int x = 0; x < width; ++x) {
            const int value = static_cast<int>(row[x]);
            stats.bins[static_cast<size_t>(value)] += 1;
            stats.totalPixels += 1;
        }
    }

    stats.maxBinCount = *std::max_element(stats.bins.begin(), stats.bins.end());
    return stats;
}

void MainWindow::syncHistogramDialog()
{
    if (m_histogramDialog == nullptr) {
        return;
    }

    if (m_currentImage.isNull()) {
        m_histogramDialog->hide();
        return;
    }

    const HistogramStats stats = computeHistogram(m_currentImage, m_currentFilePath);
    m_histogramDialog->updateHistogram(stats.bins, stats.totalPixels, stats.maxBinCount, stats.sourceTitle);
}

void MainWindow::onOpen()
{
    if (!maybeSaveBeforeProceed()) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("開啟影像"),
        QString(),
        tr("影像檔案 (*.png *.jpg *.jpeg *.bmp);;所有檔案 (*.*)")
        );

    if (fileName.isEmpty()) {
        return;
    }

    QImage loadedImage(fileName);
    if (loadedImage.isNull()) {
        QMessageBox::warning(this, tr("開啟失敗"), tr("無法讀取所選的影像檔案。"));
        return;
    }

    m_originalImage = loadedImage;
    m_currentImage = loadedImage;
    m_currentFilePath = fileName;
    m_isModified = false;
    m_hasLockedPixel = false;

    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    m_pixelInfoLabel->setText(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"));
    statusBar()->showMessage(tr("已載入：%1").arg(fileName));
}

void MainWindow::onSave()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString fileName = QFileDialog::getSaveFileName(
        this,
        tr("儲存影像"),
        QString(),
        tr("PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)")
        );

    if (fileName.isEmpty()) {
        return;
    }

    if (!m_currentImage.save(fileName)) {
        QMessageBox::warning(this, tr("儲存失敗"), tr("無法儲存影像至指定路徑。"));
        return;
    }

    m_isModified = false;
    updateActionStates();
    statusBar()->showMessage(tr("已儲存：%1").arg(fileName));
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onFlipHorizontal()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_currentImage = m_currentImage.flipped(Qt::Horizontal);
    m_isModified = true;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已套用水平鏡射"));
}

void MainWindow::onFlipVertical()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_currentImage = m_currentImage.flipped(Qt::Vertical);
    m_isModified = true;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已套用垂直鏡射"));
}

void MainWindow::onFlipBoth()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_currentImage = m_currentImage.flipped(Qt::Horizontal | Qt::Vertical);
    m_isModified = true;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已套用雙向鏡射"));
}

void MainWindow::onRotateClockwise90()
{
    if (m_currentImage.isNull()) {
        return;
    }

    QTransform transform;
    transform.rotate(90.0);
    m_currentImage = m_currentImage.transformed(transform, Qt::SmoothTransformation);
    m_isModified = true;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已順時針旋轉 90°"));
}

void MainWindow::onGrayscale()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_currentImage = m_currentImage.convertToFormat(QImage::Format_Grayscale8);
    m_isModified = true;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已套用灰階轉換"));
}

void MainWindow::onResetImage()
{
    if (m_originalImage.isNull()) {
        return;
    }

    m_currentImage = m_originalImage;
    m_isModified = false;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
    statusBar()->showMessage(tr("已還原至原始影像"));
}

void MainWindow::onHistogram()
{
    if (m_currentImage.isNull()) {
        return;
    }

    if (m_histogramDialog == nullptr) {
        m_histogramDialog = new HistogramDialog(this);
    }

    syncHistogramDialog();
    m_histogramDialog->show();
    m_histogramDialog->raise();
    m_histogramDialog->activateWindow();
}

void MainWindow::onToggleCustomOrigin(bool checked)
{
    m_useCustomOrigin = checked;
    m_hasLockedPixel = false;
    updateCanvasPixmap();
    m_pixelInfoLabel->setText(tr("影像外 | 像素：(—, —) | RGB：(—, —, —)"));
    statusBar()->showMessage(
        checked
            ? tr("顯示原點已切換為 (%1, %2)").arg(m_customOrigin.x()).arg(m_customOrigin.y())
            : tr("顯示原點已恢復為置中對齊")
        );
}
