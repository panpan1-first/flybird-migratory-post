#pragma once

#include <QHash>
#include <QObject>
#include <QString>

class QSoundEffect;

namespace fb {

// 短音效播放器：每个音效一个 QSoundEffect；静音时全部跳过。
// 音频设备不可用时不报错、不阻断游戏（NFR-04）。
class AudioManager : public QObject {
    Q_OBJECT
public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager() override;

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    // name 为音频文件名（不含扩展名），如 "flap"、"level_success"。
    void play(const QString &name);
    void stopAll();

private:
    QSoundEffect *effect(const QString &name);

    bool m_enabled = true;
    QHash<QString, QSoundEffect *> m_effects;
};

} // namespace fb
