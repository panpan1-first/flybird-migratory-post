#include "HudWidget.h"
#include <QFont>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace fb {

namespace {
QFont hudFont(int pixelSize, bool bold = false)
{
    QFont f(QStringLiteral("Microsoft YaHei UI"));
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    return f;
}

QColor stateColor(LetterState s)
{
    switch (s) {
    case LetterState::PendingPickup: return QColor(110, 96, 80);
    case LetterState::Carried: return QColor(224, 122, 47);
    case LetterState::InFlight: return QColor(61, 111, 168);
    case LetterState::Landed: return QColor(160, 110, 40);
    case LetterState::Delivered: return QColor(79, 138, 82);
    }
    return QColor(90, 80, 70);
}

void drawPill(QPainter &p, const QRectF &r, const QColor &bg)
{
    QPainterPath path;
    path.addRoundedRect(r, r.height() / 2.0, r.height() / 2.0);
    p.fillPath(path, bg);
}
} // namespace

HudWidget::HudWidget(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
}

void HudWidget::setData(const HudData &data)
{
    m_data = data;
    update();
}

QString HudWidget::formatTime(double seconds)
{
    const int total = qMax(0, int(std::ceil(seconds)));
    return QStringLiteral("%1:%2").arg(total / 60, 2, 10, QLatin1Char('0'))
        .arg(total % 60, 2, 10, QLatin1Char('0'));
}

QString HudWidget::letterAt(const QPointF &pos) const
{
    for (auto it = m_letterRects.constBegin(); it != m_letterRects.constEnd(); ++it) {
        if (it.value().contains(pos))
            return it.key();
    }
    return QString();
}

