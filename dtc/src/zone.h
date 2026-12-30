/*
  DMX Total Control
  zone.h

  Copyright (c) DMX Total Control contributors

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#ifndef ZONE_H
#define ZONE_H

#include <QObject>
#include <QColor>
#include <QHash>
#include <QList>
#include <QSet>
#include <QVariant>

class QXmlStreamReader;
class QXmlStreamWriter;
class Function;
class Doc;

#define KXMLDTCZone QStringLiteral("Zone")

/**
 * A Zone groups a set of Functions (scenes, chasers, EFX...): when the
 * zone is exclusive only one of its functions can
 * run at a time, and triggering another one crossfades to it. Every zone
 * runs independently from the others and has its own intensity master.
 */
class Zone : public QObject
{
    Q_OBJECT

public:
    /** What a scene stops when it starts (release mode) */
    enum ReleaseMode
    {
        ReleaseGroupDefault = -1, ///< exclusive group: ReleaseGroup, mix group: ReleaseNone
        ReleaseNone = 0,
        ReleaseGroup,               ///< the other scenes of its group
        ReleaseAll,                 ///< every other scene
        ReleaseOthers               ///< the scenes of the other groups
    };
    Q_ENUM(ReleaseMode)

    /** Which releases a scene ignores (release protection) */
    enum Protection
    {
        ProtectNone = 0,
        ProtectAll,                 ///< only a manual stop releases it
        ProtectGroup,               ///< ignores releases from its own group
        ProtectOthers               ///< ignores releases from other groups
    };
    Q_ENUM(Protection)


    Q_PROPERTY(quint32 id READ id CONSTANT)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)
    Q_PROPERTY(bool exclusive READ exclusive WRITE setExclusive NOTIFY exclusiveChanged)
    Q_PROPERTY(int fadeTime READ fadeTime WRITE setFadeTime NOTIFY fadeTimeChanged)
    Q_PROPERTY(qreal master READ master WRITE setMaster NOTIFY masterChanged)
    Q_PROPERTY(QVariantList functions READ functionsInfo NOTIFY functionsChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY activeChanged)
    /** Folded in Live (a narrow strip with its name), to make room for the
     *  others; saved with the show. Its scenes play as always */
    Q_PROPERTY(bool folded READ folded WRITE setFolded NOTIFY foldedChanged)

public:
    Zone(Doc *doc, quint32 id, QObject *parent = nullptr);
    ~Zone();

    quint32 id() const;

    QString name() const;
    void setName(const QString &name);

    QColor color() const;
    void setColor(const QColor &color);

    /** When true, triggering a function stops the other running ones */
    bool exclusive() const;
    void setExclusive(bool exclusive);

    /** Crossfade time in ms. A negative value uses each function's own timings */
    int fadeTime() const;
    void setFadeTime(int ms);

    /** Intensity master applied to every function started by this zone (0.0 - 1.0) */
    qreal master() const;
    void setMaster(qreal value);

    bool folded() const;
    void setFolded(bool folded);

    QList<quint32> functionIDs() const;
    QVariantList functionsInfo() const;
    int activeCount() const;

    Q_INVOKABLE void addFunction(quint32 fid);
    Q_INVOKABLE void removeFunction(quint32 fid);
    Q_INVOKABLE void moveFunction(int from, int to);
    /** $fid, that this group plays, goes on playing as the scene of $other
     *  (which has it already), as it is: its levels, held or pressed.
     *  Nothing starts and nothing is released. One that doesn't play: nothing */
    void handOver(quint32 fid, Zone *other);

    /** A press of the button of $fid, in the mode of the buttons
     *  (SceneTaps): GO starts it (a beat of one that plays), Stop stops it;
     *  with no program around (Toggle), start it or stop it */
    Q_INVOKABLE void trigger(quint32 fid);
    /** Start $fid, releasing the scenes it replaces (its group, if
     *  exclusive, and its release mode), but those faders hold (hold()).
     *  A press: it becomes the selected scene ($selectIt false: an action
     *  of a cue starts it, nobody pressed it) */
    Q_INVOKABLE void start(quint32 fid, bool selectIt = true);
    /** Stop $fid; not one a fader holds up: only its fader stops it */
    Q_INVOKABLE void stop(quint32 fid);
    /** Release the group: every scene, but those faders hold up. $held:
     *  those too (the show closes) */
    Q_INVOKABLE void stopAll(bool held = false);
    Q_INVOKABLE bool isActive(quint32 fid) const;

    /** A fader of the SHOW up on $fid: it plays, added to what plays (it
     *  releases nothing), and nothing else stops it (other scenes, buttons,
     *  releasing the group, Stop all) until its fader lets it go: letGo(). A
     *  $speed above 0 is the speed of this run (setRunSpeed). A $fadeMs of 0
     *  or more instead of the fade in of the group (Parte 2 · 2: back after
     *  a crash, faded in) */
    void hold(quint32 fid, qreal speed = 0.0, int fadeMs = -1);
    /** The fader of $fid at the bottom: it stops */
    void letGo(quint32 fid);
    /** No fader is on $fid any more: it plays on, as any other scene */
    void dropHold(quint32 fid);
    bool isHeld(quint32 fid) const;
    QList<quint32> heldFunctions() const;

    /** Flash scenes play while pressed */
    Q_INVOKABLE void press(quint32 fid);
    Q_INVOKABLE void unpress(quint32 fid);
    /** The flash scenes of this group held pressed now (Live) */
    QSet<quint32> pressedFlashes() const { return m_flashPressed; }

    /** Stop all undone (LiveRecall): $fid plays again in this group, faded
     *  in in $fadeMs (a function in beats: its own fade), releasing nothing
     *  (what played with it comes back too). From $startMs of it (Parte 2 ·
     *  2: a super scene back after a crash, where it would be) */
    void recall(quint32 fid, uint fadeMs, quint32 startMs = 0);

    /** Start the next/previous scene of the group, stopping the current one */
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();

    /** Per scene options: { release, protection, flash, dimmer, speed, phase, size, fadeSpeed }.
     *  dimmer, speed, phase, size and fadeSpeed are live controls (live dials) */
    Q_INVOKABLE QVariantMap options(quint32 fid) const;
    Q_INVOKABLE void setOption(quint32 fid, const QString &key, const QVariant &value);

    /** The release mode in effect, with ReleaseGroupDefault resolved */
    ReleaseMode effectiveRelease(quint32 fid) const;
    Protection protection(quint32 fid) const;
    bool isFlash(quint32 fid) const;
    /** Live dimmer of a scene (0.0 - 1.0), on top of the group master */
    qreal sceneDimmer(quint32 fid) const;
    /** The level a fader of the SHOW gives a scene this group plays (0.0 -
     *  1.0): on top of the master and the dimmer (the group has the one
     *  intensity of the scene). It lasts while the scene plays (1.0 after) */
    void setSceneLevel(quint32 fid, qreal level);
    qreal sceneLevel(quint32 fid) const;
    /** The speed a fader of the SHOW plays a scene of this group at (x0.1 -
     *  x10), instead of its Live speed, which it doesn't change (nothing is
     *  saved). It lasts while the scene plays; the Live speed moved meanwhile
     *  takes over. A scene this group doesn't play: nothing */
    void setRunSpeed(quint32 fid, qreal speed);
    /** The speed $fid plays at: that of its run, or its Live speed */
    qreal speed(quint32 fid) const;
    /** The speed of its run a fader of the SHOW gave it (setRunSpeed), 0
     *  when it has none (Parte 2 · 2: the live snapshot) */
    qreal runSpeed(quint32 fid) const { return m_runSpeeds.value(fid, 0.0); }

    /** $level (0.0 - 1.0) as the intensity of $f through the overrides $ids
     *  it was given (adjusted; those gone with a previous run, new ones). A
     *  super scene has no intensity of its own: an override per track, and
     *  its static values play at $level too. @return its overrides now */
    static QList<int> applyLevel(Doc *doc, Function *f, qreal level, const QList<int> &ids);
    /** Whether a scene waits paused for a second press (start mode "paused") */
    Q_INVOKABLE bool isWaiting(quint32 fid) const;
    QList<quint32> activeFunctions() const;

    bool loadXML(QXmlStreamReader &root);
    bool saveXML(QXmlStreamWriter *doc) const;

