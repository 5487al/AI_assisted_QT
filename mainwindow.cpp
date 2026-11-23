#include "MainWindow.h"

#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QKeySequence>
#include <QIcon>
#include <QStyle>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Qt 影像處理主視窗"));
    resize(960, 640);

    setupCentralCanvas();
    createActions();
    createMenus();
    createToolBars();

    statusBar()->showMessage(tr("就緒"));
}

void MainWindow::setupCentralCanvas()
{
    m_canvasLabel = new QLabel(this);
    m_canvasLabel->setAlignment(Qt::AlignCenter);
    m_canvasLabel->setText(tr("請由 File -> Open 載入影像"));
    setCentralWidget(m_canvasLabel);
}

void MainWindow::updateCanvasPixmap()
{
    if (m_currentImage.isNull() || m_canvasLabel == nullptr) {
        return;
    }

    m_canvasLabel->setPixmap(
        QPixmap::fromImage(m_currentImage).scaled(
            m_canvasLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateCanvasPixmap();
}

void MainWindow::createActions()
{
    // Open QAction
    m_openAction = new QAction(tr("&Open..."), this);
    m_openAction->setShortcut(QKeySequence::Open); // Ctrl+O / Cmd+O
    m_openAction->setStatusTip(tr("開啟影像檔案"));
    m_openAction->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpen);

    // Save QAction
    m_saveAction = new QAction(tr("&Save..."), this);
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S)); // Ctrl+S
    m_saveAction->setStatusTip(tr("儲存目前影像"));
    m_saveAction->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    m_saveAction->setEnabled(false); // 尚未載入影像前先停用
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);

    // Exit QAction
    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcut(QKeySequence::Quit); // Ctrl+Q / Cmd+Q
    m_exitAction->setStatusTip(tr("離開應用程式"));
    m_exitAction->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);
}

void MainWindow::createMenus()
{
    // File 選單
    m_fileMenu = menuBar()->addMenu(tr("&File"));
    m_fileMenu->addAction(m_openAction);
    m_fileMenu->addAction(m_saveAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_exitAction);

    // Image 選單
    m_imageMenu = menuBar()->addMenu(tr("&Image"));

    // Edit 選單
    m_editMenu = menuBar()->addMenu(tr("&Edit"));
}

void MainWindow::createToolBars()
{
    m_mainToolBar = addToolBar(tr("Main ToolBar"));
    m_mainToolBar->setObjectName("MainToolBar");
    m_mainToolBar->addAction(m_openAction);
    m_mainToolBar->addAction(m_saveAction);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_exitAction);
}

void MainWindow::onOpen()
{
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

    m_currentImage = loadedImage;
    updateCanvasPixmap();
    m_saveAction->setEnabled(true);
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

    statusBar()->showMessage(tr("已儲存：%1").arg(fileName));
}

void MainWindow::onExit()
{
    close();
}