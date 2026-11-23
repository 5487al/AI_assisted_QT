#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QMenu>
#include <QToolBar>
#include <QLabel>
#include <QImage>
#include <QResizeEvent>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onOpen();
    void onSave();
    void onExit();

private:
    void setupCentralCanvas();
    void updateCanvasPixmap();
    void createActions();
    void createMenus();
    void createToolBars();

    // 影像預覽畫布
    QLabel *m_canvasLabel = nullptr;
    QImage m_currentImage;

    // 選單
    QMenu *m_fileMenu = nullptr;
    QMenu *m_imageMenu = nullptr;
    QMenu *m_editMenu = nullptr;

    // 工具列
    QToolBar *m_mainToolBar = nullptr;

    // 核心 QAction
    QAction *m_openAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_exitAction = nullptr;
};

#endif // MAINWINDOW_H