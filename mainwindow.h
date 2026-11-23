#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "ui_mainwindow.h"

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QAction>
#include <QLabel>
#include <QImage>
#include <QStyle>

class MainWindow : public QMainWindow, public Ui::MainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void onOpenImage();
    void onSave();
    void onSaveAs();
    void onExit();

    void onRotateLeft();
    void onRotateRight();
    void onZoomIn();
    void onZoomOut();
    void onResetView();

private:
    void setupCanvasAndActions();
    void setImageActionsEnabled(bool enabled);
    void refreshScenePixmap(bool fitAfterUpdate);
    void applyScale(double factor);
    void updateStatusBar();
    QIcon loadActionIcon(const QString &resourcePath, QStyle::StandardPixmap fallbackIcon) const;

    // 中央影像檢視畫布（支援滾輪縮放與左鍵拖曳平移）
    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;

    // 影像資料與狀態
    QImage m_currentImage;
    QString m_currentFilePath;
    double m_scaleFactor = 1.0;

    // 狀態列顯示
    QLabel *m_statusLabel = nullptr;

    // File / Image / Edit 動作物件
    QAction *m_openImageAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_saveAsAction = nullptr;
    QAction *m_exitAction = nullptr;

    QAction *m_rotateLeftAction = nullptr;
    QAction *m_rotateRightAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_resetViewAction = nullptr;

    QAction *m_undoAction = nullptr;
    QAction *m_cutAction = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pasteAction = nullptr;
};

#endif // MAINWINDOW_H