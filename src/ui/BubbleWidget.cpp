#include "BubbleWidget.h"
#include <QFontMetrics>
#include <QLabel>
#include <QMouseEvent>
#include <QTimer>
#include <QVBoxLayout>

namespace fb {

BubbleWidget::BubbleWidget(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("eggBubble"));
    setStyleSheet(QStringLiteral(
        "QFrame#eggBubble { background-color: rgba(255, 248, 232, 244); border: 2px solid #d9a86a;"
        " border-radius: 16px; }"
        "QLabel { color: #4a2c16; font-size: 17px; font-weight: 700;"
        " font-family: \"Microsoft YaHei UI\"; background: transparent; }"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 10, 18, 10);
    m_label = new QLabel(this);
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setWordWrap(true);
    layout->addWidget(m_label);
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &QWidget::hide);
    hide();
}

void BubbleWidget::popup(const QString &text, int durationMs, bool closable)
{
    m_label->setText(text);
    m_closable = closable;
    setAttribute(Qt::WA_TransparentForMouseEvents, !closable);
    placeTopCenter(y(), 700);
    adjustSize();
    show();
    raise();
    m_timer->start(durationMs);
}

void BubbleWidget::hideNow()
{
    m_timer->stop();
    hide();
}

void BubbleWidget::placeTopCenter(int y, int maxWidth)
{
    if (!parentWidget())
        return;
    const QFontMetrics fm(m_label->font());
    const int textWidth = fm.horizontalAdvance(m_label->text().replace(QLatin1Char('\n'), QLatin1Char(' ')));
    const int width = qBound(220, textWidth + 56, qMin(maxWidth, parentWidget()->width() - 32));
    setFixedWidth(width);
    m_label->setFixedWidth(width - 36);
    adjustSize();
    move((parentWidget()->width() - width) / 2, y);
}

void BubbleWidget::mousePressEvent(QMouseEvent *event)
{
    if (m_closable) {
        hideNow();
        event->accept();
        return;
    }
    QFrame::mousePressEvent(event);
}

} // namespace fb
