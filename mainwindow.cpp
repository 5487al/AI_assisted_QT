#include "MainWindow.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPixmap>
#include <QPainter>
#include <QVBoxLayout>
#include <QTransform>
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
        setMinimumSize(760, 320);
    }

    void setStats(const std::array<int, 256> &bins,
                  int totalPixels,
                  int maxCount,
                  const QString &title,
                  const QImage &sourceImage)
    {
        m_bins = bins;
        m_totalPixels = totalPixels;
        m_maxCount = maxCount;
        m_title = title;
        m_previewImage = sourceImage.isNull()
                             ? QImage()
                             : sourceImage.convertToFormat(QImage::Format_Grayscale8);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(rect(), Qt::white);

        // 1. 小尺寸影像（如 3x2 測試圖 A / 2x2 測試圖 B）在左側顯示像素網格
        int histLeft = 68;
        const bool showGrid = !m_previewImage.isNull()
                              && m_previewImage.width() <= 16
                              && m_previewImage.height() <= 16;

        if (showGrid) {
            const int cols = m_previewImage.width();
            const int rows = m_previewImage.height();
            const int cellSize = std::clamp(
                std::min((width() / 4) / std::max(1, cols),
                         (height() - 110) / std::max(1, rows)),
                44,
                84
                );
            const int gridW = cols * cellSize;
            const int gridH = rows * cellSize;
            const int gridX = 28;
            const int gridY = std::max(36, (height() - gridH) / 2 - 12);

            QFont gridFont = painter.font();
            gridFont.setBold(true);
            gridFont.setPointSize(std::clamp(cellSize / 3, 11, 18));
            painter.setFont(gridFont);

            for (int y = 0; y < rows; ++y) {
                const uchar *row = m_previewImage.constScanLine(y);
                for (int x = 0; x < cols; ++x) {
                    const int g = static_cast<int>(row[x]);
                    const QRect cell(gridX + x * cellSize, gridY + y * cellSize, cellSize, cellSize);
                    painter.fillRect(cell, QColor(g, g, g));
                    painter.setPen(QColor(220, 220, 220));
                    painter.drawRect(cell);

                    painter.setPen(g < 128 ? Qt::white : QColor(45, 50, 55));
                    painter.drawText(cell, Qt::AlignCenter, QString::number(g));
                }
            }

            QFont labelFont = painter.font();
            labelFont.setBold(false);
            labelFont.setPointSize(11);
            painter.setFont(labelFont);
            painter.setPen(QColor(60, 65, 70));
            const QString shortName = m_title.isEmpty()
                                          ? tr("測試圖")
                                          : QFileInfo(m_title).fileName();
            painter.drawText(QRect(gridX, gridY + gridH + 10, std::max(gridW + 40, 180), 26),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             tr("%1 (%2×%3)").arg(shortName).arg(cols).arg(rows));

            histLeft = gridX + gridW + 96;
        }

        // 2. 右側：寬敞的 L 型座標軸與直方圖
        const int marginRight = 36;
        const int marginTop = 48;
        const int marginBottom = 60;
        const QRect plotRect(
            histLeft,
            marginTop,
            std::max(180, width() - histLeft - marginRight),
            std::max(90, height() - marginTop - marginBottom)
            );

        QFont axisFont = painter.font();
        axisFont.setBold(false);
        axisFont.setPointSize(10);
        painter.setFont(axisFont);

        painter.setPen(QColor(70, 75, 80));
        painter.drawText(QRect(histLeft - 24, 10, 140, 26),
                         Qt::AlignLeft | Qt::AlignVCenter, tr("像素數"));

        // 僅繪製左軸與底軸
        painter.drawLine(plotRect.topLeft(), plotRect.bottomLeft());
        painter.drawLine(plotRect.bottomLeft(), plotRect.bottomRight());

        if (m_totalPixels <= 0 || m_maxCount <= 0) {
            painter.drawText(plotRect, Qt::AlignCenter, tr("無可統計的像素資料"));
            return;
        }

        // Y 軸刻度：小計數顯示整數刻度，大計數顯示精簡刻度避免重疊
        const int tickStep = (m_maxCount <= 6) ? 1 : std::max(1, m_maxCount / 4);
        for (int v = 0; v <= m_maxCount; v += tickStep) {
            const double ratio = static_cast<double>(v) / static_cast<double>(m_maxCount);
            const int y = plotRect.bottom()
                          - static_cast<int>(std::round(ratio * static_cast<double>(plotRect.height() - 4)));
            painter.setPen(QColor(70, 75, 80));
            painter.drawLine(plotRect.left() - 5, y, plotRect.left(), y);
            painter.drawText(QRect(histLeft - 64, y - 11, 56, 22),
                             Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(v));
        }

        // X 軸映射：讓 0、64、128、255 落在直方圖區間內且端點柱不被裁切
        const int innerLeft = plotRect.left() + 8;
        const int innerWidth = std::max(1, plotRect.width() - 24);
        auto binX = [&](int bin) -> int {
            const double ratio = static_cast<double>(bin) / 255.0;
            return innerLeft + static_cast<int>(std::round(ratio * static_cast<double>(innerWidth)));
        };

        const int barWidth = showGrid
                                 ? 10
                                 : std::clamp(plotRect.width() / 256, 2, 6);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(19, 118, 108));

        for (int i = 0; i < 256; ++i) {
            const int count = m_bins[static_cast<size_t>(i)];
            if (count <= 0) {
                continue;
            }

            const double ratio = static_cast<double>(count) / static_cast<double>(m_maxCount);
            const int barHeight = std::max(
                2,
                static_cast<int>(std::round(ratio * static_cast<double>(plotRect.height() - 4)))
                );
            const int x = binX(i) - (barWidth / 2);
            const int y = plotRect.bottom() - barHeight;
            painter.drawRect(x, y, barWidth, barHeight);
        }

        // X 軸刻度對齊 0, 64, 128, 255
        painter.setPen(QColor(70, 75, 80));
        for (int tick : {0, 64, 128, 255}) {
            const int x = binX(tick);
            painter.drawLine(x, plotRect.bottom(), x, plotRect.bottom() + 5);
            painter.drawText(QRect(x - 28, plotRect.bottom() + 8, 56, 22),
                             Qt::AlignHCenter | Qt::AlignTop,
                             QString::number(tick));
        }

        painter.drawText(QRect(plotRect.right() - 120, plotRect.bottom() + 30, 120, 24),
                         Qt::AlignRight | Qt::AlignVCenter,
                         tr("灰階值"));
    }

private:
    std::array<int, 256> m_bins{};
    int m_totalPixels = 0;
    int m_maxCount = 0;
    QString m_title;
    QImage m_previewImage;
};

} // namespace

class HistogramDialog : public QDialog
{
public:
    explicit HistogramDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(tr("灰階直方圖"));
        resize(920, 380);

        auto *layout = new QVBoxLayout(this);
        m_view = new HistogramViewWidget(this);
        layout->addWidget(m_view);
    }

    void updateHistogram(const std::array<int, 256> &bins,
                         int totalPixels,
                         int maxCount,
                         const QString &title,
                         const QImage &sourceImage)
    {
        m_view->setStats(bins, totalPixels, maxCount, title, sourceImage);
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
    setCentralWidget(m_canvasLabel);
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

    m_canvasLabel->setPixmap(
        QPixmap::fromImage(m_currentImage).scaled(
            targetSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );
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
    m_histogramDialog->updateHistogram(
        stats.bins,
        stats.totalPixels,
        stats.maxBinCount,
        stats.sourceTitle,
        m_currentImage
        );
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

    updateCanvasPixmap();
    updateActionStates();
    syncHistogramDialog();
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