signals:
    void nameChanged();
    void colorChanged();
    void exclusiveChanged();
    void fadeTimeChanged();
    void masterChanged();
    void foldedChanged();
    void functionsChanged();
    void activeChanged();

private slots:
    void slotFunctionRunning(quint32 fid);
    void slotFunctionStopped(quint32 fid);
    void slotFunctionRemoved(quint32 fid);
    void slotFunctionReplaced(quint32 fid);
    void slotLoopsFinished(quint32 fid);

private:
    void connectFunction(quint32 fid);
    void disconnectFunction(quint32 fid);
    uint fadeIn() const;
    uint fadeOut() const;
    void step(int direction);
    /** Apply speed, phase and size to a running scene */
    void applyLiveControls(quint32 fid);
    /** start(), releasing the scenes it replaces or not ($release); a
     *  $fadeMs of 0 or more instead of the fade in of the group; from
     *  $startMs of it */
    void startScene(quint32 fid, bool release, int fadeMs = -1, quint32 startMs = 0);
    /** stop(), held or not */
    void stopScene(quint32 fid);
    /** What this group keeps of a scene it played, gone (stopped or not) */
    void forgetScene(quint32 fid);
    /** A scene of this group pressed or started: the selected scene */
    void select(quint32 fid);

private:
    Doc *m_doc;
    quint32 m_id;
    QString m_name;
    QColor m_color;
    bool m_exclusive;
    int m_fadeTime;
    qreal m_master;
    bool m_folded = false;

    QList<quint32> m_functions;
    /** Functions started by this zone */
    QSet<quint32> m_active;
    /** Intensity override IDs, by function ID (a super scene has one per
     *  track: it has no intensity of its own) */
    QHash<quint32, QList<int>> m_intensityOverrides;

    /** The master and the dimmer of the scene $fid on its intensity (on
     *  every track of a super scene, and on its static values) */
    void applyIntensity(quint32 fid);

    struct Options
    {
        int release = ReleaseGroupDefault;
        int protection = ProtectNone;
        bool flash = false;
        qreal dimmer = 1.0;
        qreal speed = 1.0;
        int phase = 0;
        qreal size = 1.0;
        qreal fadeSpeed = 1.0;
    };
    QHash<quint32, Options> m_options;
    /** Overrides of the live controls, by function ID and attribute index */
    QHash<quint32, QHash<int, int>> m_liveOverrides;
    /** Scenes started paused, waiting for a second press */
    QSet<quint32> m_waiting;
    /** The levels of the SHOW faders on the scenes playing (setSceneLevel) */
    QHash<quint32, qreal> m_sceneLevels;
    /** The speeds of the SHOW faders on the scenes playing (setRunSpeed) */
    QHash<quint32, qreal> m_runSpeeds;
    /** The scenes faders of the SHOW hold up (hold()) */
    QSet<quint32> m_held;
    /** The flash scenes pressed in Live (press(), until unpress()) */
    QSet<quint32> m_flashPressed;
    /** The scene started last, for next/previous */
    quint32 m_lastStarted;
};

#endif
