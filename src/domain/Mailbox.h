#ifndef MAILBOX_H
#define MAILBOX_H

#include <QPointF>
#include <QRectF>
#include <QString>

class Letter;

class Mailbox
{
public:
    Mailbox(const QString &address, const QRectF &receiveArea, const QString &hint = QString());

    bool matches(const Letter &letter) const;
    bool containsPath(const QPointF &start, const QPointF &end) const;
    bool receive(const QString &letterId);
    void reset();

    QString address() const;
    QString hint() const;
    QRectF receiveArea() const;
    bool isReceived() const;
    QString receivedLetterId() const;

    static bool segmentIntersectsRect(const QPointF &start,
                                      const QPointF &end,
                                      const QRectF &rect);

private:
    QString m_address;
    QString m_hint;
    QRectF m_receiveArea;
    bool m_received = false;
    QString m_receivedLetterId;
};

#endif // MAILBOX_H
