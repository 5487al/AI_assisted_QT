#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QMenu>
#include <QToolBar>
#include <QLabel>
#include <QImage>
#include <QResizeEvent>
#include <QCloseEvent>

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

private:
    void setupCentralCanvas();
    void updateCanvasPixmap();
    void updateActionStates();
    bool maybeSaveBeforeProceed();
    void createActions();
    void createMenus();
    void createToolBars();

    // 影像資料與修改狀態
    QLabel *m_canvasLabel = nullptr;
    QImage m_originalImage;
    QImage m_currentImage;
    bool m_isModified = false;

    // 選單
    QMenu *m_fileMenu = nullptr;
    QMenu *m_imageMenu = nullptr;
    QMenu *m_editMenu = nullptr;

    // 工具列
    QToolBar *m_mainToolBar = nullptr;

    // 核心與擴充 QAction
    QAction *m_openAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_exitAction = nullptr;

    QAction *m_flipHAction = nullptr;
    QAction *m_flipVAction = nullptr;
    QAction *m_flipBothAction = nullptr;
    QAction *m_rotate90Action = nullptr;
    QAction *m_grayscaleAction = nullptr;
    QAction *m_resetAction = nullptr;
};

#endif // MAINWINDOW_H