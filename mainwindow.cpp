#include "mainwindow.h"

#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QWheelEvent>
#include <QTransform>
#include <QFileInfo>
#include <QPainter>
#include <QIcon>
#include <QKeySequence>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi(this);
    setWindowTitle("Qt 影像處理主視窗");
    resize(1024, 720);

    setupCanvasAndActions();
    setImageActionsEnabled(false);
}

QIcon MainWindow::loadActionIcon(const QString &resourcePath, QStyle::StandardPixmap fallbackIcon) const
{
    QIcon icon(resourcePath);
    if (!icon.isNull()) {
        return icon;
    }
    return style()->standardIcon(fallbackIcon);
}

void MainWindow::setupCanvasAndActions()
{
    // 1. 中央檢視區（CentralWidget）：放入 QGraphicsView 支援放大縮小與左右/上下平移
    if (!centralwidget->layout()) {
        auto *layout = new QVBoxLayout(centralwidget);
        layout->setContentsMargins(0, 0, 0, 0);
    }

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, centralwidget);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform, true);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag);
    m_view->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_view->setBackgroundBrush(QColor(42, 44, 48));
    centralwidget->layout()->addWidget(m_view);

    // 2. 建立 File / Image / Edit 所需的 QAction（套用 Icon 與 Shortcut）
    m_openImageAction = new QAction(
        loadActionIcon(":/images/open.png", QStyle::SP_DialogOpenButton),
        "Open Image",
        this
        );
    m_openImageAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));

    m_saveAction = new QAction(
        loadActionIcon(":/images/save.png", QStyle::SP_DialogSaveButton),
        "Save",
        this
        );
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));

    m_saveAsAction = new QAction(
        loadActionIcon(":/images/asave.png", QStyle::SP_DialogSaveButton),
        "Save As...",
        this
        );
    m_saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));

    m_exitAction = new QAction(
        loadActionIcon(":/images/exit.png", QStyle::SP_TitleBarCloseButton),
        "Exit",
        this
        );
    m_exitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));

    m_rotateLeftAction = new QAction("Rotate Left 90°", this);
    m_rotateLeftAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));

    m_rotateRightAction = new QAction("Rotate Right 90°", this);
    m_rotateRightAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_R));

    m_zoomInAction = new QAction("Zoom In", this);
    m_zoomInAction->setShortcut(QKeySequence::ZoomIn);

    m_zoomOutAction = new QAction("Zoom Out", this);
    m_zoomOutAction->setShortcut(QKeySequence::ZoomOut);

    m_resetViewAction = new QAction("Reset View", this);
    m_resetViewAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));

    m_undoAction = new QAction(
        loadActionIcon(":/images/undo.png", QStyle::SP_ArrowBack),
        "Undo",
        this
        );
    m_undoAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));

    m_cutAction = new QAction(
        loadActionIcon(":/images/cut.png", QStyle::SP_TrashIcon),
        "Cut",
        this
        );
    m_cutAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_X));

    m_copyAction = new QAction(
        loadActionIcon(":/images/copy.png", QStyle::SP_FileIcon),
        "Copy",
        this
        );
    m_copyAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_C));

    m_pasteAction = new QAction(
        loadActionIcon(":/images/paste.png", QStyle::SP_FileDialogContentsView),
        "Paste",
        this
        );
    m_pasteAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_V));

    // 3. 建立 MenuBar（File / Image / Edit）
    menubar->clear();
    QMenu *fileMenu = menubar->addMenu("&File");
    fileMenu->addAction(m_openImageAction);
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);

    QMenu *imageMenu = menubar->addMenu("&Image");
    imageMenu->addAction(m_rotateLeftAction);
    imageMenu->addAction(m_rotateRightAction);
    imageMenu->addSeparator();
    imageMenu->addAction(m_zoomInAction);
    imageMenu->addAction(m_zoomOutAction);
    imageMenu->addAction(m_resetViewAction);

    QMenu *editMenu = menubar->addMenu("&Edit");
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);

    // 4. 建立 ToolBar（Open Image 與 File Menu 共用同一個 QAction）
    QToolBar *fileToolBar = addToolBar("File ToolBar");
    fileToolBar->setMovable(false);
    fileToolBar->addAction(m_openImageAction);
    fileToolBar->addAction(m_saveAction);
    fileToolBar->addAction(m_saveAsAction);

    addToolBarBreak(Qt::TopToolBarArea);

    QToolBar *imageEditToolBar = addToolBar("Image & Edit ToolBar");
    imageEditToolBar->setMovable(false);
    imageEditToolBar->addAction(m_rotateLeftAction);
    imageEditToolBar->addAction(m_rotateRightAction);
    imageEditToolBar->addSeparator();
    imageEditToolBar->addAction(m_zoomInAction);
    imageEditToolBar->addAction(m_zoomOutAction);
    imageEditToolBar->addAction(m_resetViewAction);
    imageEditToolBar->addSeparator();
    imageEditToolBar->addAction(m_undoAction);
    imageEditToolBar->addAction(m_cutAction);
    imageEditToolBar->addAction(m_copyAction);
    imageEditToolBar->addAction(m_pasteAction);

    // 5. 狀態列
    m_statusLabel = new QLabel("請點選 Open Image 開啟影像（左鍵拖曳平移、滾輪縮放）", this);
    statusbar->addWidget(m_statusLabel);

    // 6. 連接訊號與槽
    connect(m_openImageAction, &QAction::triggered, this, &MainWindow::onOpenImage);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::onSaveAs);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);

    connect(m_rotateLeftAction, &QAction::triggered, this, &MainWindow::onRotateLeft);
    connect(m_rotateRightAction, &QAction::triggered, this, &MainWindow::onRotateRight);
    connect(m_zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    connect(m_zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    connect(m_resetViewAction, &QAction::triggered, this, &MainWindow::onResetView);

    connect(m_undoAction, &QAction::triggered, this, [this]() {
        statusbar->showMessage("Undo 動作已觸發", 2000);
    });
    connect(m_cutAction, &QAction::triggered, this, [this]() {
        statusbar->showMessage("Cut 動作已觸發", 2000);
    });
    connect(m_copyAction, &QAction::triggered, this, [this]() {
        statusbar->showMessage("Copy 動作已觸發", 2000);
    });
    connect(m_pasteAction, &QAction::triggered, this, [this]() {
        statusbar->showMessage("Paste 動作已觸發", 2000);
    });
}

void MainWindow::setImageActionsEnabled(bool enabled)
{
    m_saveAction->setEnabled(enabled);
    m_saveAsAction->setEnabled(enabled);
    m_rotateLeftAction->setEnabled(enabled);
    m_rotateRightAction->setEnabled(enabled);
    m_zoomInAction->setEnabled(enabled);
    m_zoomOutAction->setEnabled(enabled);
    m_resetViewAction->setEnabled(enabled);
}

void MainWindow::refreshScenePixmap(bool fitAfterUpdate)
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_scene->clear();
    m_pixmapItem = m_scene->addPixmap(QPixmap::fromImage(m_currentImage));
    m_scene->setSceneRect(m_currentImage.rect());

    if (fitAfterUpdate) {
        onResetView();
    } else {
        updateStatusBar();
    }
}

