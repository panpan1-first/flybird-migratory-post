#ifndef GAMEUI_H
#define GAMEUI_H

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QPixmap>
#include <QRectF>
#include <QString>
#include <QStringList>

#include <array>

#include <QGraphicsPixmapItem>

#include "domain/Types.h"

class ArrowWidget;
class QCheckBox;
class QEvent;
class QFrame;
class QGraphicsItem;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLayout;
class QPushButton;
class QTimer;
class QVBoxLayout;
class QWidget;

class AudioManager;
class Bird;
class DeliveryTask;
class Level;
class ResourceManager;
class WindField;

class GameUi : public QObject
{
    Q_OBJECT

public:
    explicit GameUi(QGraphicsView *view, ResourceManager *resources, AudioManager *audio,
                    QObject *parent = nullptr);
    ~GameUi() override;

    void bind(QGraphicsScene *scene);
    void showMainMenu(int unlockedLevel, const std::array<int, 3> &bestScores);
    void showHelp();
    void setSoundEnabled(bool enabled);
    void setLevelNames(const QStringList &names);
    void showLoadout(const Level *level, const DeliveryTask *task);
    void showStatusBar(int score, qreal remainingTime, int carriedCount,
                       bool hasStoredWind, const QString &targetAddress,
                       int deliveredCount = 0);
    void setLetterBar(const QStringList &ids, const QList<LetterState> &states,
                      const QString &selectedLetterId);
    void setPickupAvailable(bool available);
    void setArrowTarget(const QPointF &worldTarget, bool visible, bool returnHome);
    void showPause();
    void setPauseCount(int count);
    void setPauseTeaVisible(bool visible);
    void showResult(bool success, int score, const QString &reason,
                    const QString &details = QString(), bool hasNextLevel = false);
    void showHint(const QString &text);
    void showFeedback(const QString &eggCode, const QString &text);
    void hideBubble();
    bool isHintVisible() const;
    void showError(const QString &text);
    void clearOverlays();
    void clearWorld();
    void syncWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                   const WindField *tempWindField = nullptr);
    void relayout();

