#pragma once

#include "core/types.h"
#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

namespace fb {

struct HudLetterInfo {
    QString id;
    LetterState state = LetterState::PendingPickup;
    bool selected = false;
};

struct HudData {
    QString levelName;
    double remainingTime = kTimeLimit;
    int delivered = 0;
    int carried = 0;
    int capacity = 3;
    bool windStored = false;
    bool tempWindActive = false;
    QVector<HudLetterInfo> letters;
    bool pickupAvailable = false;
    QString hint;
    QString notice;
    QPointF birdScreen;
    QPointF arrowTargetScreen;
    bool showArrow = false;
};

// 运行界面 HUD：剩余时间、已送达与携带数量、风力状态、可点击的 A/B/C 信件栏、
// “取信”入口、提示条与屏幕边缘方向箭头。文字 >= 16px。
class HudWidget : public QWidget {
    Q_OBJECT
public:
    explicit HudWidget(QWidget *parent = nullptr);

    void setData(const HudData &data);
    const HudData &data() const { return m_data; }

signals:
    void letterClicked(const QString &id);
    void pickupClicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    static QString formatTime(double seconds);
    QString letterAt(const QPointF &pos) const;

    HudData m_data;
    QHash<QString, QRectF> m_letterRects;
    QRectF m_pickupRect;
};

} // namespace fb