void MainWindow::onOpenImage()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Image",
        QString(),
        "影像檔案 (*.png *.jpg *.jpeg *.bmp *.webp);;所有檔案 (*.*)"
        );

    if (filePath.isEmpty()) {
        return;
    }

    QImage loaded(filePath);
    if (loaded.isNull()) {
        QMessageBox::warning(this, "開啟失敗", "無法載入影像檔案。");
        return;
    }

    m_currentImage = loaded;
    m_currentFilePath = filePath;
    setImageActionsEnabled(true);
    refreshScenePixmap(true);
    statusbar->showMessage("已開啟：" + filePath, 3000);
}

void MainWindow::onSave()
{
    if (m_currentImage.isNull()) {
        return;
    }

    if (m_currentFilePath.isEmpty()) {
        onSaveAs();
        return;
    }

    if (m_currentImage.save(m_currentFilePath)) {
        statusbar->showMessage("已儲存 (Ctrl+S)：" + m_currentFilePath, 3000);
    } else {
        QMessageBox::warning(this, "儲存失敗", "無法儲存檔案，請改用 Save As...。");
    }
}

void MainWindow::onSaveAs()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString savePath = QFileDialog::getSaveFileName(
        this,
        "Save Image As",
        m_currentFilePath,
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)"
        );

    if (savePath.isEmpty()) {
        return;
    }

    if (m_currentImage.save(savePath)) {
        m_currentFilePath = savePath;
        updateStatusBar();
        statusbar->showMessage("已另存新檔：" + savePath, 3000);
    } else {
        QMessageBox::warning(this, "儲存失敗", "無法寫入指定路徑。");
    }
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onRotateLeft()
{
    if (m_currentImage.isNull()) {
        return;
    }

    QTransform transform;
    transform.rotate(-90.0);
    m_currentImage = m_currentImage.transformed(transform, Qt::SmoothTransformation);
    refreshScenePixmap(true);
    statusbar->showMessage("已向左旋轉 90 度", 2000);
}

void MainWindow::onRotateRight()
{
    if (m_currentImage.isNull()) {
        return;
    }

    QTransform transform;
    transform.rotate(90.0);
    m_currentImage = m_currentImage.transformed(transform, Qt::SmoothTransformation);
    refreshScenePixmap(true);
    statusbar->showMessage("已向右旋轉 90 度", 2000);
}

void MainWindow::onZoomIn()
{
    applyScale(1.25);
}

void MainWindow::onZoomOut()
{
    applyScale(0.8);
}

void MainWindow::onResetView()
{
    if (!m_pixmapItem) {
        return;
    }

    m_view->resetTransform();
    m_view->fitInView(m_pixmapItem, Qt::KeepAspectRatio);
    m_scaleFactor = m_view->transform().m11();
    updateStatusBar();
}

void MainWindow::applyScale(double factor)
{
    if (!m_pixmapItem) {
        return;
    }

    const double nextScale = m_scaleFactor * factor;
    if (nextScale < 0.05 || nextScale > 25.0) {
        return;
    }

    m_view->scale(factor, factor);
    m_scaleFactor = nextScale;
    updateStatusBar();
}

void MainWindow::wheelEvent(QWheelEvent *event)
{
    if (m_pixmapItem && m_view && m_view->underMouse()) {
        if (event->angleDelta().y() > 0) {
            onZoomIn();
            event->accept();
            return;
        } else if (event->angleDelta().y() < 0) {
            onZoomOut();
            event->accept();
            return;
        }
    }
    QMainWindow::wheelEvent(event);
}

void MainWindow::updateStatusBar()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QFileInfo info(m_currentFilePath);
    const int percent = qRound(m_scaleFactor * 100.0);
    m_statusLabel->setText(
        QString("檔案：%1  |  %2 x %3  |  縮放：%4%  （左鍵拖曳平移，滾輪縮放）")
            .arg(info.fileName())
            .arg(m_currentImage.width())
            .arg(m_currentImage.height())
            .arg(percent)
        );
}