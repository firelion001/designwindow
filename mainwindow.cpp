#include "mainwindow.h"

#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QWheelEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QCloseEvent>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QUuid>
#include <QPainter>
#include <QIcon>
#include <QKeySequence>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi(this);
    setAcceptDrops(true);
    resize(1060, 720);

    // 建立可重用的幾何轉換子視窗（避免重複 new）
    gWin = new ImageTransform();

    setupCanvas();
    createActions();
    createMenus();
    createToolBars();
    connectSignals();

    setHasImageState(false);
    updateWindowTitle();
}

QIcon MainWindow::loadActionIcon(const QString &resourcePath, QStyle::StandardPixmap fallbackIcon) const
{
    QIcon icon(resourcePath);
    if (!icon.isNull()) {
        return icon;
    }
    return style()->standardIcon(fallbackIcon);
}

void MainWindow::setupCanvas()
{
    if (!centralwidget->layout()) {
        auto *rootLayout = new QVBoxLayout(centralwidget);
        rootLayout->setContentsMargins(6, 6, 6, 6);
    }

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, centralwidget);
    m_view->setAcceptDrops(true);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform, true);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag);
    m_view->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_view->setBackgroundBrush(QColor(40, 42, 46));
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    centralwidget->layout()->addWidget(m_view);

    m_statusLabel = new QLabel("尚未開啟影像：請點選「開啟影像」或拖曳圖片檔案（支援 PNG / JPG / BMP / HEIF）", this);
    statusbar->addWidget(m_statusLabel);
}

void MainWindow::createActions()
{
    m_openImageAction = new QAction(
        loadActionIcon(":/images/open.png", QStyle::SP_DialogOpenButton),
        "開啟影像(&O)",
        this
        );
    m_openImageAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));
    m_openImageAction->setStatusTip("開啟 PNG、JPG、BMP 或 HEIF 影像檔案");

    m_closeImageAction = new QAction(
        loadActionIcon(":/images/close.png", QStyle::SP_DialogCloseButton),
        "關閉影像(&W)",
        this
        );
    m_closeImageAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_W));
    m_closeImageAction->setStatusTip("關閉目前影像並回到空白顯示區");

    m_saveAction = new QAction(
        loadActionIcon(":/images/save.png", QStyle::SP_DialogSaveButton),
        "儲存（覆蓋原檔）(&S)",
        this
        );
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
    m_saveAction->setStatusTip("安全寫入並覆蓋原檔案");

    m_saveAsAction = new QAction(
        loadActionIcon(":/images/asave.png", QStyle::SP_DriveFDIcon),
        "另存新檔...(&A)",
        this
        );
    m_saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    m_saveAsAction->setStatusTip("另存為新的影像檔案");

    // 共用幾何轉換 QAction（選單與工具列共用）
    m_geometryAction = new QAction(
        loadActionIcon(":/images/transform.png", QStyle::SP_BrowserReload),
        "幾何轉換(&G)",
        this
        );
    m_geometryAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    m_geometryAction->setStatusTip("開啟影像幾何轉換視窗（鏡射、旋轉與另存）");

    m_exitAction = new QAction(
        loadActionIcon(":/images/exit.png", QStyle::SP_TitleBarCloseButton),
        "結束程式(&Q)",
        this
        );
    m_exitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_exitAction->setStatusTip("結束程式");

    m_zoomInAction = new QAction("放大(&I)", this);
    m_zoomInAction->setShortcut(QKeySequence::ZoomIn);

    m_zoomOutAction = new QAction("縮小(&U)", this);
    m_zoomOutAction->setShortcut(QKeySequence::ZoomOut);

    m_resetViewAction = new QAction("重設檢視(&0)", this);
    m_resetViewAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));

    // 編輯區動作：明確標示尚未實作
    m_undoAction = new QAction(loadActionIcon(":/images/undo.png", QStyle::SP_ArrowBack), "復原（尚未實作）", this);
    m_cutAction = new QAction(loadActionIcon(":/images/cut.png", QStyle::SP_TrashIcon), "剪下（尚未實作）", this);
    m_copyAction = new QAction(loadActionIcon(":/images/copy.png", QStyle::SP_FileIcon), "複製（尚未實作）", this);
    m_pasteAction = new QAction(loadActionIcon(":/images/paste.png", QStyle::SP_FileDialogContentsView), "貼上（尚未實作）", this);
}