signals:
    void levelSelected(int levelId);
    void quitRequested();
    void loadoutSubmitted(const QStringList &ids);
    void loadoutCancelled();
    void resumeRequested();
    void retryRequested();
    void mainMenuRequested();
    void helpRequested();
    void helpClosed();
    void soundToggleRequested();
    void letterSelected(const QString &id);
    void pickupRequested();
    void nextLevelRequested();
    void loadoutSelectionChanged(int count);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildOverlay();
    void buildMenuPanel();
    void buildLoadoutPanel();
    void buildPausePanel();
    void buildResultPanel();
    void buildHelpPanel();
    void updateLevelButtons(int unlockedLevel, const std::array<int, 3> &bestScores);
    void applyStyle();
    void rebuildLoadoutRows(const Level *level, const DeliveryTask *task);
    void updateLoadoutButtons();
    void clearLayout(QLayout *layout);
    void hideAllPanels();
    void setHudVisible(bool visible);
    void updateArrow();
    void buildWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                    const WindField *tempWindField);
    void updateWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                     const WindField *tempWindField);
    void addWorldItem(QGraphicsItem *item);
    QPixmap birdPixmap(const QString &pose) const;
    QPixmap letterPixmap(const QString &id) const;
    QPixmap mailboxPixmap(const QString &address, bool received) const;
    QGraphicsPixmapItem *createPixmapItem(const QPixmap &pixmap,
                                          const QRectF &rect,
                                          qreal zValue) const;
    QGraphicsPixmapItem *createCenteredPixmapItem(const QPixmap &pixmap,
                                                  const QPointF &position,
                                                  qreal zValue) const;
    QGraphicsPixmapItem *createProportionalPixmapItem(const QPixmap &pixmap,
                                                      const QRectF &rect,
                                                      qreal zValue) const;
    QLabel *makeTitle(const QString &text);
    QLabel *makeBodyLabel(const QString &text);
    QPushButton *makeButton(const QString &text);

    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    ResourceManager *m_resources = nullptr;
    AudioManager *m_audio = nullptr;

    QWidget *m_overlay = nullptr;
    QLabel *m_menuBackdrop = nullptr;
    QWidget *m_centerArea = nullptr;
    QFrame *m_hudBar = nullptr;
    QFrame *m_letterBar = nullptr;
    QList<QLabel *> m_letterChips;
    QStringList m_letterChipIds;
    bool m_hasLetterBarData = false;
    QPushButton *m_pickupButton = nullptr;
    bool m_pickupAvailable = false;
    ArrowWidget *m_arrow = nullptr;
    QPointF m_arrowWorldTarget;
    bool m_arrowTargetValid = false;
    bool m_arrowReturnHome = false;
    QLabel *m_scoreLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_carriedLabel = nullptr;
    QLabel *m_deliveredLabel = nullptr;
    QLabel *m_windIcon = nullptr;
    QLabel *m_windLabel = nullptr;
    QLabel *m_targetLabel = nullptr;
    QPushButton *m_hudSoundButton = nullptr;
    QFrame *m_hintBar = nullptr;
    QLabel *m_hintLabel = nullptr;
    QTimer *m_hintTimer = nullptr;
    QLabel *m_bubble = nullptr;
    QTimer *m_bubbleTimer = nullptr;

    QFrame *m_menuPanel = nullptr;
    QFrame *m_loadoutPanel = nullptr;
    QFrame *m_pausePanel = nullptr;
    QFrame *m_resultPanel = nullptr;
    QFrame *m_helpPanel = nullptr;
    QLabel *m_menuMessage = nullptr;
    QList<QPushButton *> m_levelButtons;
    QPushButton *m_menuHelpButton = nullptr;
    QPushButton *m_menuSoundButton = nullptr;
    QPushButton *m_pauseHelpButton = nullptr;
    QPushButton *m_helpBackButton = nullptr;
    bool m_soundEnabled = true;
    QLabel *m_loadoutTitle = nullptr;
    QLabel *m_loadoutGuide = nullptr;
    QLabel *m_loadoutInfo = nullptr;
    QWidget *m_loadoutList = nullptr;
    QVBoxLayout *m_loadoutListLayout = nullptr;
    QList<QCheckBox *> m_loadoutChecks;
    QStringList m_loadoutCheckIds;
    bool m_loadoutStarted = false;
    int m_lastLoadoutSelection = -1;
    QPushButton *m_loadoutSubmit = nullptr;
    QPushButton *m_loadoutContinue = nullptr;
    QPushButton *m_loadoutHelp = nullptr;
    QPushButton *m_loadoutBack = nullptr;
    QLabel *m_pauseInfo = nullptr;
    QLabel *m_pauseCountLabel = nullptr;
    QLabel *m_pauseTea = nullptr;
    QLabel *m_resultTitle = nullptr;
    QLabel *m_resultReason = nullptr;
    QLabel *m_resultScore = nullptr;
    QLabel *m_resultDetails = nullptr;
    QPushButton *m_resultNextButton = nullptr;
    QStringList m_levelNames;

    QList<QGraphicsItem *> m_worldItems;
    QGraphicsPixmapItem *m_birdItem = nullptr;
    QGraphicsPixmapItem *m_birdGlowItem = nullptr;
    QGraphicsPixmapItem *m_tempWindFieldItem = nullptr;
    QHash<QString, QGraphicsPixmapItem *> m_letterItems;
    QHash<QString, QGraphicsPixmapItem *> m_mailboxItems;
    QHash<QString, QGraphicsPixmapItem *> m_windSourceItems;
    QString m_birdPose;

    const Level *m_level = nullptr;
    const DeliveryTask *m_task = nullptr;
    const Bird *m_bird = nullptr;
};

#endif // GAMEUI_H
