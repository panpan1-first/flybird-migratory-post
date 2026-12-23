#include "Mailbox.h"

#include "GameConstants.h"
#include "Letter.h"

#include <QLineF>
#include <QtGlobal>

Mailbox::Mailbox(const QString &address, const QRectF &receiveArea, const QString &hint)
    : m_address(address)
    , m_hint(hint)
    , m_receiveArea(receiveArea)
{
}

bool Mailbox::matches(const Letter &letter) const
{
    return letter.targetAddress() == m_address;
}

bool Mailbox::containsPath(const QPointF &start, const QPointF &end) const
{
    // 判定范围覆盖放大后的邮箱外观并留出宽容余量，再叠加信件自身的半尺寸。
    // 收件区数据本身仍保持 SRS 的 48×36。
    const QRectF deliveryArea = m_receiveArea.adjusted(
        -GameConstants::MailboxDeliveryMarginX,
        -GameConstants::MailboxDeliveryMarginTop,
        GameConstants::MailboxDeliveryMarginX,
        GameConstants::MailboxDeliveryMarginBottom);
    const QRectF expanded = deliveryArea.adjusted(
        -GameConstants::LetterCollisionWidth / 2.0,
        -GameConstants::LetterCollisionHeight / 2.0,
        GameConstants::LetterCollisionWidth / 2.0,
        GameConstants::LetterCollisionHeight / 2.0);
    return segmentIntersectsRect(start, end, expanded);
}

bool Mailbox::receive(const QString &letterId)
{
    if (m_received) {
        return false;
    }
    m_received = true;
    m_receivedLetterId = letterId;
    return true;
}

void Mailbox::reset()
{
    m_received = false;
    m_receivedLetterId.clear();
}

QString Mailbox::address() const
{
    return m_address;
}

QString Mailbox::hint() const
{
    return m_hint;
}

QRectF Mailbox::receiveArea() const
{
    return m_receiveArea;
}

bool Mailbox::isReceived() const
{
    return m_received;
}

QString Mailbox::receivedLetterId() const
{
    return m_receivedLetterId;
}

bool Mailbox::segmentIntersectsRect(const QPointF &start,
                                    const QPointF &end,
                                    const QRectF &rect)
{
    // Liang-Barsky line clipping. The rectangle is treated as closed.
    const qreal dx = end.x() - start.x();
    const qreal dy = end.y() - start.y();
    qreal t0 = 0.0;
    qreal t1 = 1.0;

    auto clip = [&t0, &t1](qreal p, qreal q) {
        if (qFuzzyIsNull(p)) {
            return q >= 0.0;
        }
        const qreal r = q / p;
        if (p < 0.0) {
            if (r > t1) {
                return false;
            }
            if (r > t0) {
                t0 = r;
            }
        } else {
            if (r < t0) {
                return false;
            }
            if (r < t1) {
                t1 = r;
            }
        }
        return true;
    };

    if (!clip(-dx, start.x() - rect.left())) {
        return false;
    }
    if (!clip(dx, rect.right() - start.x())) {
        return false;
    }
    if (!clip(-dy, start.y() - rect.top())) {
        return false;
    }
    if (!clip(dy, rect.bottom() - start.y())) {
        return false;
    }
    return t0 <= t1;
}