void MainWindow::createMenus()
{
    menubar->clear();

    QMenu *fileMenu = menubar->addMenu("檔案(&F)");
    fileMenu->addAction(m_openImageAction);
    fileMenu->addAction(m_closeImageAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);

    QMenu *editMenu = menubar->addMenu("編輯(&E)");
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);

    // 影像選單加入幾何轉換入口
    QMenu *imageMenu = menubar->addMenu("影像(&I)");
    imageMenu->addAction(m_geometryAction);
}

void MainWindow::createToolBars()
{
    QToolBar *fileToolBar = addToolBar("檔案工具列");
    fileToolBar->setMovable(false);
    fileToolBar->addAction(m_openImageAction);
    fileToolBar->addAction(m_closeImageAction);
    fileToolBar->addSeparator();
    fileToolBar->addAction(m_saveAction);
    fileToolBar->addAction(m_saveAsAction);
    fileToolBar->addSeparator();
    // 工具列共用同一個 geometryAction
    fileToolBar->addAction(m_geometryAction);

    addToolBarBreak(Qt::TopToolBarArea);

    QToolBar *editToolBar = addToolBar("編輯工具列");
    editToolBar->setMovable(false);
    editToolBar->addAction(m_undoAction);
    editToolBar->addAction(m_cutAction);
    editToolBar->addAction(m_copyAction);
    editToolBar->addAction(m_pasteAction);
}

void MainWindow::connectSignals()
{
    connect(m_openImageAction, &QAction::triggered, this, &MainWindow::onOpenImage);
    connect(m_closeImageAction, &QAction::triggered, this, &MainWindow::onCloseImage);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::onSaveAs);
    connect(m_geometryAction, &QAction::triggered, this, &MainWindow::showGeometryTransform);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);
    connect(m_exitAction, &QAction::triggered, gWin, &QWidget::close);

    connect(m_zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    connect(m_zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    connect(m_resetViewAction, &QAction::triggered, this, &MainWindow::onResetView);
    connect(m_view, &QWidget::customContextMenuRequested, this, &MainWindow::onShowContextMenu);

    connect(m_undoAction, &QAction::triggered, this, [this]() { onUnimplementedEditAction("復原"); });
    connect(m_cutAction, &QAction::triggered, this, [this]() { onUnimplementedEditAction("剪下"); });
    connect(m_copyAction, &QAction::triggered, this, [this]() { onUnimplementedEditAction("複製"); });
    connect(m_pasteAction, &QAction::triggered, this, [this]() { onUnimplementedEditAction("貼上"); });
}

void MainWindow::showGeometryTransform()
{
    // 未開圖時安全防呆提示
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, "尚未開啟影像", "請先開啟一張影像，再啟動幾何轉換視窗。");
        statusbar->showMessage("尚未開啟影像：無法開啟幾何轉換視窗", 2500);
        return;
    }

    // 透過 setImage 傳入當前圖片，初始化基準與控制項並顯示視窗
    gWin->setImage(m_currentImage);
    gWin->show();
    gWin->raise();
    gWin->activateWindow();
}

void MainWindow::setHasImageState(bool hasImage)
{
    m_closeImageAction->setEnabled(hasImage);
    m_saveAction->setEnabled(hasImage);
    m_saveAsAction->setEnabled(hasImage);
    m_geometryAction->setEnabled(hasImage);
    m_zoomInAction->setEnabled(hasImage);
    m_zoomOutAction->setEnabled(hasImage);
    m_resetViewAction->setEnabled(hasImage);

    if (!hasImage) {
        m_statusLabel->setText("尚未開啟影像：請點選「開啟影像」或拖曳圖片檔案（支援 PNG / JPG / BMP / HEIF）");
    }
}

void MainWindow::updateSceneWithImage(const QImage &img, bool fitView)
{
    if (img.isNull()) {
        m_scene->clear();
        m_pixmapItem = nullptr;
        m_scene->setSceneRect(QRectF());
        m_view->resetTransform();
        m_scaleFactor = 1.0;
        return;
    }

    m_scene->clear();
    m_pixmapItem = m_scene->addPixmap(QPixmap::fromImage(img));
    m_scene->setSceneRect(img.rect());

    if (fitView) {
        onResetView();
    } else {
        updateStatusBar();
    }
}

