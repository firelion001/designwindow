#include "mainwindow.h"

#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QWheelEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QCloseEvent>
#include <QMimeData>
#include <QUrl>
#include <QTransform>
#include <QFileInfo>
#include <QPainter>
#include <QIcon>
#include <QKeySequence>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi(this);
    setAcceptDrops(true);
    resize(1024, 720);

    setupCanvas();
    createActions();
    createMenus();
    createToolBars();
    connectSignals();

    setImageActionsEnabled(false);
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
        auto *layout = new QVBoxLayout(centralwidget);
        layout->setContentsMargins(0, 0, 0, 0);
    }

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, centralwidget);
    m_view->setAcceptDrops(true);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform, true);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag);
    m_view->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_view->setBackgroundBrush(QColor(42, 44, 48));
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    centralwidget->layout()->addWidget(m_view);

    m_statusLabel = new QLabel("空白顯示區：請點選「開啟影像」或拖曳圖片檔案（支援 PNG / JPG / BMP / HEIF）", this);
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
    m_openImageAction->setToolTip("開啟影像 (Ctrl+O)");

    m_closeImageAction = new QAction(
        loadActionIcon(":/images/close.png", QStyle::SP_DialogCloseButton),
        "關閉影像(&W)",
        this
        );
    m_closeImageAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_W));
    m_closeImageAction->setStatusTip("關閉目前開啟的影像並回到空白顯示區");
    m_closeImageAction->setToolTip("關閉影像 (Ctrl+W)");

    m_saveAction = new QAction(
        loadActionIcon(":/images/save.png", QStyle::SP_DialogSaveButton),
        "儲存（覆蓋原檔）(&S)",
        this
        );
    m_saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
    m_saveAction->setStatusTip("直接儲存並覆蓋目前開啟的原始檔案");
    m_saveAction->setToolTip("儲存（覆蓋原檔）(Ctrl+S)");

    m_saveAsAction = new QAction(
        loadActionIcon(":/images/asave.png", QStyle::SP_DriveFDIcon),
        "另存新檔...(&A)",
        this
        );
    m_saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    m_saveAsAction->setStatusTip("指定新檔名或格式另存為新檔案");
    m_saveAsAction->setToolTip("另存新檔 (Ctrl+Shift+S)");

    m_exitAction = new QAction(
        loadActionIcon(":/images/exit.png", QStyle::SP_TitleBarCloseButton),
        "結束程式(&Q)",
        this
        );
    m_exitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_exitAction->setStatusTip("結束影像處理程式");
    m_exitAction->setToolTip("結束程式 (Ctrl+Q)");

    m_rotateLeftAction = new QAction("向左旋轉 90°(&L)", this);
    m_rotateLeftAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    m_rotateLeftAction->setStatusTip("將目前影像逆時針旋轉 90 度");

    m_rotateRightAction = new QAction("向右旋轉 90°(&R)", this);
    m_rotateRightAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_R));
    m_rotateRightAction->setStatusTip("將目前影像順時針旋轉 90 度");

    m_zoomInAction = new QAction("放大(&I)", this);
    m_zoomInAction->setShortcut(QKeySequence::ZoomIn);
    m_zoomInAction->setStatusTip("放大目前影像檢視比例");

    m_zoomOutAction = new QAction("縮小(&U)", this);
    m_zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    m_zoomOutAction->setStatusTip("縮小目前影像檢視比例");

    m_resetViewAction = new QAction("重設檢視(&0)", this);
    m_resetViewAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    m_resetViewAction->setStatusTip("重設縮放與平移，使影像符合視窗大小");

    // 編輯區動作：目前明確標示尚未實作，點擊時給予清楚回饋
    m_undoAction = new QAction(
        loadActionIcon(":/images/undo.png", QStyle::SP_ArrowBack),
        "復原（尚未實作）",
        this
        );
    m_undoAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));
    m_undoAction->setStatusTip("復原功能尚未實作");

    m_cutAction = new QAction(
        loadActionIcon(":/images/cut.png", QStyle::SP_TrashIcon),
        "剪下（尚未實作）",
        this
        );
    m_cutAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_X));
    m_cutAction->setStatusTip("剪下功能尚未實作");

    m_copyAction = new QAction(
        loadActionIcon(":/images/copy.png", QStyle::SP_FileIcon),
        "複製（尚未實作）",
        this
        );
    m_copyAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_C));
    m_copyAction->setStatusTip("複製功能尚未實作");

    m_pasteAction = new QAction(
        loadActionIcon(":/images/paste.png", QStyle::SP_FileDialogContentsView),
        "貼上（尚未實作）",
        this
        );
    m_pasteAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_V));
    m_pasteAction->setStatusTip("貼上功能尚未實作");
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

    QMenu *imageMenu = menubar->addMenu("影像(&I)");
    imageMenu->addAction(m_rotateLeftAction);
    imageMenu->addAction(m_rotateRightAction);
    imageMenu->addSeparator();
    imageMenu->addAction(m_zoomInAction);
    imageMenu->addAction(m_zoomOutAction);
    imageMenu->addAction(m_resetViewAction);

    QMenu *editMenu = menubar->addMenu("編輯(&E)");
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);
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

    addToolBarBreak(Qt::TopToolBarArea);

    QToolBar *imageEditToolBar = addToolBar("影像與編輯工具列");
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
}

