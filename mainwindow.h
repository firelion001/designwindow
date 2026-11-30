#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "ui_mainwindow.h"

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QAction>
#include <QMenu>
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

    void onRotateLeft();
    void onRotateRight();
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
    bool saveToFile(const QString &filePath, bool isSaveAs);
    bool maybeSaveBeforeProceed(const QString &contextTitle);
    void setImageActionsEnabled(bool hasImage);
    void refreshScenePixmap(bool fitAfterUpdate);
    void applyScale(double factor);
    void updateWindowTitle();
    void updateStatusBar();
    QString extractDroppedImagePath(const QDragEnterEvent *event) const;
    QString extractDroppedImagePath(const QDropEvent *event) const;
    QIcon loadActionIcon(const QString &resourcePath, QStyle::StandardPixmap fallbackIcon) const;

    // 中央影像檢視畫布
    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;

    // 影像資料與狀態
    QImage m_currentImage;
    QString m_currentFilePath;
    bool m_isModified = false;
    double m_scaleFactor = 1.0;

    // 狀態列顯示
    QLabel *m_statusLabel = nullptr;

    // 檔案動作
    QAction *m_openImageAction = nullptr;
    QAction *m_closeImageAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_saveAsAction = nullptr;
    QAction *m_exitAction = nullptr;

    // 影像檢視與旋轉動作
    QAction *m_rotateLeftAction = nullptr;
    QAction *m_rotateRightAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_resetViewAction = nullptr;

    // 編輯動作（目前標示尚未實作）
    QAction *m_undoAction = nullptr;
    QAction *m_cutAction = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pasteAction = nullptr;
};

#endif // MAINWINDOW_H