bool MainWindow::loadFile(const QString &filePath)
{
    if (filePath.isEmpty()) {
        return false;
    }

    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        QMessageBox::warning(this, "開啟失敗", "找不到指定的檔案。");
        statusbar->showMessage("開啟失敗：檔案不存在", 3000);
        return false;
    }

    QImage loaded(filePath);
    if (loaded.isNull()) {
        const QString suffix = info.suffix().toLower();
        QString msg = "檔案已損毀或不是支援的影像格式。";
        if (suffix == "heif" || suffix == "heic") {
            msg = "無法解碼 HEIF/HEIC 檔案（檔案損毀或缺少對應解碼外掛）。";
        }
        QMessageBox::warning(this, "開啟失敗", msg);
        statusbar->showMessage("開啟失敗：無效或不支援的影像檔案（已保留原畫面）", 3500);
        return false;
    }

    m_currentImage = loaded;
    m_currentFilePath = info.absoluteFilePath();

    setHasImageState(true);
    updateSceneWithImage(m_currentImage, true);
    updateWindowTitle();
    statusbar->showMessage("已開啟影像：" + m_currentFilePath, 3000);
    return true;
}

bool MainWindow::saveToFileSafe(const QString &targetPath, bool isSaveAs)
{
    if (m_currentImage.isNull() || targetPath.isEmpty()) {
        return false;
    }

    const QFileInfo targetInfo(targetPath);
    const QDir dir = targetInfo.absoluteDir();
    const QString tempFilePath = dir.filePath(
        QString(".tmp_%1_%2").arg(QUuid::createUuid().toString(QUuid::Id128), targetInfo.fileName())
        );

    if (!m_currentImage.save(tempFilePath)) {
        QFile::remove(tempFilePath);
        QMessageBox::warning(this, isSaveAs ? "另存新檔失敗" : "儲存失敗", "寫入影像檔時發生錯誤，原檔已保留。");
        return false;
    }

    const QFileInfo tempInfo(tempFilePath);
    if (!tempInfo.exists() || tempInfo.size() <= 0) {
        QFile::remove(tempFilePath);
        QMessageBox::warning(this, isSaveAs ? "另存新檔失敗" : "儲存失敗", "暫存影像檔驗證失敗，原檔已保留。");
        return false;
    }

    if (QFile::exists(targetPath) && !QFile::remove(targetPath)) {
        QFile::remove(tempFilePath);
        QMessageBox::warning(this, isSaveAs ? "另存新檔失敗" : "儲存失敗", "無法覆蓋目標檔案，原檔已保留。");
        return false;
    }

    if (!QFile::rename(tempFilePath, targetPath)) {
        QFile::remove(tempFilePath);
        QMessageBox::warning(this, isSaveAs ? "另存新檔失敗" : "儲存失敗", "無法完成檔案替換。");
        return false;
    }

    m_currentFilePath = targetInfo.absoluteFilePath();
    updateWindowTitle();
    updateStatusBar();
    statusbar->showMessage((isSaveAs ? "已另存新檔：" : "已儲存：") + m_currentFilePath, 3000);
    return true;
}

void MainWindow::onOpenImage()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "開啟影像",
        m_currentFilePath.isEmpty() ? QString() : QFileInfo(m_currentFilePath).absolutePath(),
        "支援的影像檔案 (*.png *.jpg *.jpeg *.bmp *.heif *.heic);;"
        "PNG 影像 (*.png);;"
        "JPEG 影像 (*.jpg *.jpeg);;"
        "BMP 影像 (*.bmp);;"
        "HEIF 影像 (*.heif *.heic);;"
        "所有檔案 (*.*)"
        );

    if (filePath.isEmpty()) {
        statusbar->showMessage("已取消選取檔案", 2000);
        return;
    }

    loadFile(filePath);
}

void MainWindow::onCloseImage()
{
    if (m_currentImage.isNull()) {
        return;
    }

    if (gWin && gWin->isVisible()) {
        gWin->close();
    }

    m_currentImage = QImage();
    m_currentFilePath.clear();

    updateSceneWithImage(QImage(), false);
    setHasImageState(false);
    updateWindowTitle();
    statusbar->showMessage("已關閉影像", 2500);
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
    saveToFileSafe(m_currentFilePath, false);
}

