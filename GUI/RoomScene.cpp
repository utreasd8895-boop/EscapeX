#include "RoomScene.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

#include "Game/GameConfig.h"
#include "Theme.h"

RoomScene::RoomScene(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(200);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void RoomScene::setRoom(int id) {
    roomId = id;
    update();
}

void RoomScene::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);

    QPainterPath clip;
    clip.addRoundedRect(r, 12, 12);
    p.setClipPath(clip);

    // wall gradient tinted per room
    QColor tint = theme::cyan();
    if (roomId == game::ROOM_ARCHIVE) tint = theme::amber();
    else if (roomId == game::ROOM_CONTROL) tint = theme::purple();
    else if (roomId == game::ROOM_STORAGE) tint = theme::green();

    QLinearGradient wall(r.topLeft(), r.bottomLeft());
    wall.setColorAt(0, QColor(0x0b, 0x12, 0x26));
    wall.setColorAt(1, QColor(0x05, 0x08, 0x12));
    p.fillRect(r, wall);

    QColor glow = tint;
    glow.setAlpha(55);
    QRadialGradient light(QPointF(r.center().x(), r.top()), r.width() * 0.55);
    light.setColorAt(0, glow);
    light.setColorAt(1, Qt::transparent);
    p.fillRect(r, light);

    // floor
    const qreal floorY = r.bottom() - 34;
    p.fillRect(QRectF(r.left(), floorY, r.width(), 34), QColor(0x0a, 0x10, 0x20));
    QColor line = tint;
    line.setAlpha(90);
    p.setPen(QPen(line, 1.5));
    p.drawLine(QPointF(r.left(), floorY), QPointF(r.right(), floorY));
    line.setAlpha(25);
    p.setPen(QPen(line, 1));
    for (qreal x = r.left(); x < r.right(); x += 30) {
        p.drawLine(QPointF(x, floorY), QPointF(x - 30, r.bottom()));
    }

    switch (roomId) {
    case game::ROOM_LAB: paintLab(p, r); break;
    case game::ROOM_ARCHIVE: paintArchive(p, r); break;
    case game::ROOM_CONTROL: paintControl(p, r); break;
    default: paintStorage(p, r); break;
    }

    p.setClipping(false);
    QColor border = tint;
    border.setAlpha(110);
    p.setPen(QPen(border, 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r, 12, 12);
}

void RoomScene::paintDoor(QPainter& p, const QRectF& door, bool open) {
    p.setPen(QPen(theme::border().lighter(180), 2));
    p.setBrush(QColor(0x14, 0x1d, 0x35));
    p.drawRoundedRect(door, 4, 4);
    p.setPen(QPen(theme::border().lighter(150), 1));
    p.drawLine(QPointF(door.center().x(), door.top() + 6), QPointF(door.center().x(), door.bottom() - 6));
    const QColor led = open ? theme::green() : theme::red();
    p.setPen(Qt::NoPen);
    p.setBrush(led);
    p.drawEllipse(QPointF(door.right() - 10, door.center().y()), 4, 4);
}

void RoomScene::paintLab(QPainter& p, const QRectF& r) {
    const qreal floorY = r.bottom() - 34;
    // whiteboard
    QRectF board(r.left() + 24, r.top() + 14, 130, 44);
    p.setPen(QPen(theme::muted(), 2));
    p.setBrush(QColor(0xdb, 0xe4, 0xf0, 30));
    p.drawRect(board);
    p.setPen(theme::cyan());
    p.drawText(board, Qt::AlignCenter, QStringLiteral("3  6  12  24  ?"));
    // desk
    QRectF desk(r.left() + 40, floorY - 46, 170, 12);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x33, 0x41, 0x55));
    p.drawRect(desk);
    p.drawRect(QRectF(desk.left() + 6, desk.bottom(), 8, 34));
    p.drawRect(QRectF(desk.right() - 14, desk.bottom(), 8, 34));
    // drawer
    p.setBrush(QColor(0x1e, 0x29, 0x3b));
    p.setPen(QPen(theme::cyan(), 1));
    p.drawRect(QRectF(desk.right() - 70, desk.bottom(), 50, 22));
    // terminal
    QRectF screen(desk.left() + 20, desk.top() - 44, 64, 40);
    p.setBrush(QColor(0x0e, 0x74, 0x90, 120));
    p.setPen(QPen(theme::cyan(), 2));
    p.drawRoundedRect(screen, 4, 4);
    p.setPen(theme::red());
    QFont f = p.font();
    f.setPointSizeF(7);
    f.setBold(true);
    p.setFont(f);
    p.drawText(screen, Qt::AlignCenter, QStringLiteral("LOCKDOWN"));
    p.setFont(QFont());
    // flask
    QPainterPath flask;
    const QPointF fb(desk.left() + 120, desk.top());
    flask.moveTo(fb + QPointF(-6, -34));
    flask.lineTo(fb + QPointF(-6, -22));
    flask.lineTo(fb + QPointF(-18, 0));
    flask.lineTo(fb + QPointF(18, 0));
    flask.lineTo(fb + QPointF(6, -22));
    flask.lineTo(fb + QPointF(6, -34));
    p.setPen(QPen(theme::text(), 1.5));
    p.setBrush(QColor(0x34, 0xd3, 0x99, 110));
    p.drawPath(flask);
    // door to archive
    paintDoor(p, QRectF(r.right() - 86, floorY - 112, 58, 112), false);
}

