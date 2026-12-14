#include "MainWindow.h"

#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QTransform>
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
    // 防止高解析度 QPixmap 撐大 QLabel 導致視窗無法往小縮放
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
    // File actions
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

    // Image actions（鏡射、旋轉、灰階）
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

    // Edit actions（還原原圖）
    m_resetAction = new QAction(tr("&Reset to Original"), this);
    m_resetAction->setStatusTip(tr("還原至開啟時的原始影像"));
    m_resetAction->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    connect(m_resetAction, &QAction::triggered, this, &MainWindow::onResetImage);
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
    m_mainToolBar->addAction(m_resetAction);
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
        return; // 取消開檔，維持原狀
    }

    QImage loadedImage(fileName);
    if (loadedImage.isNull()) {
        QMessageBox::warning(this, tr("開啟失敗"), tr("無法讀取所選的影像檔案。"));
        return; // 無效檔案報錯，維持原狀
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
    if (!m_currentImage.isNull() == false) {
        return;
    }

    const QString fileName = QFileDialog::getSaveFileName(
        this,
        tr("儲存影像"),
        QString(),
        tr("PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)")
        );

    if (fileName.isEmpty()) {
        return; // 取消存檔，不寫入
    }

    if (!m_currentImage.save(fileName)) {
        QMessageBox::warning(this, tr("儲存失敗"), tr("無法儲存影像至指定路徑。"));
        return; // 寫入失敗跳出提示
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
    statusBar()->showMessage(tr("已還原至原始影像"));
}