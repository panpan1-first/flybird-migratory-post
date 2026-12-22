#pragma once

#include <QFrame>
#include <QString>

class QLabel;
class QTimer;

namespace fb {

// 轻量台词气泡：默认展示 2 秒后自动隐藏；页面内气泡可点击关闭，
// 自身计时独立于游戏运动，不阻塞任何输入或计时。
class BubbleWidget : public QFrame {
    Q_OBJECT
public:
    explicit BubbleWidget(QWidget *parent = nullptr);

    void popup(const QString &text, int durationMs = 2000, bool closable = true);
    void hideNow();
    void placeTopCenter(int y, int maxWidth = 700);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QLabel *m_label = nullptr;
    QTimer *m_timer = nullptr;
    bool m_closable = true;
};

} // namespace fb
