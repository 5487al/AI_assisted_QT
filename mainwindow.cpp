#include "MainWindow.h"

#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QKeySequence>
#include <QStyle>
#include <QSizePolicy>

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
    // 防止高解析度影像撐大 QLabel 導致視窗無法往小縮放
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
    m_grayscaleAction->setEnabled(hasImage);
    m_resetAction->setEnabled(hasImage && m_isModified);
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
        // 若使用者在存檔對話方塊按取消或存檔失敗，仍視為未完成儲存
        return !m_isModified;
    }
    if (choice == QMessageBox::Cancel) {
        return false;
    }

    return true; // Discard（捨棄未存檔變更）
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
    // Open QAction
    m_openAction = new QAction(tr("&Open..."), this);
    m_openAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));
    m_openAction->setStatusTip(tr("開啟影像檔案"));
    m_openAction->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpen);

    // Save QAction
    m_saveAction = new QAction(tr("&Save..."), this);
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
    m_saveAction->setStatusTip(tr("儲存目前影像"));
    m_saveAction->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);

    // Exit QAction
    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_exitAction->setStatusTip(tr("離開應用程式"));
    m_exitAction->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);

    // Image 選單：灰階轉換
    m_grayscaleAction = new QAction(tr("&Grayscale"), this);
    m_grayscaleAction->setStatusTip(tr("將目前影像轉換為灰階"));
    connect(m_grayscaleAction, &QAction::triggered, this, &MainWindow::onGrayscale);

    // Edit 選單：還原原圖
    m_resetAction = new QAction(tr("&Reset to Original"), this);
    m_resetAction->setStatusTip(tr("還原至開啟時的原始影像"));
    connect(m_resetAction, &QAction::triggered, this, &MainWindow::onResetImage);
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
    m_imageMenu->addAction(m_grayscaleAction);

    // Edit 選單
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
    m_mainToolBar->addAction(m_exitAction);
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
        return; // 取消選檔，維持原本狀態
    }

    QImage loadedImage(fileName);
    if (loadedImage.isNull()) {
        QMessageBox::warning(this, tr("開啟失敗"), tr("無法讀取所選的影像檔案。"));
        return; // 無效檔案報錯，維持原本影像與狀態
    }

    m_originalImage = loadedImage;
    m_currentImage = loadedImage;
    m_isModified = false;

    updateCanvasPixmap();
    updateActionStates();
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

void MainWindow::onGrayscale()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_currentImage = m_currentImage.convertToFormat(QImage::Format_Grayscale8);
    m_isModified = true;

    updateCanvasPixmap();
    updateActionStates();
    statusBar()->showMessage(tr("已套用灰階轉換（尚未儲存）"));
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
    statusBar()->showMessage(tr("已還原至原始影像"));
}