void RoomScene::paintArchive(QPainter& p, const QRectF& r) {
    const qreal floorY = r.bottom() - 34;
    const QColor bookColors[] = {theme::amber(), theme::red(), theme::blue(), theme::purple(), theme::green()};
    for (int s = 0; s < 2; ++s) {
        const QRectF shelf(r.left() + 20 + s * 112, r.top() + 18, 100, floorY - r.top() - 18);
        p.setPen(QPen(QColor(0x5b, 0x46, 0x2e), 3));
        p.setBrush(QColor(0x1f, 0x17, 0x10));
        p.drawRect(shelf);
        for (int row = 0; row < 3; ++row) {
            const qreal y = shelf.top() + 8 + row * (shelf.height() - 8) / 3.0;
            const qreal rowH = (shelf.height() - 8) / 3.0 - 8;
            qreal x = shelf.left() + 6;
            for (int b = 0; b < 7 && x < shelf.right() - 12; ++b) {
                QColor c = bookColors[(b + row + s) % 5];
                c.setAlpha(170);
                p.setPen(Qt::NoPen);
                p.setBrush(c);
                const qreal bw = 8 + (b % 3) * 3;
                p.drawRect(QRectF(x, y + (b % 2) * 6, bw, rowH - (b % 2) * 6));
                x += bw + 3;
            }
            p.setPen(QPen(QColor(0x5b, 0x46, 0x2e), 2));
            p.drawLine(QPointF(shelf.left(), y + rowH), QPointF(shelf.right(), y + rowH));
        }
    }
    // safe
    QRectF safe(r.right() - 130, floorY - 84, 90, 84);
    p.setPen(QPen(theme::muted(), 2));
    p.setBrush(QColor(0x2a, 0x33, 0x46));
    p.drawRoundedRect(safe, 6, 6);
    p.setBrush(QColor(0x11, 0x18, 0x27));
    p.drawEllipse(safe.center(), 18, 18);
    p.setPen(theme::amber());
    p.drawText(QRectF(safe.left(), safe.top() + 4, safe.width(), 16), Qt::AlignCenter, QStringLiteral("FTDBQF"));
}

void RoomScene::paintControl(QPainter& p, const QRectF& r) {
    const qreal floorY = r.bottom() - 34;
    for (int i = 0; i < 3; ++i) {
        QRectF mon(r.left() + 22 + i * 82, r.top() + 22, 72, 48);
        p.setPen(QPen(theme::purple(), 2));
        p.setBrush(QColor(0x2e, 0x10, 0x65, 130));
        p.drawRoundedRect(mon, 4, 4);
        p.setPen(QPen(theme::cyan(), 1));
        for (int l = 0; l < 3; ++l) {
            p.drawLine(QPointF(mon.left() + 8, mon.top() + 12 + l * 10),
                       QPointF(mon.right() - 8 - (l * 13 + i * 7) % 30, mon.top() + 12 + l * 10));
        }
    }
    // control panel
    QRectF panel(r.left() + 30, floorY - 40, 220, 40);
    p.setPen(QPen(theme::muted(), 1.5));
    p.setBrush(QColor(0x1e, 0x29, 0x3b));
    p.drawRoundedRect(panel, 4, 4);
    for (int i = 0; i < 9; ++i) {
        const QColor c = i % 3 == 0 ? theme::green() : (i % 3 == 1 ? theme::amber() : theme::cyan());
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QPointF(panel.left() + 18 + i * 23, panel.center().y()), 4, 4);
    }
    // keypad + exit
    QRectF exitDoor(r.right() - 80, floorY - 112, 58, 112);
    paintDoor(p, exitDoor, false);
    QRectF pad(exitDoor.left() - 44, floorY - 78, 30, 40);
    p.setPen(QPen(theme::cyan(), 1.5));
    p.setBrush(QColor(0x0b, 0x12, 0x26));
    p.drawRoundedRect(pad, 3, 3);
    p.setPen(Qt::NoPen);
    p.setBrush(theme::cyan());
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            p.drawRect(QRectF(pad.left() + 5 + col * 7.5, pad.top() + 8 + row * 9, 5, 5));
    p.setPen(theme::red());
    QFont f = p.font();
    f.setPointSizeF(7);
    f.setBold(true);
    p.setFont(f);
    p.drawText(QRectF(exitDoor.left(), exitDoor.top() - 16, exitDoor.width(), 14), Qt::AlignCenter, QStringLiteral("EXIT"));
    p.setFont(QFont());
}

void RoomScene::paintStorage(QPainter& p, const QRectF& r) {
    const qreal floorY = r.bottom() - 34;
    const QRectF boxes[] = {QRectF(r.left() + 30, floorY - 50, 70, 50), QRectF(r.left() + 104, floorY - 40, 60, 40),
                            QRectF(r.left() + 50, floorY - 92, 60, 42)};
    for (const QRectF& b : boxes) {
        p.setPen(QPen(QColor(0x92, 0x6b, 0x3b), 2));
        p.setBrush(QColor(0x4a, 0x35, 0x1c));
        p.drawRect(b);
        p.drawLine(b.topLeft(), b.bottomRight());
    }
    QRectF locker(r.right() - 150, floorY - 120, 60, 120);
    p.setPen(QPen(theme::muted(), 2));
    p.setBrush(QColor(0x1f, 0x2a, 0x3d));
    p.drawRect(locker);
    for (int i = 0; i < 4; ++i)
        p.drawLine(QPointF(locker.left() + 12, locker.top() + 12 + i * 6), QPointF(locker.right() - 12, locker.top() + 12 + i * 6));
    paintDoor(p, QRectF(r.right() - 72, floorY - 112, 50, 112), true);
}