void MainWindow::connectSignals()
{
    connect(m_openImageAction, &QAction::triggered, this, &MainWindow::onOpenImage);
    connect(m_closeImageAction, &QAction::triggered, this, &MainWindow::onCloseImage);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::onSaveAs);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);

    connect(m_rotateLeftAction, &QAction::triggered, this, &MainWindow::onRotateLeft);
    connect(m_rotateRightAction, &QAction::triggered, this, &MainWindow::onRotateRight);
    connect(m_zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    connect(m_zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    connect(m_resetViewAction, &QAction::triggered, this, &MainWindow::onResetView);

    connect(m_undoAction, &QAction::triggered, this, [this]() {
        onUnimplementedEditAction("復原");
    });
    connect(m_cutAction, &QAction::triggered, this, [this]() {
        onUnimplementedEditAction("剪下");
    });
    connect(m_copyAction, &QAction::triggered, this, [this]() {
        onUnimplementedEditAction("複製");
    });
    connect(m_pasteAction, &QAction::triggered, this, [this]() {
        onUnimplementedEditAction("貼上");
    });

    connect(m_view, &QWidget::customContextMenuRequested, this, &MainWindow::onShowContextMenu);
}

void MainWindow::setImageActionsEnabled(bool hasImage)
{
    m_closeImageAction->setEnabled(hasImage);
    m_saveAction->setEnabled(hasImage);
    m_saveAsAction->setEnabled(hasImage);
    m_rotateLeftAction->setEnabled(hasImage);
    m_rotateRightAction->setEnabled(hasImage);
    m_zoomInAction->setEnabled(hasImage);
    m_zoomOutAction->setEnabled(hasImage);
    m_resetViewAction->setEnabled(hasImage);
}

bool MainWindow::maybeSaveBeforeProceed(const QString &contextTitle)
{
    if (m_currentImage.isNull() || !m_isModified) {
        return true;
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(contextTitle);
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setText("目前影像已有尚未儲存的變更。");
    msgBox.setInformativeText("是否要先儲存變更？");

    QPushButton *saveBtn = msgBox.addButton("儲存", QMessageBox::AcceptRole);
    QPushButton *discardBtn = msgBox.addButton("不儲存", QMessageBox::DestructiveRole);
    QPushButton *cancelBtn = msgBox.addButton("取消", QMessageBox::RejectRole);
    msgBox.setDefaultButton(saveBtn);

    msgBox.exec();

    QAbstractButton *clicked = msgBox.clickedButton();

    if (clicked == cancelBtn) {
        return false;
    }
    if (clicked == saveBtn) {
        if (m_currentFilePath.isEmpty()) {
            onSaveAs();
            return !m_isModified;
        }
        return saveToFile(m_currentFilePath, false);
    }
    return clicked == discardBtn;
}

bool MainWindow::loadFile(const QString &filePath)
{
    if (filePath.isEmpty()) {
        return false;
    }

    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        QMessageBox::warning(this, "開啟失敗", "找不到指定的檔案，請確認路徑是否正確。");
        statusbar->showMessage("開啟失敗：檔案不存在", 3000);
        return false;
    }

    QImage loaded(filePath);
    if (loaded.isNull()) {
        const QString suffix = info.suffix().toLower();
        QString reason = "檔案已損毀或不是支援的影像格式。";
        if (suffix == "heif" || suffix == "heic") {
            reason = "無法解碼此 HEIF/HEIC 影像（可能是檔案損毀或目前 Qt 環境缺少對應的 HEIF 影像外掛）。";
        }

        QMessageBox::warning(this, "開啟失敗", reason);
        statusbar->showMessage("開啟失敗：無效或不支援的影像檔案（已保留原畫面）", 3500);
        return false;
    }

    // 新影像已成功載入，才安全替換目前狀態與畫面
    m_currentImage = loaded;
    m_currentFilePath = info.absoluteFilePath();
    m_isModified = false;

    setImageActionsEnabled(true);
    refreshScenePixmap(true);
    updateWindowTitle();
    statusbar->showMessage("已開啟影像：" + m_currentFilePath, 3000);
    return true;
}

bool MainWindow::saveToFile(const QString &filePath, bool isSaveAs)
{
    if (m_currentImage.isNull() || filePath.isEmpty()) {
        return false;
    }

    if (!m_currentImage.save(filePath)) {
        const QString msg = isSaveAs
                                ? "無法另存新檔，請確認目的資料夾權限或副檔名是否受支援。"
                                : "無法覆蓋儲存原檔案，請改用「另存新檔...」。";
        QMessageBox::warning(this, isSaveAs ? "另存新檔失敗" : "儲存失敗", msg);
        statusbar->showMessage(isSaveAs ? "另存新檔失敗" : "覆蓋儲存失敗", 3000);
        return false;
    }

    m_currentFilePath = QFileInfo(filePath).absoluteFilePath();
    m_isModified = false;
    updateWindowTitle();
    updateStatusBar();

    if (isSaveAs) {
        statusbar->showMessage("已另存新檔：" + m_currentFilePath, 3000);
    } else {
        statusbar->showMessage("已儲存（覆蓋原檔）：" + m_currentFilePath, 3000);
    }
    return true;
}

void MainWindow::refreshScenePixmap(bool fitAfterUpdate)
{
    if (m_currentImage.isNull()) {
        m_scene->clear();
        m_pixmapItem = nullptr;
        m_scene->setSceneRect(QRectF());
        m_view->resetTransform();
        m_scaleFactor = 1.0;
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
    if (!maybeSaveBeforeProceed("開啟新影像")) {
        statusbar->showMessage("已取消開啟新影像", 2000);
        return;
    }

    const QString initialDir = m_currentFilePath.isEmpty()
                                   ? QString()
                                   : QFileInfo(m_currentFilePath).absolutePath();

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "開啟影像",
        initialDir,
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

    if (!maybeSaveBeforeProceed("關閉影像")) {
        statusbar->showMessage("已取消關閉影像", 2000);
        return;
    }

    m_currentImage = QImage();
    m_currentFilePath.clear();
    m_isModified = false;
    m_scaleFactor = 1.0;

    refreshScenePixmap(false);
    setImageActionsEnabled(false);
    updateWindowTitle();
    m_statusLabel->setText("空白顯示區：已關閉影像，請點選「開啟影像」或拖曳圖片檔案");
    statusbar->showMessage("已關閉影像", 2500);
}

void MainWindow::onSave()
{
    if (m_currentImage.isNull()) {
        return;
    }

    // 「儲存」以覆蓋原檔為主；若尚無原檔路徑則引導至另存新檔
    if (m_currentFilePath.isEmpty()) {
        onSaveAs();
        return;
    }

    saveToFile(m_currentFilePath, false);
}

void MainWindow::onSaveAs()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString suggestedPath = m_currentFilePath.isEmpty()
                                      ? QString("untitled.png")
                                      : m_currentFilePath;

    const QString savePath = QFileDialog::getSaveFileName(
        this,
        "另存新檔",
        suggestedPath,
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)"
        );

    if (savePath.isEmpty()) {
        statusbar->showMessage("已取消另存新檔", 2000);
        return;
    }

    saveToFile(savePath, true);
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
    m_isModified = true;
    updateWindowTitle();
    refreshScenePixmap(true);
    statusbar->showMessage("已向左旋轉 90°", 2000);
}

