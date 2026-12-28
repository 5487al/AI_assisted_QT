#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <array>
#include <QMainWindow>
#include <QAction>
#include <QMenu>
#include <QToolBar>
#include <QLabel>
#include <QImage>
#include <QDialog>
#include <QPoint>
#include <QRect>
#include <QEvent>
#include <QResizeEvent>
#include <QCloseEvent>

class HistogramDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onOpen();
    void onSave();
    void onExit();

    void onFlipHorizontal();
    void onFlipVertical();
    void onFlipBoth();
    void onRotateClockwise90();
    void onGrayscale();
    void onResetImage();
    void onHistogram();
    void onToggleCustomOrigin(bool checked);

private:
    struct HistogramStats {
        std::array<int, 256> bins{};
        int totalPixels = 0;
        int maxBinCount = 0;
        QString sourceTitle;
    };

    void setupCentralCanvas();
    void setupStatusBarWidgets();
    void updateCanvasPixmap();
    QRect currentDisplayedImageRect() const;
    bool mapWidgetPosToImagePixel(const QPoint &widgetPos, QPoint &outImagePos) const;
    void updatePixelInfoAt(const QPoint &widgetPos, bool isClick);

    void updateActionStates();
    bool maybeSaveBeforeProceed();
    void createActions();
    void createMenus();
    void createToolBars();

    HistogramStats computeHistogram(const QImage &image, const QString &sourceTitle) const;
    void syncHistogramDialog();

    QLabel *m_canvasLabel = nullptr;
    QLabel *m_canvasPosLabel = nullptr;
    QLabel *m_pixelInfoLabel = nullptr;
    QImage m_originalImage;
    QImage m_currentImage;
    QString m_currentFilePath;
    bool m_isModified = false;
    bool m_hasLockedPixel = false;
    QPoint m_lockedPixelPos;

    // 活動三 (3) 對齊測試用：預設關閉（走 KeepAspectRatio 置中），勾選後以 m_customOrigin 為顯示原點
    bool m_useCustomOrigin = false;
    QPoint m_customOrigin{30, 10};

    QMenu *m_fileMenu = nullptr;
    QMenu *m_imageMenu = nullptr;
    QMenu *m_editMenu = nullptr;

    QToolBar *m_mainToolBar = nullptr;

    QAction *m_openAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_exitAction = nullptr;

    QAction *m_flipHAction = nullptr;
    QAction *m_flipVAction = nullptr;
    QAction *m_flipBothAction = nullptr;
    QAction *m_rotate90Action = nullptr;
    QAction *m_grayscaleAction = nullptr;
    QAction *m_resetAction = nullptr;
    QAction *m_histogramAction = nullptr;
    QAction *m_customOriginAction = nullptr;

    HistogramDialog *m_histogramDialog = nullptr;
};

#endif // MAINWINDOW_H
