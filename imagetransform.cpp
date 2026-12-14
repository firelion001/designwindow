#include "imagetransform.h"

#include <QPixmap>
#include <QTransform>
#include <QFileDialog>
#include <QMessageBox>
#include <QSignalBlocker>
#include <Qt>

ImageTransform::ImageTransform(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("幾何轉換 (ImageTransform)");
    resize(760, 520);

    mainLayout = new QHBoxLayout(this);
    leftLayout = new QVBoxLayout();

    // 左側控制區：鏡射群組
    mirrorGroup = new QGroupBox("鏡射", this);
    groupLayout = new QVBoxLayout(mirrorGroup);

    hCheckBox = new QCheckBox("水平", mirrorGroup);
    vCheckBox = new QCheckBox("垂直", mirrorGroup);
    mirrorButton = new QPushButton("執行", mirrorGroup);

    groupLayout->addWidget(hCheckBox);
    groupLayout->addWidget(vCheckBox);
    groupLayout->addWidget(mirrorButton);
    leftLayout->addWidget(mirrorGroup);

    // 存檔按鈕（另存轉換結果）
    saveButton = new QPushButton("存檔", this);
    leftLayout->addWidget(saveButton);

    // 旋轉旋鈕（0~360 度，顯示刻度）
    rotateDial = new QDial(this);
    rotateDial->setRange(0, 360);
    rotateDial->setValue(0);
    rotateDial->setWrapping(true);
    rotateDial->setNotchesVisible(true);
    rotateDial->setFixedSize(90, 90);
    leftLayout->addWidget(rotateDial, 0, Qt::AlignHCenter);

    auto *vSpacer = new QSpacerItem(20, 58, QSizePolicy::Minimum, QSizePolicy::Expanding);
    leftLayout->addItem(vSpacer);

    mainLayout->addLayout(leftLayout);

    // 右側預覽區：QLabel 顯示 QPixmap
    inWin = new QLabel(this);
    inWin->setMinimumSize(460, 420);
    inWin->setAlignment(Qt::AlignCenter);
    inWin->setStyleSheet("QLabel { background-color: #2b2d30; border: 1px solid #555; }");

    QPixmap initPixmap(460, 420);
    initPixmap.fill(QColor(255, 255, 255));
    inWin->setPixmap(initPixmap);
    mainLayout->addWidget(inWin, 1);

    // Qt 6 typed connect
    connect(mirrorButton, &QPushButton::clicked, this, &ImageTransform::mirroredImage);
    connect(rotateDial, &QDial::valueChanged, this, &ImageTransform::rotatedImage);
    connect(saveButton, &QPushButton::clicked, this, &ImageTransform::saveImage);
}

void ImageTransform::setImage(const QImage &img)
{
    if (img.isNull()) {
        return;
    }

    // 每次重開視窗傳入新圖時，重新初始化所有狀態（避免顯示舊圖或殘留勾選/角度）
    origImg = img;
    srcImg = img;
    dstImg = img;

    hCheckBox->setChecked(false);
    vCheckBox->setChecked(false);
    {
        const QSignalBlocker blocker(rotateDial);
        rotateDial->setValue(0);
    }

    updatePreview(dstImg);
}

void ImageTransform::updatePreview(const QImage &img)
{
    if (img.isNull()) {
        return;
    }
    const QPixmap pix = QPixmap::fromImage(img);
    inWin->setPixmap(pix.scaled(inWin->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void ImageTransform::mirroredImage()
{
    if (srcImg.isNull()) {
        return;
    }

    const bool H = hCheckBox->isChecked();
    const bool V = vCheckBox->isChecked();
    if (!H && !V) {
        return;
    }

    Qt::Orientations orient;
    if (H) {
        orient |= Qt::Horizontal;
    }
    if (V) {
        orient |= Qt::Vertical;
    }

    // 對目前基準圖執行鏡射並更新基準，同時同步套用目前旋鈕角度
    srcImg = srcImg.mirrored(orient);
    rotatedImage();
}

void ImageTransform::rotatedImage()
{
    if (srcImg.isNull()) {
        return;
    }

    // 始終相對於基準圖 srcImg 旋轉，避免 0 -> 30 -> 90 累積成 120 度
    const int angle = rotateDial->value();
    QTransform tran;
    tran.rotate(static_cast<qreal>(angle));
    dstImg = srcImg.transformed(tran, Qt::SmoothTransformation);
    updatePreview(dstImg);
}

void ImageTransform::saveImage()
{
    if (dstImg.isNull()) {
        QMessageBox::warning(this, "另存失敗", "目前沒有可儲存的轉換影像。");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
        this,
        "另存轉換結果",
        "transformed.png",
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)"
        );

    // 取消選檔時安全返回，保留原圖與目前預覽
    if (path.isEmpty()) {
        return;
    }

    if (!dstImg.save(path)) {
        QMessageBox::warning(this, "另存失敗", "寫入影像檔案失敗，原始圖片未受影響。");
        return;
    }

    QMessageBox::information(this, "另存成功", "已成功儲存轉換後的影像：\n" + path);
}