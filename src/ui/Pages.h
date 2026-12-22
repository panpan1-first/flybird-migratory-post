#pragma once

#include <QHash>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QCheckBox;
class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QStackedWidget;

namespace fb {

class BubbleWidget;

enum class Page { None, Home, Help, Loadout, Pause, Failure, Success };

struct LoadoutLetter {
    QString id;
    QString hint;
};

// 主页、玩法说明、装载、暂停与结算页面（暖色绘本风格，文字 >= 16px）。
class Pages : public QWidget {
    Q_OBJECT
public:
    explicit Pages(QWidget *parent = nullptr);

    Page currentPage() const { return m_current; }
    void showPage(Page page);

    void setHome(int unlockedLevel, const QStringList &levelNames, const QVector<int> &bestScores);
    void setLoadout(int levelNo, const QString &levelName, const QList<LoadoutLetter> &pending,
                    int alreadyCarried, int maxAdd, bool supplement,
                    const QHash<QString, QPixmap> &letterIcons);
    void setPauseInfo(int pauseCount);
    void setPauseTeaVisible(bool visible);
    void setFailureSummary(int delivered, int total, double elapsed);
    void setSuccessSummary(int levelNo, int delivered, int total, double elapsed, int collisions,
                           double remaining, int score, int bestScore, bool newRecord, bool hasNext);
    void setSoundEnabled(bool enabled);
    void setHomeNotice(const QString &text);

    void showBubble(const QString &text, bool closable = true);
    void hideBubble();

    QStringList selectedIds() const;

signals:
    void levelSelected(int levelIndex);
    void helpRequested();
    void helpBackRequested();
    void soundToggled(bool enabled);
    void quitRequested();
    void loadoutBackRequested();
    void loadoutStartRequested();
    void loadoutSelectionChanged(int count);
    void pauseResumeRequested();
    void pauseRetryRequested();
    void pauseHomeRequested();
    void failureRetryRequested();
    void failureHomeRequested();
    void successNextRequested();
    void successRetryRequested();
    void successHomeRequested();
    void uiClick();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *buildHome();
    QWidget *buildHelp();
    QWidget *buildLoadout();
    QWidget *buildPause();
    QWidget *buildFailure();
    QWidget *buildSuccess();
    static QFrame *makePanel(int width);
    static QLabel *makeLabel(const QString &objectName, const QString &text = QString());
    QPushButton *makeButton(const QString &text, bool secondary = false);
    void onLetterToggled();
    void updateLoadoutSelection();

    QStackedWidget *m_stack = nullptr;
    QWidget *m_home = nullptr;
    QWidget *m_help = nullptr;
    QWidget *m_loadout = nullptr;
    QWidget *m_pause = nullptr;
    QWidget *m_failure = nullptr;
    QWidget *m_success = nullptr;
    Page m_current = Page::None;
    BubbleWidget *m_bubble = nullptr;

    QList<QPushButton *> m_levelButtons;
    QCheckBox *m_soundCheck = nullptr;
    QLabel *m_homeNote = nullptr;

    QLabel *m_loadoutTitle = nullptr;
    QLabel *m_loadoutInfo = nullptr;
    QLabel *m_loadoutCount = nullptr;
    QLabel *m_loadoutFeeling = nullptr;
    QHBoxLayout *m_letterRow = nullptr;
    QList<QPushButton *> m_letterButtons;
    QPushButton *m_loadoutStart = nullptr;
    QPushButton *m_loadoutBack = nullptr;
    int m_maxAdd = 0;
    int m_alreadyCarried = 0;
    bool m_updatingLetters = false;

    QLabel *m_pauseInfo = nullptr;
    QLabel *m_pauseTea = nullptr;
    QLabel *m_failureSummary = nullptr;
    QLabel *m_successTitle = nullptr;
    QLabel *m_successSummary = nullptr;
    QLabel *m_successRecord = nullptr;
    QPushButton *m_successNext = nullptr;
};

} // namespace fb