void HudWidget::paintEvent(QPaintEvent *)
{
    m_letterRects.clear();
    m_pickupRect = QRectF();

    if (m_data.levelName.isEmpty())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const QColor panel(28, 20, 14, 175);
    const QColor cream(255, 246, 230);

    // 顶部左：剩余时间
    p.setFont(hudFont(16, true));
    {
        const QString text = QStringLiteral("剩余 %1").arg(formatTime(m_data.remainingTime));
        const qreal w = QFontMetricsF(p.font()).horizontalAdvance(text) + 28.0;
        const QRectF r(14, 12, w, 38);
        drawPill(p, r, panel);
        p.setPen(cream);
        p.drawText(r, Qt::AlignCenter, text);
    }

    // 顶部中：A/B/C 信件栏（可点击选择携带中的信）
    {
        const qreal chipW = 92.0;
        const qreal gap = 8.0;
        const QVector<HudLetterInfo> &letters = m_data.letters;
        const qreal totalW = letters.size() * chipW + (letters.size() - 1) * gap;
        qreal x = (width() - totalW) / 2.0;
        for (const HudLetterInfo &info : letters) {
            const QRectF r(x, 12, chipW, 38);
            m_letterRects.insert(info.id, r);
            const QColor base = stateColor(info.state);
            drawPill(p, r, QColor(28, 20, 14, 185));
            QPainterPath inner;
            inner.addRoundedRect(r.adjusted(2, 2, -2, -2), 17, 17);
            QColor fill = base;
            fill.setAlpha(info.selected ? 235 : 150);
            p.fillPath(inner, fill);
            if (info.selected) {
                p.setPen(QPen(QColor(255, 214, 120), 2.5));
                p.setBrush(Qt::NoBrush);
                p.drawPath(inner);
            }
            p.setPen(QColor(255, 250, 240));
            p.setFont(hudFont(16, true));
            p.drawText(r, Qt::AlignCenter,
                       QStringLiteral("%1 %2").arg(info.id, letterStateText(info.state)));
            x += chipW + gap;
        }
    }

    // 顶部右：已送达、携带、风力
    {
        const QString text = QStringLiteral("已投 %1/3  携带 %2  风力 %3")
                                 .arg(m_data.delivered)
                                 .arg(m_data.carried)
                                 .arg(m_data.windStored ? QStringLiteral("已储存") : QStringLiteral("空"));
        const qreal w = QFontMetricsF(p.font()).horizontalAdvance(text) + 28.0;
        const QRectF r(width() - 14 - w, 12, w, 38);
        drawPill(p, r, panel);
        p.setPen(cream);
        p.drawText(r, Qt::AlignCenter, text);
    }

    // 取信按钮
    if (m_data.pickupAvailable) {
        m_pickupRect = QRectF(14, 60, 92, 38);
        p.setFont(hudFont(17, true));
        drawPill(p, m_pickupRect, QColor(224, 122, 47, 240));
        p.setPen(QColor(255, 250, 242));
        p.drawText(m_pickupRect, Qt::AlignCenter, QStringLiteral("取信"));
    }

    // 必要提示条（优先于彩蛋，显示在顶部第二行）
    if (!m_data.notice.isEmpty()) {
        p.setFont(hudFont(17, true));
        const qreal w = qMin<qreal>(width() - 240.0,
                                    QFontMetricsF(p.font()).horizontalAdvance(m_data.notice) + 40.0);
        const QRectF r((width() - w) / 2.0, 62, w, 38);
        drawPill(p, r, QColor(150, 46, 34, 235));
        p.setPen(QColor(255, 250, 240));
        p.drawText(r, Qt::AlignCenter, m_data.notice);
    }

    // 底部操作提示
    if (!m_data.hint.isEmpty()) {
        p.setFont(hudFont(16));
        const qreal w = QFontMetricsF(p.font()).horizontalAdvance(m_data.hint) + 28.0;
        const QRectF r((width() - w) / 2.0, height() - 46, w, 32);
        drawPill(p, r, QColor(20, 14, 10, 140));
        p.setPen(QColor(255, 240, 220, 235));
        p.drawText(r, Qt::AlignCenter, m_data.hint);
    }

    // 屏幕边缘方向箭头
    if (m_data.showArrow) {
        const QRectF viewport(0, 0, width(), height());
        const bool onScreen = viewport.adjusted(20, 70, -20, -50).contains(m_data.arrowTargetScreen);
        if (!onScreen) {
            const qreal margin = 42.0;
            QPointF target = m_data.arrowTargetScreen;
            QPointF from = m_data.birdScreen;
            QPointF dir = target - from;
            if (dir.isNull())
                dir = QPointF(1, 0);
            const qreal len = std::hypot(dir.x(), dir.y());
            dir /= len;
            // 从鸟的位置沿方向射线寻找视口内边缘交点
            qreal tMax = 1e9;
            const QRectF inner = viewport.adjusted(margin, margin + 46, -margin, -margin - 30);
            if (dir.x() > 1e-6) tMax = qMin(tMax, (inner.right() - from.x()) / dir.x());
            if (dir.x() < -1e-6) tMax = qMin(tMax, (inner.left() - from.x()) / dir.x());
            if (dir.y() > 1e-6) tMax = qMin(tMax, (inner.bottom() - from.y()) / dir.y());
            if (dir.y() < -1e-6) tMax = qMin(tMax, (inner.top() - from.y()) / dir.y());
            if (tMax > 0.0 && tMax < 1e8) {
                const QPointF at = from + dir * tMax;
                const QPointF perp(-dir.y(), dir.x());
                QPolygonF triangle;
                triangle << at + dir * 18.0
                         << at - dir * 10.0 + perp * 12.0
                         << at - dir * 10.0 - perp * 12.0;
                p.setBrush(QColor(255, 205, 92, 245));
                p.setPen(QPen(QColor(70, 42, 16), 2));
                p.drawPolygon(triangle);
            }
        }
    }
}

void HudWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    if (m_data.pickupAvailable && m_pickupRect.contains(event->position())) {
        emit pickupClicked();
        event->accept();
        return;
    }
    const QString id = letterAt(event->position());
    if (!id.isEmpty())
        emit letterClicked(id);
    event->accept();
}

void HudWidget::mouseMoveEvent(QMouseEvent *event)
{
    bool interactive = m_data.pickupAvailable && m_pickupRect.contains(event->position());
    if (!interactive) {
        const QString id = letterAt(event->position());
        if (!id.isEmpty()) {
            for (const HudLetterInfo &info : m_data.letters) {
                if (info.id == id && info.state == LetterState::Carried) {
                    interactive = true;
                    break;
                }
            }
        }
    }
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
    QWidget::mouseMoveEvent(event);
}

} // namespace fb
