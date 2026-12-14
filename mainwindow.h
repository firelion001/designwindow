#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "ui_mainwindow.h"
#include "imagetransform.h"

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QAction>
#include <QLabel>
#include <QImage>
#include <QStyle>
#include <QPoint>

class QDragEnterEvent;
class QDropEvent;
class QWheelEvent;
class QCloseEvent;

class MainWindow : public QMainWindow, public Ui::MainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void wheelEvent(QWheelEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onOpenImage();
    void onCloseImage();
    void onSave();
    void onSaveAs();
    void onExit();
    void showGeometryTransform();

    void onZoomIn();
    void onZoomOut();
    void onResetView();
    void onShowContextMenu(const QPoint &pos);
    void onUnimplementedEditAction(const QString &actionName);

private:
    void setupCanvas();
    void createActions();
    void createMenus();
    void createToolBars();
    void connectSignals();

    bool loadFile(const QString &filePath);
    bool saveToFileSafe(const QString &targetPath, bool isSaveAs);
    void setHasImageState(bool hasImage);
    void updateSceneWithImage(const QImage &img, bool fitView);
    void applyScale(double factor);
    void updateWindowTitle();
    void updateStatusBar();

    QString extractDroppedImagePath(const QDragEnterEvent *event) const;
    QString extractDroppedImagePath(const QDropEvent *event) const;
    QIcon loadActionIcon(const QString &resourcePath, QStyle::StandardPixmap fallbackIcon) const;

    // 主視窗影像畫布
    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;

    // 主視窗持有一個可重用的 ImageTransform 視窗
    ImageTransform *gWin = nullptr;

    // 影像資料
    QImage m_currentImage;
    QString m_currentFilePath;
    double m_scaleFactor = 1.0;

    // 狀態列與共用 QAction
    QLabel *m_statusLabel = nullptr;
    QAction *m_openImageAction = nullptr;
    QAction *m_closeImageAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_saveAsAction = nullptr;
    QAction *m_geometryAction = nullptr;
    QAction *m_exitAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_resetViewAction = nullptr;

    // 編輯動作（標示尚未實作）
    QAction *m_undoAction = nullptr;
    QAction *m_cutAction = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pasteAction = nullptr;
};

#endif // MAINWINDOW_H