void MainWindow::onRotateRight()
{
    if (m_currentImage.isNull()) {
        return;
    }

    QTransform transform;
    transform.rotate(90.0);
    m_currentImage = m_currentImage.transformed(transform, Qt::SmoothTransformation);
    m_isModified = true;
    updateWindowTitle();
    refreshScenePixmap(true);
    statusbar->showMessage("已向右旋轉 90°", 2000);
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

void MainWindow::onShowContextMenu(const QPoint &pos)
{
    QMenu contextMenu(this);

    if (m_currentImage.isNull()) {
        contextMenu.addAction(m_openImageAction);
    } else {
        contextMenu.addAction(m_zoomInAction);
        contextMenu.addAction(m_zoomOutAction);
        contextMenu.addAction(m_resetViewAction);
        contextMenu.addSeparator();
        contextMenu.addAction(m_rotateLeftAction);
        contextMenu.addAction(m_rotateRightAction);
        contextMenu.addSeparator();
        contextMenu.addAction(m_saveAction);
        contextMenu.addAction(m_saveAsAction);
        contextMenu.addAction(m_closeImageAction);
    }

    contextMenu.exec(m_view->viewport()->mapToGlobal(pos));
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

    if (!maybeSaveBeforeProceed("拖曳開啟影像")) {
        statusbar->showMessage("已取消拖曳開啟影像", 2000);
        return;
    }

    loadFile(droppedPath);
}

void MainWindow::wheelEvent(QWheelEvent *event)
{
    if (m_pixmapItem && m_view && m_view->underMouse()) {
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
    if (!maybeSaveBeforeProceed("結束程式")) {
        event->ignore();
        return;
    }
    event->accept();
}

void MainWindow::updateWindowTitle()
{
    if (m_currentImage.isNull()) {
        setWindowTitle("Qt 影像處理主視窗");
        return;
    }

    const QString name = m_currentFilePath.isEmpty()
                             ? QString("未命名影像")
                             : QFileInfo(m_currentFilePath).fileName();
    const QString dirtyMark = m_isModified ? "*" : QString();
    setWindowTitle(QString("Qt 影像處理主視窗 - %1%2").arg(name, dirtyMark));
}

void MainWindow::updateStatusBar()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString name = m_currentFilePath.isEmpty()
                             ? QString("未命名影像")
                             : QFileInfo(m_currentFilePath).fileName();
    const int percent = qRound(m_scaleFactor * 100.0);
    const QString stateText = m_isModified ? "已修改（未存檔）" : "已同步";

    m_statusLabel->setText(
        QString("檔案：%1  |  %2 x %3  |  縮放：%4%  |  狀態：%5")
            .arg(name)
            .arg(m_currentImage.width())
            .arg(m_currentImage.height())
            .arg(percent)
            .arg(stateText)
        );
}