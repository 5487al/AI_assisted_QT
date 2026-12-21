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

private:
    struct HistogramStats {
        std::array<int, 256> bins{};
        int totalPixels = 0;
        int maxBinCount = 0;
        QString sourceTitle;
    };

    void setupCentralCanvas();
    void updateCanvasPixmap();
    void updateActionStates();
    bool maybeSaveBeforeProceed();
    void createActions();
    void createMenus();
    void createToolBars();

    HistogramStats computeHistogram(const QImage &image, const QString &sourceTitle) const;
    void syncHistogramDialog();

    QLabel *m_canvasLabel = nullptr;
    QImage m_originalImage;
    QImage m_currentImage;
    QString m_currentFilePath;
    bool m_isModified = false;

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

    HistogramDialog *m_histogramDialog = nullptr;
};

#endif // MAINWINDOW_H
