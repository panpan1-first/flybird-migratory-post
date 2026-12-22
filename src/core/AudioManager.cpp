#include "AudioManager.h"
#include <QFile>
#include <QSoundEffect>
#include <QUrl>
#include <utility>

namespace fb {

AudioManager::AudioManager(QObject *parent)
    : QObject(parent)
{
}

AudioManager::~AudioManager()
{
    stopAll();
}

void AudioManager::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled)
        stopAll();
}

void AudioManager::play(const QString &name)
{
    if (!m_enabled || name.isEmpty())
        return;
    QSoundEffect *fx = effect(name);
    if (!fx)
        return;
    if (fx->isPlaying())
        fx->stop();
    fx->play();
}

void AudioManager::stopAll()
{
    for (QSoundEffect *fx : std::as_const(m_effects)) {
        if (fx)
            fx->stop();
    }
}

QSoundEffect *AudioManager::effect(const QString &name)
{
    const auto it = m_effects.constFind(name);
    if (it != m_effects.constEnd())
        return it.value();

    const QString path = QStringLiteral(":/assets/audio/%1.wav").arg(name);
    QSoundEffect *fx = nullptr;
    if (QFile::exists(path)) {
        fx = new QSoundEffect(this);
        fx->setSource(QUrl(QStringLiteral("qrc:/assets/audio/%1.wav").arg(name)));
        fx->setVolume(0.55);
    }
    m_effects.insert(name, fx);
    return fx;
}

} // namespace fb