void MainWindow::onSaveAs()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString suggested = m_currentFilePath.isEmpty() ? QString("output.png") : m_currentFilePath;
    const QString savePath = QFileDialog::getSaveFileName(
        this,
        "另存新檔",
        suggested,
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)"
        );

    if (savePath.isEmpty()) {
        statusbar->showMessage("已取消另存新檔", 2000);
        return;
    }

    saveToFileSafe(savePath, true);
}

void MainWindow::onExit()
{
    close();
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
    const double next = m_scaleFactor * factor;
    if (next < 0.05 || next > 25.0) {
        return;
    }
    m_view->scale(factor, factor);
    m_scaleFactor = next;
    updateStatusBar();
}

void MainWindow::onShowContextMenu(const QPoint &pos)
{
    QMenu menu(this);
    if (m_currentImage.isNull()) {
        menu.addAction(m_openImageAction);
    } else {
        menu.addAction(m_geometryAction);
        menu.addSeparator();
        menu.addAction(m_zoomInAction);
        menu.addAction(m_zoomOutAction);
        menu.addAction(m_resetViewAction);
        menu.addSeparator();
        menu.addAction(m_saveAction);
        menu.addAction(m_saveAsAction);
        menu.addAction(m_closeImageAction);
    }
    menu.exec(m_view->viewport()->mapToGlobal(pos));
}

void MainWindow::onUnimplementedEditAction(const QString &actionName)
{
    const QString text = QString("「%1」功能尚未實作。").arg(actionName);
    statusbar->showMessage(text, 2500);
    QMessageBox::information(this, "尚未實作", text);
}

QString MainWindow::extractDroppedImagePath(const QDragEnterEvent *event) const
{
    if (!event || !event->mimeData() || !event->mimeData()->hasUrls()) {
        return QString();
    }

    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            const QString localPath = url.toLocalFile();
            if (!localPath.isEmpty()) {
                return localPath;
            }
        }
    }
    return QString();
}

QString MainWindow::extractDroppedImagePath(const QDropEvent *event) const
{
    if (!event || !event->mimeData() || !event->mimeData()->hasUrls()) {
        return QString();
    }

    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            const QString localPath = url.toLocalFile();
            if (!localPath.isEmpty()) {
                return localPath;
            }
        }
    }
    return QString();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!extractDroppedImagePath(event).isEmpty()) {
        event->acceptProposedAction();
        return;
    }
    event->ignore();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QString droppedPath = extractDroppedImagePath(event);
    if (droppedPath.isEmpty()) {
        event->ignore();
        return;
    }

    event->acceptProposedAction();
    loadFile(droppedPath);
}

void MainWindow::wheelEvent(QWheelEvent *event)
{
    if (m_pixmapItem && m_view && m_view->isVisible() && m_view->underMouse()) {
        if (event->angleDelta().y() > 0) {
            onZoomIn();
            event->accept();
            return;
        }
        if (event->angleDelta().y() < 0) {
            onZoomOut();
            event->accept();
            return;
        }
    }
    QMainWindow::wheelEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (gWin) {
        gWin->close();
        delete gWin;
        gWin = nullptr;
    }
    event->accept();
}

void MainWindow::updateWindowTitle()
{
    if (m_currentImage.isNull()) {
        setWindowTitle("Qt 影像處理主視窗");
        return;
    }

    const QString fileName = m_currentFilePath.isEmpty()
                                 ? QString("未命名影像")
                                 : QFileInfo(m_currentFilePath).fileName();
    setWindowTitle(QString("Qt 影像處理主視窗 - %1").arg(fileName));
}

void MainWindow::updateStatusBar()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString fileName = m_currentFilePath.isEmpty()
                                 ? QString("未命名影像")
                                 : QFileInfo(m_currentFilePath).fileName();

    m_statusLabel->setText(
        QString("檔案：%1 | %2 x %3 | 縮放:%4%")
            .arg(fileName)
            .arg(m_currentImage.width())
            .arg(m_currentImage.height())
            .arg(qRound(m_scaleFactor * 100.0))
        );
}