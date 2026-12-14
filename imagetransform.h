#ifndef IMAGETRANSFORM_H
#define IMAGETRANSFORM_H

#include <QWidget>
#include <QImage>
#include <QLabel>
#include <QGroupBox>
#include <QCheckBox>
#include <QPushButton>
#include <QDial>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSpacerItem>

class ImageTransform : public QWidget
{
    Q_OBJECT

public:
    explicit ImageTransform(QWidget *parent = nullptr);
    ~ImageTransform() override = default;

    void setImage(const QImage &img);
    QImage currentImage() const { return dstImg; }

private slots:
    void mirroredImage();
    void rotatedImage();
    void saveImage();

private:
    void updatePreview(const QImage &img);

    QImage origImg; // 最原始傳入的影像（用於保留原圖基準）
    QImage srcImg;  // 目前鏡射後的基準影像（供旋鈕相對旋轉，避免 0->30->90 累積成 120）
    QImage dstImg;  // 目前最終轉換結果影像

    QHBoxLayout *mainLayout = nullptr;
    QVBoxLayout *leftLayout = nullptr;
    QGroupBox *mirrorGroup = nullptr;
    QVBoxLayout *groupLayout = nullptr;

    QCheckBox *hCheckBox = nullptr;
    QCheckBox *vCheckBox = nullptr;
    QPushButton *mirrorButton = nullptr;
    QPushButton *saveButton = nullptr;
    QDial *rotateDial = nullptr;
    QLabel *inWin = nullptr;
};

#endif // IMAGETRANSFORM_H