#pragma once
// Custom-painted illustration of the current room (no external images needed).

#include <QWidget>

class QPainter;

class RoomScene : public QWidget {
    Q_OBJECT
public:
    explicit RoomScene(QWidget* parent = nullptr);
    void setRoom(int roomId);
    QSize sizeHint() const override { return QSize(380, 200); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void paintLab(QPainter& p, const QRectF& r);
    void paintArchive(QPainter& p, const QRectF& r);
    void paintControl(QPainter& p, const QRectF& r);
    void paintStorage(QPainter& p, const QRectF& r);
    void paintDoor(QPainter& p, const QRectF& door, bool open);

    int roomId = 1;
};
