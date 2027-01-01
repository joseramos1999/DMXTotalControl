/*
  DMX Total Control
  pages_test.cpp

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

/**
 * The pages of the program as the user has them: any page of dtc/qml in an
 * offscreen window with a real Core, driven with the mouse, the wheel and
 * the keys.
 */
#include <QtTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QSettings>
#include <QStyleHints>
#include <QPointer>
#include <QDirIterator>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlError>

#include "dtccore.h"
#include "patchmanager.h"
#include "zonemanager.h"
#include "zone.h"
#include "programmer.h"
#include "effecteditor.h"
#include "timelineeditor.h"
#include "cuelisteditor.h"
#include "iomanager.h"
#include "playbackmanager.h"
#include "palettemanager.h"
#include "showsurface.h"
#include "updatechecker.h"
#include "gdtfshare.h"
#include "fixture.h"
#include "scene.h"
#include "doc.h"
#include "audioplugincache.h"
#include "mdnsresponder.h"
#include "drivecontrol.h"
#include "powerguard.h"
#include "appsettings.h"
#include "controlmapper.h"
#include "showversions.h"
#include "showbackup.h"
#include "visualizerlink.h"
#include "livemixer.h"
#include "monitorproperties.h"
#include "qlcfixturedefcache.h"

class Pages_Test : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void dragScrollsLiveGroups();
    void wheelScrollsSideways();
    void dragScrollsSceneList();
    void dragScrollsPatchGroups();
    void dragScrollsPlaybacks();
    void dragScrollsShow();
    void dragScrollsTimeline();
    void listsKeepTheirPlace();
    void foldedGroups();
    void newThingsInSight();
    void liveCueFollowed();
    void scrollBarsSeen();
    void escStopsAll();
    void escClosesTheDialog();
    void escLeavesTheField();
    void formsTakeEnter();
    void recordKeepsTheGroup();
    void typedIsKeptOnSelecting();
    void deletingAsks();
    void saveWithTheSetupLocked();
    void grandMasterTouched();
    void doubleClickGoesHome();
    void channelGridTremble();
    void planDragInMillimetres();
    void heldKeepsPlaying();
    void fingerSwipePlaysNothing();
    void colourPickersFollow();
    void helpStaysOpen();
    void playbacksMove();
    void controlsBetweenSections();
    void columnsKeepTheTable();
    void windowPlaceKept();
    void mappingListFound();
    void stepsTogether();
    void cuesTogether();
    void timelineView();
    void scenesTogether();
    void patchGroupGrows();
    void greyAndCutAreTold();
    void fingerOpensMenus();
    void manyShowPages();
    void allGroupsWide();
    void palettePoolsWide();
    void patchFindsNothing();
    void gridMenuAndUniverse();
    void exactValues();
    void optionsAtHand();
    void sceneOfAMapping();
    void escWithTheManual();
    void escAfterAnotherScene();
    void escAfterAWrongCommand();
    void escStopsAtOnce();
    void playbackPageKept();
    void enterPressesOnce();
    void cancelledDragEnds();
    void wheelWhileDragging();
    void faderHeldOnATable();
    void rulerDoubleClick();
    void columnsLeaveTheSelection();
    void mappingsFollowTheControls();
    void copiedStaysInItsShow();
    void stepsOfAnotherScene();
    void typedStaysWithItsStep();
    void typedStaysWithItsScene();
    void typedStaysWithItsMapping();
    void fadeHandles();
    void longTimes();
    void timelineOfAnotherShow();
    void heldOnScreen();
    void cleanupTestCase();

private:
    std::unique_ptr<QTemporaryDir> m_home;
};

QTEST_MAIN(Pages_Test)

void Pages_Test::initTestCase()
{
    qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    // nothing of this computer, as in Backend_Test::initTestCase() (the
    // reasons are there): its audio, networks, microphone, QML cache, power,
    // Recycle Bin, drives and 3D visualizer
    AudioPluginCache::setDevicesEnabled(false);
    MdnsResponder::setNetworkEnabled(false);
    DriveControl::setInputAllowed(false);
    qputenv("QML_DISK_CACHE", "aot");
    PowerGuard::setReaderForTest([]() {
        PowerGuard::Reading reading;
        reading.usbSuspendAc = 0;
        reading.usbSuspendDc = 0;
        return reading;
    });
    PowerGuard::setExecutionStateHookForTest([](unsigned) { return PowerGuard::EsContinuous; });
    ShowVersions::setDiscardHook([](const QString &file) { return QFile::remove(file); });
    ShowVersions::setOpenFolderHook([](const QString &) { return false; });
    ShowBackup::setVolumesForTest({});
    VisualizerLink::setDefaultsForTest([](const QString &, const QStringList &) { return false; },
                                       []() { return QString(); },
                                       QString("dtc-test-viz-none-%1").arg(QCoreApplication::applicationPid()));
}

/** An empty home for each test: no fixtures, scripts or macros of the user */
void Pages_Test::init()
{
    // (they would fill the log of the program)
    QTest::failOnWarning(QRegularExpression("No such (signal|slot)"));
    m_home = std::make_unique<QTemporaryDir>();
    QVERIFY(m_home->isValid());
    qputenv("USERPROFILE", QDir::toNativeSeparators(m_home->path()).toLocal8Bit());
    qputenv("HOME", QDir::toNativeSeparators(m_home->path()).toLocal8Bit());
}

namespace
{

/** Settings of their own for a test, empty when it starts and cleared after
 *  it (the DtcCore of the test is made after this one, so it goes before):
 *  nothing a previous test or run saved is read again */
struct ScopedTestSettings
{
    QString organization;
    ScopedTestSettings()
        : organization(QCoreApplication::organizationName())
    {
        // (one of its own per test process: several copies of the suite may
        // run at once on one computer)
        QCoreApplication::setOrganizationName(QString("DMXTotalControlCoreTest-%1")
                                              .arg(QCoreApplication::applicationPid()));
        QSettings().clear();
    }
    ~ScopedTestSettings()
    {
        QSettings().clear();
#ifdef Q_OS_WIN
        // (and its key, so that no empty key is left for each run)
        QSettings("HKEY_CURRENT_USER\\Software", QSettings::NativeFormat)
            .remove(QCoreApplication::organizationName());
#endif
        QCoreApplication::setOrganizationName(organization);
    }
};

}

/** A scene with a dimmer at full, in $zone (null: none) */
static Scene *newScene(DtcCore &core, Zone *zone, const QString &name)
{
    if (core.doc()->fixtures().isEmpty())
        core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    Scene *scene = new Scene(core.doc());
    scene->setName(name);
    scene->setValue(core.doc()->fixtures().first()->id(), 0, 255);
    core.doc()->addFunction(scene);
    if (zone != nullptr)
        zone->addFunction(scene->id());
    return scene;
}

/** The item named $name under $from (itself too), the first in the order of
 *  the scene; null when none (a popup open in a window: under its overlay) */
static QQuickItem *quickItemNamed(QQuickItem *from, const QString &name)
{
    if (from == nullptr)
        return nullptr;
    if (from->objectName() == name)
        return from;
    for (QQuickItem *child : from->childItems())
        if (QQuickItem *found = quickItemNamed(child, name))
            return found;
    return nullptr;
}

static bool writeUtf8(const QString &path, const QString &text)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0;
}

/** The Core of the pages shown by PageView */
static DtcCore *s_pageCore = nullptr;
/** One engine and one copy of the sources for all of them: each page is
 *  compiled once (all of them again for each test took minutes) */
static std::unique_ptr<QQmlEngine> s_engine;
static std::unique_ptr<QTemporaryDir> s_dir;

void Pages_Test::cleanupTestCase()
{
    s_engine.reset();
    s_dir.reset();
}

/** The pages of the program as they are in the sources now (all of dtc/qml,
 *  in its folders), with a real Core */
struct Screen
{
    static QQmlEngine *engine()
    {
        if (s_engine == nullptr)
            s_engine = std::make_unique<QQmlEngine>();
        return s_engine.get();
    }
    QStringList warnings;

    explicit Screen(DtcCore *core)
    {
        s_pageCore = core;
        // (the Core and the Theme of the page before)
        engine()->clearSingletons();
        static const bool registered = []() {
            const char *uri = "DMXTotalControl.Backend";
            qmlRegisterSingletonType<DtcCore>(uri, 1, 0, "Core", [](QQmlEngine *, QJSEngine *) -> QObject * {
                QQmlEngine::setObjectOwnership(s_pageCore, QQmlEngine::CppOwnership);
                return s_pageCore;
            });
            qmlRegisterUncreatableType<Zone>(uri, 1, 0, "Zone", "");
            qmlRegisterUncreatableType<UpdateChecker>(uri, 1, 0, "UpdateChecker", "");
            qmlRegisterUncreatableType<GdtfShare>(uri, 1, 0, "GdtfShare", "");
            return true;
        }();
        Q_UNUSED(registered)
        engine()->setOutputWarningsToStandardError(false);
        QObject::connect(engine(), &QQmlEngine::warnings, &m_listens, [this](const QList<QQmlError> &errors) {
            // (the fonts of the program aren't in the test)
            for (const QQmlError &error : errors)
                if (error.toString().contains(QLatin1String("Cannot load font")) == false)
                    warnings << error.toString();
        });
    }
    virtual ~Screen() = default;

    /** The sources as the module of the program. @return "" done, else what failed */
    static QString copySources()
    {
        if (s_dir == nullptr)
        {
            s_dir = std::make_unique<QTemporaryDir>();
            const QString module = s_dir->filePath(QStringLiteral("DMXTotalControl"));
            const QDir source(QStringLiteral(DTC_QML));
            QString qmldir = QStringLiteral("module DMXTotalControl\nsingleton Theme 1.0 Theme.qml\n");
            QDirIterator it(source.path(), { "*.qml", "*.js" }, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext())
            {
                const QString path = it.next();
                const QString name = source.relativeFilePath(path);
                if (QDir().mkpath(QFileInfo(module + QLatin1Char('/') + name).path()) == false ||
                    QFile::copy(path, module + QLatin1Char('/') + name) == false)
                    return name;
                const QFileInfo info(path);
                if (info.suffix() == QLatin1String("qml") && info.baseName() != QLatin1String("Theme"))
                    qmldir += QString("%1 1.0 %2\n").arg(info.baseName(), name);
            }
            if (writeUtf8(module + QStringLiteral("/qmldir"), qmldir) == false)
                return QStringLiteral("qmldir");
            engine()->addImportPath(s_dir->path());
        }
        return QString();
    }

    /** What the hand is on */
    virtual QQuickWindow *window() = 0;

    QQuickItem *item(const QString &name, QQuickItem *from = nullptr)
    {
        return quickItemNamed(from != nullptr ? from : window()->contentItem(), name);
    }
    /** The menus, pop-ups and their items named $name, also the ones of the
     *  delegates */
    QList<QObject *> objects(const char *name)
    {
        QList<QObject *> found;
        std::function<void(QQuickItem *)> look = [&](QQuickItem *from) {
            if (from->objectName() == QLatin1String(name) && found.contains(from) == false)
                found.append(from);
            for (QObject *o : from->findChildren<QObject *>(QLatin1String(name)))
                if (found.contains(o) == false)
                    found.append(o);
            for (QQuickItem *child : from->childItems())
                look(child);
        };
        look(window()->contentItem());
        return found;
    }
    static QPoint at(QQuickItem *item, qreal x, qreal y)
    {
        return item == nullptr ? QPoint(-1, -1) : item->mapToScene(QPointF(x, y)).toPoint();
    }
    static QPoint centre(QQuickItem *item)
    {
        return item == nullptr ? QPoint(-1, -1) : at(item, item->width() / 2, item->height() / 2);
    }
    /** What was made visible is drawn (and takes a press) */
    void nextFrame()
    {
        QSignalSpy frames(window(), &QQuickWindow::frameSwapped);
        window()->update();
        frames.wait(3000);
    }
    /** The left button pressed at $from and dragged to $to, still held */
    void dragTo(const QPoint &from, const QPoint &to)
    {
        QTest::mouseMove(window(), from);
        QTest::mousePress(window(), Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; step++)
            QTest::mouseMove(window(), from + (to - from) * step / 10, 5);
    }
    void release(const QPoint &point)
    {
        QTest::mouseRelease(window(), Qt::LeftButton, Qt::NoModifier, point);
    }
    /** The press is taken away in the middle of a drag (the window loses the
     *  mouse) while $scroll moves: nothing moves any more. @return "" done,
     *  else what failed */
    QString cancelDrag(const std::function<qreal()> &scroll)
    {
        const qreal before = scroll();
        if (QTest::qWaitFor([&]() { return qAbs(scroll() - before) > 5; }, 3000) == false)
            return QStringLiteral("it did not scroll");
        QQuickItem *grabber = window()->mouseGrabberItem();
        if (grabber == nullptr)
            return QStringLiteral("nothing is pressed");
        grabber->ungrabMouse();
        const qreal there = scroll();
        QTest::qWait(200);
        return scroll() == there ? QString() : QStringLiteral("it goes on");
    }
    /** The wheel, $notches towards the user (< 0: away) */
    void wheel(const QPoint &point, int notches)
    {
        QTest::mouseMove(window(), point);
        QWheelEvent event(QPointF(point), QPointF(window()->mapToGlobal(point)), QPoint(), QPoint(0, -120 * notches), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(window(), &event);
    }

private:
    QObject m_listens;
};

/** Any page, on a window of its own */
struct PageView : Screen
{
    QQuickView view { engine(), nullptr };

    explicit PageView(DtcCore *core) : Screen(core) { }
    QQuickWindow *window() override { return &view; }

    /** Shows $qml, the content of an Item as big as the window ($size): the
     *  pages are there by their name. @return "" done, else what failed */
    QString open(const QString &qml, const QSize &size)
    {
        const QString copied = copySources();
        if (copied.isEmpty() == false)
            return copied;
        // (each page in a folder of its own: the engine keeps what it compiled
        // and what each folder has)
        static int pages = 0;
        const QString page = s_dir->filePath(QString("page%1/page.qml").arg(++pages));
        if (QDir().mkpath(QFileInfo(page).path()) == false || writeUtf8(page, QStringLiteral("import QtQuick\nimport QtQuick.Controls\nimport DMXTotalControl\nimport DMXTotalControl.Backend\nItem {\n%1\n}\n").arg(qml)) == false)
            return QStringLiteral("page.qml");

        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(size);
        view.setSource(QUrl::fromLocalFile(page));
        QStringList errors;
        for (const QQmlError &error : view.errors())
            errors << error.toString();
        if (view.status() != QQuickView::Ready)
            return errors.join('\n');
        view.show();
        return QTest::qWaitForWindowExposed(&view) ? QString() : QStringLiteral("window");
    }
};

/** The whole program: Main.qml */
struct Program : Screen
{
    std::unique_ptr<QObject> root;

    explicit Program(DtcCore *core) : Screen(core) { }
    QQuickWindow *window() override { return qobject_cast<QQuickWindow *>(root.get()); }

    /** @return "" done, else what failed */
    QString open()
    {
        const QString copied = copySources();
        if (copied.isEmpty() == false)
            return copied;
        // (never the first steps, that only come once)
        s_pageCore->settings()->setGuideShown(true);
        qApp->installEventFilter(s_pageCore->mapping());
        QQmlComponent component(engine(), QUrl::fromLocalFile(s_dir->filePath(QStringLiteral("DMXTotalControl/Main.qml"))));
        root.reset(component.create());
        if (window() == nullptr)
            return component.errorString();
        window()->requestActivate();
        return QTest::qWaitForWindowActive(window()) ? QString() : QStringLiteral("window");
    }
    /** The object named $name (a dialog, a panel: no item of the window) */
    QObject *object(const char *name)
    {
        return root->findChild<QObject *>(QLatin1String(name));
    }
    void key(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::keyClick(window(), key, modifiers);
    }
    void type(const QByteArray &text)
    {
        for (const char c : text)
            QTest::keyClick(window(), c);
    }
};

/** The names of the groups, in their order */
static QString zoneNames(DtcCore &core)
{
    QStringList names;
    for (int i = 0; i < core.zones()->rowCount(); i++)
        names << core.zones()->zone(i)->name();
    return names.join(QLatin1Char(' '));
}

/** «Directo»: a group and a scene dragged to the edge go on to what was out
 *  of sight, also with the hand still there */
void Pages_Test::dragScrollsLiveGroups()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 8; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    QList<quint32> scenes;
    for (int i = 0; i < 40; i++)
        scenes << newScene(core, core.zones()->zone(0), QString("S%1").arg(i))->id();
    PageView page(&core);
    QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
    QQuickItem *flick = page.item("liveGroups");
    QVERIFY(flick != nullptr);
    auto group = [&page](int i) { return page.item(QString("liveGroup%1").arg(i)); };
    auto left = [flick]() { return flick->property("contentX").toDouble(); };
    const qreal end = flick->property("contentWidth").toDouble() - flick->width();
    QVERIFY(end > 1000);

    // the first group, held at the right edge: the groups go by up to the last
    const QPoint grip = PageView::centre(page.item("groupGrip", group(0)));
    const QPoint edge(890, 300);
    page.dragTo(grip, edge);
    QTRY_COMPARE_WITH_TIMEOUT(left(), end, 10000);
    // ... and it goes to the one under it now, though the hand didn't move
    // since: at the edge, the last one is behind the tile of a new group
    const QPoint last = PageView::centre(group(7));
    QTest::mouseMove(&page.view, last);
    QTest::qWait(50);
    page.release(last);
    QTRY_COMPARE(zoneNames(core), QString("G2 G3 G4 G5 G6 G7 G8 G1"));

    // back to the first place: the left edge
    page.nextFrame();
    page.dragTo(PageView::centre(page.item("groupGrip", group(7))), QPoint(20, 300));
    QTRY_COMPARE_WITH_TIMEOUT(left(), 0.0, 10000);
    QTest::qWait(100);
    page.release(QPoint(20, 300));
    QTRY_COMPARE(zoneNames(core), QString("G1 G2 G3 G4 G5 G6 G7 G8"));
    // ... let go: nothing moves any more
    QTest::qWait(200);
    QCOMPARE(left(), 0.0);

    // taken near an edge, it doesn't run away: only going nearer to it does
    QVERIFY(flick->setProperty("contentX", 312.0));
    page.nextFrame();
    const QPoint close = PageView::centre(page.item("groupGrip", group(1)));
    QVERIFY(close.x() < 56);
    page.dragTo(close, close + QPoint(0, 30));
    QTest::qWait(300);
    QCOMPARE(left(), 312.0);
    page.release(close + QPoint(0, 30));
    QCOMPARE(zoneNames(core), QString("G1 G2 G3 G4 G5 G6 G7 G8"));
    QVERIFY(flick->setProperty("contentX", 0.0));
    page.nextFrame();

    // a scene to the end of its long group: held at the bottom of the list
    QQuickItem *grid = page.item("groupScenes", group(0));
    QVERIFY(grid != nullptr);
    QVERIFY(grid->property("contentHeight").toDouble() > 2 * grid->height());
    const QPoint tile = PageView::at(grid, 40, 30);
    QTest::mouseMove(&page.view, tile);
    page.nextFrame();
    const QPoint bottom = PageView::at(grid, 40, grid->height() - 2);
    page.dragTo(PageView::centre(page.item("sceneGrip", grid)), bottom);
    QTRY_VERIFY_WITH_TIMEOUT(grid->property("atYEnd").toBool(), 10000);
    QTest::qWait(100);
    page.release(bottom);
    // (on «Añadir escenas», after the last scene)
    QTRY_COMPARE(core.zones()->zone(0)->functionIDs().last(), scenes.first());
    // ... the groups didn't move sideways
    QCOMPARE(left(), 0.0);

    // a scene to a group out of sight
    grid = page.item("groupScenes", group(0));
    QVERIFY(QMetaObject::invokeMethod(grid, "positionViewAtBeginning"));
    page.nextFrame();
    QTest::mouseMove(&page.view, tile + QPoint(1, 1));
    page.nextFrame();
    page.dragTo(PageView::centre(page.item("sceneGrip", grid)), edge);
    QTRY_COMPARE_WITH_TIMEOUT(left(), end, 10000);
    const QPoint there = PageView::centre(group(7));
    QTest::mouseMove(&page.view, there);
    QTest::qWait(50);
    page.release(there);
    QTRY_COMPARE(core.zones()->zone(7)->functionIDs(), QList<quint32>({ scenes.at(1) }));
    QCOMPARE(page.warnings.join('\n'), QString());
}


/** The wheel over lists that only go sideways moves them; a list in them that
 *  goes up and down keeps it, also at its end */
void Pages_Test::wheelScrollsSideways()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 8; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    for (int i = 0; i < 40; i++)
        newScene(core, core.zones()->zone(0), QString("S%1").arg(i));
    {
        PageView page(&core);
        QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
        QQuickItem *flick = page.item("liveGroups");
        QVERIFY(flick != nullptr);
        auto left = [flick]() { return flick->property("contentX").toDouble(); };
        QQuickItem *grid = page.item("groupScenes", page.item("liveGroup0"));
        QVERIFY(grid != nullptr);

        // over the scenes of a long group: they move, not the groups
        const QPoint scenes = PageView::centre(grid);
        page.wheel(scenes, 2);
        QTRY_VERIFY(grid->property("contentY").toDouble() > 0);
        QVERIFY(QMetaObject::invokeMethod(grid, "positionViewAtEnd"));
        page.wheel(scenes, 2);
        QTest::qWait(200);
        QCOMPARE(left(), 0.0);

        // over its title, or a group whose scenes all fit: the groups
        page.wheel(PageView::centre(page.item("groupGrip", page.item("liveGroup0"))), 1);
        QTRY_COMPARE(left(), 120.0);
        page.wheel(PageView::centre(page.item("liveGroup2")), 1);
        QTRY_COMPARE(left(), 240.0);
        // ... and back, never past the first one
        page.wheel(PageView::centre(page.item("liveGroup2")), -5);
        QTRY_COMPARE(left(), 0.0);
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    // the playbacks, and the tabs of their pages
    core.playbacks()->setSlotsPerPage(20);
    for (int i = 0; i < 20; i++)
        core.playbacks()->addPage(QString("A page %1").arg(i));
    PageView page(&core);
    QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(900, 650)), QString());
    for (const char *name : { "playbackStrips", "playbackTabs" })
    {
        QQuickItem *list = page.item(name);
        QVERIFY2(list != nullptr, name);
        QVERIFY2(list->property("contentWidth").toDouble() > list->width() + 100, name);
        QVERIFY(list->setProperty("contentX", 0.0));
        page.wheel(PageView::centre(list), 1);
        QTRY_VERIFY2(list->property("contentX").toDouble() > 0, name);
    }
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A scene dragged in the list of scenes, to a folder out of sight: also when
 *  its own row goes out of sight on the way */
void Pages_Test::dragScrollsSceneList()
{
    ScopedTestSettings settings;
    DtcCore core;
    QVariantList scenes;
    for (int i = 0; i < 60; i++)
        scenes << int(newScene(core, nullptr, QString("S%1").arg(i))->id());
    QVERIFY(core.addSceneFolder("A"));
    QVERIFY(core.addSceneFolder("B"));
    core.setFunctionFolder(scenes.mid(0, 30), "A");
    core.setFunctionFolder(scenes.mid(30), "B");
    auto folderOf = [&core](int id) {
        for (const QVariant &f : core.functions())
            if (f.toMap().value("id").toInt() == id)
                return f.toMap().value("folder").toString();
        return QString("gone");
    };
    PageView page(&core);
    QCOMPARE(page.open("SceneBrowser { anchors.fill: parent }", QSize(300, 500)), QString());
    QQuickItem *list = page.item("sceneList");
    QVERIFY(list != nullptr);
    QVERIFY(QMetaObject::invokeMethod(list, "positionViewAtEnd"));
    page.nextFrame();
    const int last = scenes.last().toInt();
    const QPoint top = PageView::at(list, 150, 6);
    page.dragTo(PageView::centre(page.item(QString("row:f:B/%1").arg(last))), top);
    QTRY_VERIFY_WITH_TIMEOUT(list->property("atYBeginning").toBool(), 10000);
    // let go there without moving the hand: the folder that came under it
    QTest::qWait(100);
    page.release(top);
    QTRY_COMPARE(folderOf(last), QString("A"));
    // ... and it is over: another click only chooses a scene
    QCOMPARE(folderOf(scenes.first().toInt()), QString("A"));
    QCOMPARE(folderOf(scenes.at(58).toInt()), QString("B"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A fixture group dragged by its grip in Patch, to a place out of sight */
void Pages_Test::dragScrollsPatchGroups()
{
    ScopedTestSettings settings;
    DtcCore core;
    QCOMPARE(core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1), 1);
    const QVariantList one({ core.doc()->fixtures().first()->id() });
    for (int i = 0; i < 30; i++)
        core.patch()->createGroup(QString("T%1").arg(i, 2, 10, QLatin1Char('0')), one);
    auto name = [&core](int i) { return core.patch()->groups().at(i).toMap().value("name").toString(); };
    QCOMPARE(name(0), QString("T00"));
    PageView page(&core);
    QCOMPARE(page.open("PatchPage { anchors.fill: parent }", QSize(1100, 650)), QString());
    QQuickItem *list = page.item("patchGroups");
    QVERIFY(list != nullptr);
    QVERIFY(list->property("contentHeight").toDouble() > list->height() + 200);
    const QPoint bottom = PageView::at(list, 14, list->height() - 3);
    page.dragTo(PageView::centre(page.item("patchGroupGrip", list)), bottom);
    QTRY_VERIFY_WITH_TIMEOUT(list->property("atYEnd").toBool(), 10000);
    QTest::qWait(100);
    page.release(bottom);
    QTRY_COMPARE(name(29), QString("T00"));
    QCOMPARE(name(0), QString("T01"));
    // the list stays where the group was left
    QTest::qWait(100);
    QVERIFY(list->property("atYEnd").toBool());
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A scene of the list (at the right of the playbacks) to a playback out of
 *  sight: on its way they stay, held at their edge they move */
void Pages_Test::dragScrollsPlaybacks()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.playbacks()->setSlotsPerPage(20);
    const int scene = int(newScene(core, nullptr, "A scene")->id());
    PageView page(&core);
    QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent; assignOpen: true }", QSize(900, 650)), QString());
    QQuickItem *strips = page.item("playbackStrips");
    QVERIFY(strips != nullptr);
    auto left = [strips]() { return strips->property("contentX").toDouble(); };
    const qreal end = strips->property("contentWidth").toDouble() - strips->width();
    QVERIFY(end > 500);
    const QPoint from = PageView::centre(page.item(QString("row:/%1").arg(scene)));
    const QPoint out = PageView::at(strips, strips->width() + 8, 60);
    page.dragTo(from, out);
    QTest::qWait(200);
    QCOMPARE(left(), 0.0);
    const QPoint edge = PageView::at(strips, strips->width() - 4, 60);
    QTest::mouseMove(&page.view, PageView::centre(strips));
    QTest::qWait(100);
    QCOMPARE(left(), 0.0);
    QTest::mouseMove(&page.view, edge);
    QTRY_COMPARE_WITH_TIMEOUT(left(), end, 10000);
    QTest::qWait(100);
    page.release(edge);
    QTRY_COMPARE(core.playbacks()->functionAt(0, 19), scene);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The SHOW being edited: a button dragged to a cell out of sight (the page
 *  moves, then the table) */
void Pages_Test::dragScrollsShow()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "A scene");
    ShowSurface *surface = core.surface();
    QCOMPARE(surface->addPage("P", "buttons"), 0);
    const QString sid = surface->pages().at(0).toMap().value("root").toMap().value("id").toString();
    surface->updateSection(0, sid, { { "cols", 24 }, { "rows", 2 } });
    surface->setItem(0, sid, 0, { { "action", "scene" }, { "functionId", int(scene->id()) }, { "color", "#ff0000" } });
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { anchors.fill: parent; editing: true }", QSize(900, 600)), QString());
    QQuickItem *area = page.item("showPageArea");
    QQuickItem *table = page.item("sectionTable");
    QVERIFY(area != nullptr && table != nullptr);
    QVERIFY(area->property("contentWidth").toDouble() > area->width() + 200);
    QVERIFY(table->property("contentWidth").toDouble() > table->width() + 200);
    const QPoint edge = PageView::at(area, area->width() - 4, 100);
    page.dragTo(PageView::centre(page.item("cell0")), edge);
    QTRY_VERIFY_WITH_TIMEOUT(area->property("atXEnd").toBool() && table->property("atXEnd").toBool(), 10000);
    // (the edge is the margin of the section: onto the last cell, now in sight)
    const QPoint last = PageView::centre(page.item("cell23"));
    QTest::mouseMove(&page.view, last);
    QTest::qWait(50);
    page.release(last);
    QTRY_COMPARE(surface->item(0, sid, 23).value("functionId", -1).toInt(), int(scene->id()));
    QVERIFY(surface->item(0, sid, 0).value("functionId", -1).toInt() < 0);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The timeline of a super scene: a block, its edge, the rectangle and a scene
 *  of the list go on to what was out of sight. A click with a trembling hand
 *  moves nothing */
void Pages_Test::dragScrollsTimeline()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "A scene");
    const quint32 song = quint32(core.effects()->createSuperScene("Song", -1));
    TimelineEditor *timeline = core.timeline();
    while (timeline->show(song).value("tracks").toList().count() < 12)
        timeline->addTrack(song);
    auto track = [&](int row) { return timeline->show(song).value("tracks").toList().at(row).toMap(); };
    auto blockOf = [&](int id, int *row = nullptr) {
        for (int i = 0; i < 12; i++)
            for (const QVariant &b : track(i).value("blocks").toList())
                if (b.toMap().value("id").toInt() == id)
                {
                    if (row != nullptr)
                        *row = i;
                    return b.toMap();
                }
        return QVariantMap();
    };
    const int a = timeline->addBlock(song, track(0).value("id").toInt(), scene->id(), 1234);
    timeline->resizeBlock(song, a, 1234, 3000);
    const int distant = timeline->addBlock(song, track(1).value("id").toInt(), scene->id(), 25000);
    timeline->resizeBlock(song, distant, 25000, 2000);
    PageView page(&core);
    QCOMPARE(page.open(QString("SuperSceneEditor { objectName: \"editor\"; anchors.fill: parent; info: ({ id: %1 }) }").arg(song),
                       QSize(1000, 600)), QString());
    QQuickItem *editor = page.item("editor");
    QQuickItem *grid = page.item("timelineGrid");
    QQuickItem *tracks = page.item("timelineTracks");
    QVERIFY(editor != nullptr && grid != nullptr && tracks != nullptr);
    auto scroll = [editor]() { return editor->property("scrollX").toDouble(); };
    const qreal px = editor->property("pxPerMs").toDouble();
    auto block = [&](int id) { return page.item(QString("block%1").arg(id)); };

    // a click with a trembling hand (the snap is on: 1234 is off the grid)
    QPoint at = PageView::centre(block(a));
    page.dragTo(at, at + QPoint(3, 1));
    page.release(at + QPoint(3, 1));
    QCOMPARE(blockOf(a).value("start").toInt(), 1234);
    QCOMPARE(editor->property("selectedBlocks").toList(), QVariantList({ a }));

    // the block to the right edge: the time goes by under it
    QVERIFY(editor->setProperty("snapOn", false));
    const QPoint right = PageView::at(grid, grid->width() - 3, at.y() - PageView::at(grid, 0, 0).y());
    const qreal held = (at.x() - PageView::at(grid, 0, 0).x()) / px - 1234;
    page.dragTo(at, right);
    QTRY_VERIFY_WITH_TIMEOUT(scroll() > 300, 10000);
    page.release(right);
    const qreal wanted = (scroll() + grid->width() - 3) / px - held;
    QVERIFY2(qAbs(blockOf(a).value("start").toDouble() - wanted) < 60,
             qPrintable(QString("%1 %2").arg(blockOf(a).value("start").toDouble()).arg(wanted)));
    // ... let go: it stays
    const qreal after = scroll();
    QTest::qWait(150);
    QCOMPARE(scroll(), after);

    // ... and down, to the last track
    QVERIFY(tracks->property("contentHeight").toDouble() > tracks->height() + 100);
    page.nextFrame();
    // (its middle is under the scroll bar of the tracks)
    at = PageView::at(block(a), 20, block(a)->height() / 2);
    const QPoint down(at.x(), PageView::at(tracks, 0, tracks->height() - 3).y());
    page.dragTo(at, down);
    QTRY_VERIFY_WITH_TIMEOUT(tracks->property("atYEnd").toBool(), 10000);
    QTest::qWait(50);
    page.release(down);
    int row = -1;
    blockOf(a, &row);
    QCOMPARE(row, 11);

    // its right edge: longer
    page.nextFrame();
    QVERIFY(editor->setProperty("scrollX", scroll() + 300));
    page.nextFrame();
    at = PageView::at(block(a), block(a)->width() - 3, block(a)->height() / 2);
    const int start = blockOf(a).value("start").toInt();
    const qreal before = scroll();
    page.dragTo(at, QPoint(right.x(), at.y()));
    QTRY_VERIFY_WITH_TIMEOUT(scroll() > before + 200, 10000);
    page.release(QPoint(right.x(), at.y()));
    QCOMPARE(blockOf(a).value("start").toInt(), start);
    const qreal length = (scroll() + grid->width() - 3) / px - start;
    QVERIFY(qAbs(blockOf(a).value("duration").toDouble() - length) < 120);

    // the rectangle, from the start of the time to a block out of sight
    QVERIFY(editor->setProperty("scrollX", 0.0));
    QVERIFY(tracks->setProperty("contentY", 0.0));
    QVERIFY(QMetaObject::invokeMethod(editor, "selectOnly", Q_ARG(QVariant, -1), Q_ARG(QVariant, -1)));
    page.nextFrame();
    QQuickItem *empty = page.item("trackArea1");
    QVERIFY(empty != nullptr);
    at = PageView::at(empty, 60, 6);
    const QPoint far1(right.x(), at.y() + 20);
    page.dragTo(at, far1);
    QTRY_VERIFY_WITH_TIMEOUT(scroll() + grid->width() > 27000 * px, 10000);
    page.release(far1);
    QCOMPARE(editor->property("selectedBlocks").toList(), QVariantList({ distant }));

    // a scene of the list, to a time out of sight
    QVERIFY(editor->setProperty("scrollX", 0.0));
    page.nextFrame();
    const QPoint from = PageView::centre(page.item(QString("row:/%1").arg(scene->id())));
    page.dragTo(from, PageView::at(empty, empty->width() / 2, 20));
    QTest::qWait(100);
    QCOMPARE(scroll(), 0.0);
    QTest::mouseMove(&page.view, far1);
    QTRY_VERIFY_WITH_TIMEOUT(scroll() > 300, 10000);
    page.release(far1);
    QTRY_COMPARE(track(1).value("blocks").toList().count(), 2);
    int dropped = -1;
    for (const QVariant &b : track(1).value("blocks").toList())
        if (b.toMap().value("id").toInt() != distant)
            dropped = b.toMap().value("start").toInt();
    QVERIFY(qAbs(dropped - (scroll() + grid->width() - 3) / px) < 60);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A change of what a list shows leaves it where it was (it went back to its
 *  top), and the row being used is still the same one */
void Pages_Test::listsKeepTheirPlace()
{
    ScopedTestSettings settings;
    DtcCore core;
    QList<Scene *> scenes;
    for (int i = 0; i < 60; i++)
        scenes << newScene(core, nullptr, QString("S%1").arg(i, 2, 10, QLatin1Char('0')));
    // the list $name of page $qml, near its end; $change; it is there yet
    auto stays = [&core](const QString &qml, const QString &name, const std::function<void(PageView &)> &change, bool sameRow) {
        PageView page(&core);
        const QString error = page.open(qml, QSize(1100, 650));
        if (error.isEmpty() == false)
            return error;
        QQuickItem *list = page.item(name);
        if (list == nullptr)
            return QString("no list");
        const qreal room = list->property("contentHeight").toDouble() - list->height();
        if (room < 150)
            return QString("it all fits: %1").arg(room);
        list->setProperty("contentY", list->property("originY").toDouble() + 100);
        page.nextFrame();
        QQuickItem *middle = nullptr;
        QMetaObject::invokeMethod(list, "itemAt", Q_RETURN_ARG(QQuickItem *, middle),
                                  Q_ARG(qreal, 20), Q_ARG(qreal, list->property("contentY").toDouble() + list->height() / 2));
        const QPointer<QQuickItem> row(middle);
        change(page);
        QTest::qWait(80);
        page.nextFrame();
        const qreal y = list->property("contentY").toDouble() - list->property("originY").toDouble();
        if (qAbs(y - 100) > 0.5)
            return QString("moved to %1").arg(y);
        if (sameRow && row.isNull())
            return QString("another row");
        return page.warnings.join('\n');
    };

    // the scenes, in folders: one folded, one renamed
    QVariantList half;
    for (int i = 0; i < 30; i++)
        half << int(scenes.at(i)->id());
    core.setFunctionFolder(half, "A");
    QCOMPARE(stays("SceneBrowser { objectName: \"browser\"; anchors.fill: parent }", "sceneList", [](PageView &page) {
        QMetaObject::invokeMethod(page.item("browser"), "toggleSection", Q_ARG(QVariant, QString("f-")));
    }, false), QString());
    QCOMPARE(stays("SceneBrowser { anchors.fill: parent }", "sceneList", [&](PageView &) {
        core.renameFunction(scenes.at(50)->id(), "Another name");
    }, false), QString());

    // the scenes of a group in Live: moved, one more
    Zone *zone = core.zones()->addZone("G");
    for (int i = 0; i < 40; i++)
        zone->addFunction(scenes.at(i)->id());
    QCOMPARE(stays("LivePage { anchors.fill: parent }", "groupScenes", [&](PageView &) {
        core.zones()->moveScene(0, scenes.at(30)->id(), 0, 20);
        core.zones()->moveScene(0, scenes.at(5)->id(), 0, -1);
        zone->addFunction(scenes.at(45)->id());
    }, false), QString());

    // the fixture groups
    for (int i = 0; i < 30; i++)
        core.patch()->createGroup(QString("T%1").arg(i, 2, 10, QLatin1Char('0')), { core.doc()->fixtures().first()->id() });
    QCOMPARE(stays("PatchPage { anchors.fill: parent }", "patchGroups", [&](PageView &) {
        core.patch()->renameGroup(core.patch()->groups().at(20).toMap().value("id").toUInt(), "Another");
        core.patch()->moveGroup(12, 13);
    }, true), QString());

    // the universes
    for (int i = 0; i < 12; i++)
        core.io()->addUniverse();
    QCOMPARE(stays("OutputsPage { anchors.fill: parent }", "universeList", [&](PageView &) {
        core.io()->setUniverseName(8, "Another");
    }, true), QString());

    // the steps of a scene: a time changed is the field still there
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    const int steps = core.effects()->createSteps("Steps");
    for (int i = 0; i < 25; i++)
        QVERIFY(core.effects()->addStep(quint32(steps), -1));
    QCOMPARE(stays(QString("StepsEditor { id: steps; anchors.fill: parent; property int again: 0; info: { again; return Core.effects.info(%1) } }"
                           "Connections { target: Core.effects; function onEdited() { steps.again++ } }").arg(steps), "stepList", [&](PageView &) {
        core.effects()->setStepTimes(quint32(steps), { 7 }, 1500, -1, -1);
    }, true), QString());
}

/** «Directo»: a folded group is stopped and moved as an unfolded one, and a
 *  click on the grip of a scene plays it, as the rest of its button */
void Pages_Test::foldedGroups()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 4; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    Zone *zone = core.zones()->zone(0);
    const quint32 scene = newScene(core, zone, "S")->id();
    PageView page(&core);
    QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
    auto group = [&page](int i) { return page.item(QString("liveGroup%1").arg(i)); };

    // a click on the grip of its scene
    const QPoint tile = PageView::at(page.item("groupScenes", group(0)), 40, 30);
    QTest::mouseMove(&page.view, tile);
    page.nextFrame();
    const QPoint grip = PageView::centre(page.item("sceneGrip", group(0)));
    QTest::mouseMove(&page.view, grip);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, grip);
    QTRY_COMPARE(zone->activeCount(), 1);

    // folded: its stop
    core.zones()->setAllFolded(true);
    page.nextFrame();
    QQuickItem *stop = page.item("foldedStop", group(0));
    QVERIFY(stop != nullptr);
    QVERIFY(stop->isEnabled());
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(stop));
    QTRY_COMPARE(zone->activeCount(), 0);
    QTRY_VERIFY(stop->isEnabled() == false);

    // ... and its grip
    const QPoint there = PageView::centre(group(2));
    page.dragTo(PageView::centre(page.item("foldedGrip", group(0))), there);
    page.release(there);
    QTRY_COMPARE(zoneNames(core), QString("G2 G3 G1 G4"));
    QCOMPARE(core.zones()->zone(2)->functionIDs(), QList<quint32>({ scene }));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** $child, an item of $list, is seen whole in it */
static bool inSight(QQuickItem *child, QQuickItem *list)
{
    if (child == nullptr || list == nullptr)
        return false;
    const QRectF rect = child->mapRectToItem(list, QRectF(0, 0, child->width(), child->height()));
    return QRectF(-1, -1, list->width() + 2, list->height() + 2).contains(rect);
}

/** What is made or chosen comes into sight in its list */
void Pages_Test::newThingsInSight()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 60, 0, 1);
    for (int i = 1; i <= 8; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    {
        // a new group in Live
        PageView page(&core);
        QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("newGroup")));
        QCOMPARE(core.zones()->rowCount(), 9);
        QTRY_VERIFY(inSight(page.item("liveGroup8"), page.item("liveGroups")));
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    {
        // the page of playbacks shown, whoever changes it
        for (int i = 0; i < 20; i++)
            core.playbacks()->addPage(QString("A page %1").arg(i));
        PageView page(&core);
        QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(900, 650)), QString());
        QQuickItem *tabs = page.item("playbackTabs");
        for (int i : { 20, 9, 0 })
        {
            core.playbacks()->setCurrentPage(i);
            QTRY_VERIFY2(inSight(page.item(QString("playbackTab%1").arg(i)), tabs), qPrintable(QString::number(i)));
        }
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    {
        // a cue recorded, a step added
        const int list = core.cuelists()->create("Cues");
        for (int i = 2; i <= 40; i++)
            QVERIFY(core.cuelists()->recordCue(quint32(list), QString::number(i)) >= 0);
        PageView page(&core);
        QCOMPARE(page.open(QString("CuelistView { objectName: \"view\"; anchors.fill: parent; info: ({ id: %1 }) }").arg(list), QSize(1100, 600)), QString());
        QQuickItem *view = page.item("view");
        QQuickItem *cues = page.item("cueList");
        QVERIFY(cues != nullptr);
        for (int i : { 39, 0 })
        {
            QVERIFY(QMetaObject::invokeMethod(view, "recorded", Q_ARG(QVariant, i)));
            QTRY_VERIFY2(inSight(page.item(QString("cue%1").arg(i)), cues), qPrintable(QString::number(i)));
        }
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    {
        const int steps = core.effects()->createSteps("Steps");
        for (int i = 0; i < 25; i++)
            QVERIFY(core.effects()->addStep(quint32(steps), -1));
        PageView page(&core);
        QCOMPARE(page.open(QString("StepsEditor { objectName: \"steps\"; id: steps; anchors.fill: parent; property int again: 0; info: { again; return Core.effects.info(%1) } }"
                                   "Connections { target: Core.effects; function onEdited() { steps.again++ } }").arg(steps), QSize(1100, 600)), QString());
        QQuickItem *editor = page.item("steps");
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(QVariant, 25), Q_ARG(QVariant, 0)));
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("addStep")));
        QTRY_VERIFY(inSight(page.item("step26"), page.item("stepList")));
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    {
        // the fixture NEXT goes to, in Program
        core.programmer()->clear();
        core.programmer()->clearSelection();
        PageView page(&core);
        QCOMPARE(page.open("ProgrammerPage { anchors.fill: parent }", QSize(1200, 700)), QString());
        QQuickItem *grid = page.item("programFixtures");
        QVERIFY(grid != nullptr);
        for (int i = 0; i < 45; i++)
            core.programmer()->nextFixture();
        QTRY_VERIFY(inSight(page.item("programFixture44"), grid));
        for (int i = 0; i < 44; i++)
            core.programmer()->previousFixture();
        QTRY_VERIFY(inSight(page.item("programFixture0"), grid));
        QCOMPARE(page.warnings.join('\n'), QString());
    }
}

/** The selected playback: the live cue stays in sight as the list goes on, but
 *  not while somebody looks at others */
void Pages_Test::liveCueFollowed()
{
    ScopedTestSettings settings;
    DtcCore core;
    newScene(core, nullptr, "S");
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    const int list = core.cuelists()->create("Cues");
    for (int i = 2; i <= 40; i++)
        QVERIFY(core.cuelists()->recordCue(quint32(list), QString::number(i)) >= 0);
    core.playbacks()->assign(0, 0, list);
    core.playbacks()->select(0, 0);
    PageView page(&core);
    QCOMPARE(page.open("SelectedCuelist { anchors.fill: parent }", QSize(700, 400)), QString());
    QQuickItem *cues = page.item("selectedCues");
    QVERIFY(cues != nullptr);
    auto live = [&]() { return core.playbacks()->functionStatus(list).value("cue", -1).toInt(); };

    // it goes on, or jumps: followed
    core.playbacks()->goTo(0, 0, 30);
    QTRY_COMPARE(live(), 30);
    QTRY_VERIFY(inSight(page.item("selectedCue30"), cues));

    // looking at the first ones: they stay
    QVERIFY(QMetaObject::invokeMethod(cues, "positionViewAtBeginning"));
    page.nextFrame();
    const qreal top = cues->property("contentY").toDouble();
    core.playbacks()->go(0, 0);
    QTRY_COMPARE(live(), 31);
    QTest::qWait(150);
    QCOMPARE(cues->property("contentY").toDouble(), top);

    // back with the live one: followed again
    QVERIFY(QMetaObject::invokeMethod(cues, "positionViewAtIndex", Q_ARG(int, 31), Q_ARG(int, 0)));
    page.nextFrame();
    core.playbacks()->goTo(0, 0, 2);
    QTRY_COMPARE(live(), 2);
    QTRY_VERIFY(inSight(page.item("selectedCue2"), cues));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Every list that goes on out of sight says so with its bar, also before
 *  anybody moves it; one that fits has none */
void Pages_Test::scrollBarsSeen()
{
    // one kind of bar in all the program
    QStringList others;
    QDirIterator it(QStringLiteral(DTC_QML), { "*.qml" }, QDir::Files, QDirIterator::Subdirectories);
    static const QRegularExpression bare(QStringLiteral("(?<![A-Za-z])ScrollBar\\s*\\{"));
    while (it.hasNext())
    {
        QFile file(it.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        if (QString::fromUtf8(file.readAll()).contains(bare) && it.fileName() != QLatin1String("AppScrollBar.qml"))
            others << it.fileName();
    }
    QCOMPARE(others, QStringList());

    ScopedTestSettings settings;
    DtcCore core;
    PageView page(&core);
    QCOMPARE(page.open("ListView { id: list; objectName: \"list\"; anchors.fill: parent; model: 3\n"
                       "delegate: Item { width: 100; height: 40 }\n"
                       "ScrollBar.vertical: AppScrollBar { objectName: \"bar\" } }", QSize(200, 200)), QString());
    QQuickItem *bar = page.item("bar");
    QVERIFY(bar != nullptr);
    QVERIFY(bar->isVisible() == false);
    page.item("list")->setProperty("model", 30);
    QTRY_VERIFY(bar->isVisible());
    QQuickItem *thumb = bar->property("contentItem").value<QQuickItem *>();
    QVERIFY(thumb != nullptr);
    QTRY_VERIFY(thumb->opacity() > 0.5);
    QVERIFY(thumb->height() > 20 && thumb->height() < 100);
    // ... pressed below it, a page down
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::at(bar, bar->width() / 2, bar->height() - 6));
    QTRY_VERIFY(page.item("list")->property("contentY").toDouble() > 0);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Esc is Stop all on every page, whatever is only shown over it: a tooltip,
 *  the manual, the panel of the effects */
void Pages_Test::escStopsAll()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    Program program(&core);
    QCOMPARE(program.open(), QString());
    auto plays = [&core, scene]() {
        core.zones()->zone(0)->trigger(scene->id());
        return QTest::qWaitFor([scene]() { return scene->isRunning(); }, 3000);
    };
    auto stopped = [scene]() { return QTest::qWaitFor([scene]() { return scene->isRunning() == false; }, 3000); };

    QVERIFY(plays());
    program.key(Qt::Key_Escape);
    QVERIFY(stopped());

    // the hand over a button that says what it does
    QQuickItem *button = program.item("stopAllButton");
    QVERIFY(button != nullptr);
    QTest::mouseMove(program.window(), Screen::centre(button));
    QTest::qWait(900);
    for (int i = 0; i < 2; i++)
    {
        QVERIFY(plays());
        program.key(Qt::Key_Escape);
        QVERIFY2(stopped(), qPrintable(QString("tooltip, time %1").arg(i + 1)));
    }
    QTest::mouseMove(program.window(), QPoint(600, 500));

    // the manual beside the page, and the panel of the protected effects
    for (const char *panel : { "helpPanel", "effectsPopup" })
    {
        QObject *over = program.object(panel);
        QVERIFY2(over != nullptr, panel);
        QVERIFY(QMetaObject::invokeMethod(over, "open"));
        QTRY_VERIFY(over->property("opened").toBool());
        for (int i = 0; i < 2; i++)
        {
            QVERIFY(plays());
            program.key(Qt::Key_Escape);
            QVERIFY2(stopped(), qPrintable(QString("%1, time %2").arg(panel).arg(i + 1)));
        }
        QVERIFY(QMetaObject::invokeMethod(over, "close"));
        QTRY_VERIFY(over->property("visible").toBool() == false);
    }
    QCOMPARE(program.warnings.join('\n'), QString());
}

/** Esc with a dialog, a menu or a drop-down list open closes it, and nothing
 *  stops; Esc again stops all */
void Pages_Test::escClosesTheDialog()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    Program program(&core);
    QCOMPARE(program.open(), QString());
    core.zones()->zone(0)->trigger(scene->id());
    QTRY_VERIFY(scene->isRunning());

    // every dialog of the window and of its pages that Esc may close
    QStringList kept;
    int closed = 0;
    QList<QPointer<QObject>> objects;
    for (QObject *object : program.root->findChildren<QObject *>())
        objects << object;
    for (const QPointer<QObject> &object : std::as_const(objects))
    {
        if (object == nullptr || object->inherits("QQuickPopup") == false || object->property("modal").toBool() == false ||
            (object->property("closePolicy").toInt() & 0x10) == 0)
            continue;
        // (inside a closed popup, as those of the scene list of a mapping: nobody can open it there)
        const QQuickItem *on = object->property("parent").value<QQuickItem *>();
        if (on == nullptr || on->window() == nullptr)
            continue;
        const QString name = QString::fromLatin1(object->metaObject()->className());
        QMetaObject::invokeMethod(object, "open");
        if (QTest::qWaitFor([object]() { return object->property("opened").toBool(); }, 1000) == false)
        {
            kept << name + " (not opened)";
            object->setProperty("visible", false);
            continue;
        }
        program.key(Qt::Key_Escape);
        if (QTest::qWaitFor([object]() { return object->property("visible").toBool() == false; }, 1000) == false)
            kept << name;
        if (scene->isRunning() == false)
        {
            kept << name + " (stopped)";
            core.zones()->zone(0)->trigger(scene->id());
        }
        object->setProperty("visible", false);
        closed++;
    }
    QCOMPARE(kept.join('\n'), QString());
    QVERIFY2(closed > 30, qPrintable(QString::number(closed)));

    program.key(Qt::Key_Escape);
    QTRY_VERIFY(scene->isRunning() == false);
}

/** Esc while something is written in a field puts back what it said and gives
 *  the keyboard back, and nothing stops; in a field left as it was, Esc
 *  stops all */
void Pages_Test::escLeavesTheField()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    Program program(&core);
    QCOMPARE(program.open(), QString());
    core.zones()->zone(0)->trigger(scene->id());
    QTRY_VERIFY(scene->isRunning());

    // the search of the scenes
    program.key(Qt::Key_F4);
    QQuickItem *search = nullptr;
    QTRY_VERIFY((search = program.item("sceneSearch", program.item("scenesPage"))) != nullptr && search->isVisible());
    program.nextFrame();
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(search));
    QTRY_VERIFY(search->hasActiveFocus());
    program.type("abc");
    QCOMPARE(search->property("text").toString(), QString("abc"));
    program.key(Qt::Key_Escape);
    QCOMPARE(search->property("text").toString(), QString());
    QVERIFY(search->hasActiveFocus() == false);
    QTest::qWait(100);
    QVERIFY(scene->isRunning());

    // the name of the scene: as it was, not renamed
    QMetaObject::invokeMethod(program.item("scenesPage"), "select", Q_ARG(QVariant, scene->id()));
    QQuickItem *name = nullptr;
    QTRY_VERIFY((name = program.item("sceneName")) != nullptr && name->isVisible());
    program.nextFrame();
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(name));
    QTRY_VERIFY(name->hasActiveFocus());
    program.type("XY");
    QVERIFY(name->property("text").toString() != "S1");
    program.key(Qt::Key_Escape);
    QCOMPARE(name->property("text").toString(), QString("S1"));
    QCOMPARE(scene->name(), QString("S1"));
    QVERIFY(name->hasActiveFocus() == false);
    QVERIFY(scene->isRunning());

    // in the field, nothing written: it stops all, as ever
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(name));
    QTRY_VERIFY(name->hasActiveFocus());
    program.key(Qt::Key_Escape);
    QTRY_VERIFY(scene->isRunning() == false);
}

/** The forms: the keyboard in their first field when they open, Enter applies
 *  them, a click outside doesn't lose what was typed, and the number being
 *  typed counts too */
void Pages_Test::formsTakeEnter()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Other", 0, 10, 1, 0, 1);
    const quint32 first = core.doc()->fixtures().first()->id();
    PageView page(&core);
    QCOMPARE(page.open("id: root\n"
                       "EditFixtureDialog { id: editForm; objectName: \"editForm\" }\n"
                       "ReaddressDialog { id: addressForm; objectName: \"addressForm\" }\n"
                       "SceneProperties { id: sceneForm; objectName: \"sceneForm\" }\n"
                       "function edit() { editForm.edit(Core.patch.fixtures[0]) }\n"
                       "function readdress(id) { addressForm.edit([id], 0, 1) }\n"
                       "function scene(id) { sceneForm.edit(Core.zones.zone(0), id) }\n", QSize(900, 700)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    QObject *root = page.view.rootObject();
    auto form = [root](const char *name) { return root->findChild<QObject *>(QLatin1String(name)); };
    auto open = [&form](const char *name) { return form(name)->property("visible").toBool(); };
    auto type = [&page](const QByteArray &text) {
        for (const char c : text)
            QTest::keyClick(&page.view, c);
    };
    auto field = [&page]() { return page.view.activeFocusItem(); };

    // the name, chosen whole: typing replaces it
    QVERIFY(QMetaObject::invokeMethod(root, "edit"));
    QTRY_VERIFY(form("editForm")->property("opened").toBool());
    QVERIFY(field() != nullptr && field()->property("selectedText").toString() == core.doc()->fixture(first)->name());
    type("Front");
    // ... a click outside: still there, with what was typed
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));
    QTest::qWait(100);
    QVERIFY(open("editForm"));
    QTest::keyClick(&page.view, Qt::Key_Return);
    QTRY_VERIFY(open("editForm") == false);
    QCOMPARE(core.doc()->fixture(first)->name(), QString("Front"));

    // an address: typed, Enter. One that is taken: it says so and stays
    QVERIFY(QMetaObject::invokeMethod(root, "readdress", Q_ARG(QVariant, first)));
    QTRY_VERIFY(form("addressForm")->property("opened").toBool());
    type("10");
    QTest::keyClick(&page.view, Qt::Key_Enter);
    QTest::qWait(100);
    QVERIFY(open("addressForm"));
    QCOMPARE(core.doc()->fixture(first)->address(), quint32(0));
    QTest::keyClick(&page.view, 'A', Qt::ControlModifier);
    type("20");
    QTest::keyClick(&page.view, Qt::Key_Enter);
    QTRY_VERIFY(open("addressForm") == false);
    QCOMPARE(core.doc()->fixture(first)->address(), quint32(19));

    // the fade being typed when «Apply» is clicked
    QVERIFY(QMetaObject::invokeMethod(root, "scene", Q_ARG(QVariant, scene->id())));
    QTRY_VERIFY(form("sceneForm")->property("opened").toBool());
    page.nextFrame();
    QQuickItem *fade = page.item("sceneFadeIn");
    QVERIFY(fade != nullptr);
    QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, Screen::centre(fade));
    QTest::keyClick(&page.view, 'A', Qt::ControlModifier);
    type("3");
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, Screen::centre(page.item("sceneApply")));
    QTRY_VERIFY(open("sceneForm") == false);
    QCOMPARE(scene->fadeInSpeed(), uint(3000));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** «Grabar» goes on with the group of the last scene recorded */
void Pages_Test::recordKeepsTheGroup()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (const char *name : { "G1", "G2", "G3" })
        core.zones()->addZone(name);
    newScene(core, nullptr, "S");
    core.programmer()->select({ core.doc()->fixtures().first()->id() });
    core.programmer()->setDimmer(1);
    PageView page(&core);
    QCOMPARE(page.open("RecordDialog { id: form; objectName: \"form\" }\nfunction record() { form.openFor(false, true) }\n",
                       QSize(900, 700)), QString());
    QObject *root = page.view.rootObject();
    QObject *form = root->findChild<QObject *>("form");
    auto open = [&]() {
        return QMetaObject::invokeMethod(root, "record") &&
               QTest::qWaitFor([form]() { return form->property("opened").toBool(); }, 3000);
    };
    QVERIFY(open());
    QQuickItem *group = page.item("recordGroup");
    QVERIFY(group != nullptr);
    QCOMPARE(group->property("currentText").toString(), QString("G1"));
    group->setProperty("currentIndex", 3);
    QVERIFY(QMetaObject::invokeMethod(form, "record"));
    QTRY_VERIFY(form->property("visible").toBool() == false);
    QCOMPARE(core.zones()->zone(2)->functionIDs().count(), 1);

    core.programmer()->select({ core.doc()->fixtures().first()->id() });
    core.programmer()->setDimmer(1);
    QVERIFY(open());
    QCOMPARE(group->property("currentText").toString(), QString("G3"));
    QVERIFY(QMetaObject::invokeMethod(form, "close"));
    QTRY_VERIFY(form->property("visible").toBool() == false);
    // ... wherever it is now; deleted: the first one
    core.zones()->moveZone(2, 0);
    QVERIFY(open());
    QCOMPARE(group->property("currentText").toString(), QString("G3"));
    QVERIFY(QMetaObject::invokeMethod(form, "close"));
    QTRY_VERIFY(form->property("visible").toBool() == false);
    core.zones()->removeZone(0);
    QVERIFY(open());
    QCOMPARE(group->property("currentText").toString(), QString("G1"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** What is typed in the panel of a mapping, or of a section of the SHOW, is
 *  its own when another one is chosen (or another page) */
void Pages_Test::typedIsKeptOnSelecting()
{
    ScopedTestSettings settings;
    DtcCore core;
    const int first = core.mapping()->addMapping({ { "target", "blackout" }, { "source", "key" } });
    const int second = core.mapping()->addMapping({ { "target", "blackout" }, { "source", "key" } });
    {
        PageView page(&core);
        QCOMPARE(page.open(QString("MappingsPage { objectName: \"page\"; anchors.fill: parent; selectedId: %1 }").arg(first)
                           .toUtf8(), QSize(1200, 800)), QString());
        page.view.requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(&page.view));
        page.nextFrame();
        QQuickItem *key = page.item("mappingKey");
        QQuickItem *list = page.item("mappingRows");
        QVERIFY(key != nullptr && list != nullptr);
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, Screen::centre(key));
        QTest::keyClick(&page.view, 'q');
        // (the second row: 46 high, 3 between them)
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, list->mapToScene(QPointF(120, 46 + 3 + 23)).toPoint());
        QTRY_COMPARE(page.item("page")->property("selectedId").toInt(), second);
        QCOMPARE(core.mapping()->mapping(first).value("key").toString(), QString("q"));
        QCOMPARE(core.mapping()->mapping(second).value("key").toString(), QString());
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    core.surface()->addPage("One");
    core.surface()->addPage("Two");
    auto rootOf = [&core](int page) { return core.surface()->pages().at(page).toMap().value("root").toMap(); };
    const QString left = rootOf(0).value("id").toString();
    const QString right = core.surface()->splitSection(0, left, "h");
    QVERIFY(right.length() > 0);
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { objectName: \"page\"; anchors.fill: parent }", QSize(1200, 800)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    QQuickItem *show = page.item("page");
    show->setProperty("currentPage", 0);
    show->setProperty("editing", true);
    auto select = [show](const QString &id) { return QMetaObject::invokeMethod(show, "selectSection", Q_ARG(QVariant, id)); };
    auto type = [&page](char c) {
        page.nextFrame();
        QQuickItem *title = page.item("sectionTitle");
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, Screen::centre(title));
        QTest::keyClick(&page.view, c);
    };
    const QVariantMap before = rootOf(0);
    const QString one = before.value("a").toMap().value("id").toString();
    const QString two = before.value("b").toMap().value("id").toString();
    auto title = [&rootOf](const char *side) { return rootOf(0).value(side).toMap().value("title").toString(); };
    QVERIFY(select(one));
    type('A');
    QVERIFY(select(two));
    QCOMPARE(title("a"), QString("A"));
    QCOMPARE(title("b"), QString());
    // ... another page, and «Done»
    type('B');
    QVERIFY(QMetaObject::invokeMethod(show, "showPage", Q_ARG(QVariant, 1)));
    QCOMPARE(title("b"), QString("B"));
    show->setProperty("currentPage", 0);
    QVERIFY(select(one));
    type('C');
    QMetaObject::invokeMethod(page.item("showEdit"), "clicked");
    QCOMPARE(show->property("editing").toBool(), false);
    QCOMPARE(title("a").length(), 2);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** What can't be undone is asked first: nothing happens until its button */
void Pages_Test::deletingAsks()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    newScene(core, core.zones()->zone(0), "S1");
    const quint32 fixture = core.doc()->fixtures().first()->id();
    const int mapping = core.mapping()->addMapping({ { "target", "blackout" }, { "source", "key" } });
    core.programmer()->select({ fixture });
    core.programmer()->setDimmer(1);
    QVERIFY(core.safety()->parkProgrammer());
    QCOMPARE(core.safety()->parkedCount(), 1);

    struct Case { QByteArray qml; const char *button; const char *signal; std::function<int()> left; };
    const QList<Case> cases = {
        { "LivePage { anchors.fill: parent }", "groupDelete", "triggered", [&core]() { return core.zones()->count(); } },
        { "MappingsPage { anchors.fill: parent; selectedId: " + QByteArray::number(mapping) + " }", "mappingDelete", "clicked",
          [&core]() { return int(core.mapping()->mappings().count()); } },
        { "PatchPage { anchors.fill: parent }", "unparkAll", "triggered", [&core]() { return core.safety()->parkedCount(); } }
    };
    for (const Case &c : cases)
    {
        PageView page(&core);
        QCOMPARE(page.open(c.qml, QSize(1300, 800)), QString());
        page.nextFrame();
        auto find = [&page](const char *name) -> QObject * {
            const QList<QObject *> found = page.objects(name);
            return found.isEmpty() ? nullptr : found.first();
        };
        auto asking = [&page]() -> QObject * {
            for (QObject *o : page.objects("confirmDialog"))
                if (o->property("opened").toBool())
                    return o;
            return nullptr;
        };
        auto press = [&]() { return QMetaObject::invokeMethod(find(c.button), c.signal); };
        QVERIFY2(find(c.button) != nullptr, c.button);
        QCOMPARE(c.left(), 1);
        QVERIFY(press());
        QTRY_VERIFY2(asking() != nullptr, c.button);
        QCOMPARE(c.left(), 1);
        // «Cancel»
        QVERIFY(QMetaObject::invokeMethod(asking(), "close"));
        QTRY_VERIFY(asking() == nullptr);
        QCOMPARE(c.left(), 1);
        QVERIFY(press());
        QTRY_VERIFY(asking() != nullptr);
        QVERIFY(QMetaObject::invokeMethod(asking(), "accept"));
        QTRY_COMPARE(c.left(), 0);
        QTRY_VERIFY(asking() == nullptr);
        QCOMPARE(page.warnings.join('\n'), QString());
    }
}

/** The setup locked: the show can still be saved, as with Ctrl+S */
void Pages_Test::saveWithTheSetupLocked()
{
    ScopedTestSettings settings;
    DtcCore core;
    Program program(&core);
    QCOMPARE(program.open(), QString());
    for (const bool locked : { false, true })
    {
        core.settings()->setLockedScreens(locked ? QStringList({ "setup" }) : QStringList());
        QTRY_COMPARE(program.item("openButton")->isEnabled(), locked == false);
        QVERIFY(program.item("saveButton")->isEnabled());
    }
}

/** The grand master: a double click takes it to full (not to the dark), and
 *  the letters of the SHOW still play after touching it */
void Pages_Test::grandMasterTouched()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "S1");
    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->setItem(0, sid, 0, { { "action", "scene" }, { "functionId", int(scene->id()) }, { "key", "a" } });
    Program program(&core);
    QCOMPARE(program.open(), QString());
    QVERIFY(QMetaObject::invokeMethod(program.root.get(), "openShowTab"));
    QTRY_VERIFY(program.item("cell0") != nullptr);
    program.nextFrame();
    program.key(Qt::Key_A);
    QTRY_VERIFY(scene->isRunning());
    core.stopAll();
    QTRY_VERIFY(scene->isRunning() == false);

    QQuickItem *master = program.item("grandMaster");
    QVERIFY(master != nullptr);
    core.setGrandMaster(200);
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(master));
    QTRY_VERIFY(core.grandMaster() > 100 && core.grandMaster() < 150);
    program.key(Qt::Key_A);
    QTRY_VERIFY(scene->isRunning());
    QTest::mouseDClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(master));
    QTRY_COMPARE(core.grandMaster(), 255);
    QCOMPARE(program.warnings.join('\n'), QString());
}

/** A double click takes a slider to where it rests: a master at full, a
 *  position in the middle */
void Pages_Test::doubleClickGoesHome()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.doc()->fixtureDefCache()->load(QDir(QStringLiteral(DTC_QML "/../fixtures/Generic")));
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, nullptr, "S1");
    core.playbacks()->assign(0, 0, int(scene->id()));
    {
        // on the knob of a playback at full that doesn't play: down to zero,
        // and no way up again after it, which would start it
        PageView page(&core);
        QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(900, 650)), QString());
        page.nextFrame();
        QQuickItem *fader = page.item("playbackFader");
        QVERIFY(fader != nullptr);
        QCOMPARE(core.playbacks()->level(0, 0), 1.0);
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(fader->property("handle").value<QQuickItem *>()));
        QTRY_COMPARE(core.playbacks()->level(0, 0), 0.0);
        page.nextFrame();
        QCOMPARE(core.playbacks()->level(0, 0), 0.0);
        QVERIFY(scene->isRunning() == false);
    }
    {
        PageView page(&core);
        QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(900, 650)), QString());
        page.nextFrame();
        QQuickItem *fader = page.item("playbackFader");
        QVERIFY(fader != nullptr);
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::at(fader, fader->width() / 2, fader->height() * 0.75));
        QTRY_COMPARE(core.playbacks()->slotInfo(0, 0).value("level").toDouble(), 1.0);
    }
    {
        PageView page(&core);
        QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
        page.nextFrame();
        core.zones()->zone(0)->setMaster(0.3);
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("groupMaster")));
        QTRY_COMPARE(core.zones()->zone(0)->master(), 1.0);
    }
    QCOMPARE(core.patch()->addFixtures("Generic", "Moving Head Wash RGBW", "10ch Basic", "Head", 0, 21, 1), 1);
    core.programmer()->selectAll();
    core.programmer()->setPosition(0.2, 0.9);
    PageView page(&core);
    QCOMPARE(page.open("XYGrid { }", QSize(700, 500)), QString());
    page.nextFrame();
    auto place = [&core](const char *key) { return core.programmer()->position().value(key).toDouble(); };
    for (const char *slider : { "panSlider", "tiltSlider" })
    {
        QQuickItem *item = page.item(slider);
        QVERIFY(item != nullptr && item->isEnabled());
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::at(item, item->width() / 2 + 1, item->height() / 2 + 1));
    }
    QTRY_VERIFY2(qAbs(place("x") - 0.5) < 0.01 && qAbs(place("y") - 0.5) < 0.01,
                 qPrintable(QString("%1 %2").arg(place("x")).arg(place("y"))));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The channels of a universe: a click with a trembling hand, by the edge of
 *  a channel, gives no new address; a drag does, and it says so */
void Pages_Test::channelGridTremble()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    const Fixture *fixture = core.doc()->fixtures().first();
    PageView page(&core);
    QCOMPARE(page.open("property string said\n"
                       "PatchGrid { objectName: \"grid\"; anchors.fill: parent; fixtures: Core.patch.fixtures\n"
                       "    onMessage: (text, isError) => parent.said = text }", QSize(960, 700)), QString());
    page.nextFrame();
    QQuickItem *grid = page.item("grid");
    const qreal cell = grid->property("cellWidth").toDouble();
    // (the buttons of the universes are over the channels)
    const qreal top = grid->height() - grid->property("cellHeight").toDouble() * 16 + 10;
    const QPoint edge = PageView::at(grid, cell - 2, top);
    page.dragTo(edge, edge + QPoint(4, 0));
    page.release(edge + QPoint(4, 0));
    QCOMPARE(fixture->address(), quint32(0));
    const QPoint far5 = edge + QPoint(int(cell * 5), 0);
    page.dragTo(edge, far5);
    page.release(far5);
    QCOMPARE(fixture->address(), quint32(5));
    QVERIFY2(page.view.rootObject()->property("said").toString().contains("6"),
             qPrintable(page.view.rootObject()->property("said").toString()));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A fixture dragged on the plan lands under the pointer, also when the view
 *  changes on the way (the wheel, or an edge of a plan zoomed in: it goes on
 *  to the rest of the stage). A click with a trembling hand moves nothing, a
 *  group taken past an edge keeps its shape and a touchpad zooms bit by bit */
void Pages_Test::planDragInMillimetres()
{
    ScopedTestSettings settings;
    DtcCore core;
    PatchManager *patch = core.patch();
    patch->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 3, 0, 1);
    QList<quint32> ids;
    for (const Fixture *f : core.doc()->fixtures())
        ids << f->id();
    patch->setStageSize(10000, 8000);
    auto place = [&core](quint32 id) { return core.doc()->monitorProperties()->fixturePosition(id, 0, 0); };

    // the group: as far as the edge, as it is
    patch->setFixturePosition(ids[0], 3000, 2000);
    patch->setFixturePosition(ids[1], 5000, 3000);
    patch->setFixturePosition(ids[2], 8000, 6000);
    patch->moveFixtures({ ids[0], ids[1] }, -4000, -500);
    QCOMPARE(place(ids[0]).x(), 0.0f);
    QCOMPARE(place(ids[1]).x(), 2000.0f);
    QCOMPARE(place(ids[1]).y() - place(ids[0]).y(), 1000.0f);
    patch->setAimSetting({ ids[0] }, "height", 1000);
    patch->setAimSetting({ ids[1] }, "height", 3000);
    patch->moveFixtures({ ids[0], ids[1] }, 0, 5000, 0, true);
    QCOMPARE(patch->heightOf(ids[0]), 0);
    QCOMPARE(patch->heightOf(ids[1]), 2000);
    patch->setFixturePosition(ids[0], 3000, 2000);
    patch->setFixturePosition(ids[1], 5000, 3000);

    PageView page(&core);
    QCOMPARE(page.open("StagePlan { objectName: \"plan\"; anchors.fill: parent; fixtures: Core.patch.fixtures; editable: true\n"
                       "    tool: \"move\"; showLegend: false; sideControls: false\n"
                       "    onMovedBy: (ids, dx, dy) => Core.patch.moveFixtures(ids, dx, dy, 0, front) }", QSize(900, 700)), QString());
    page.nextFrame();
    QQuickItem *plan = page.item("plan");
    auto number = [plan](const char *name) { return plan->property(name).toDouble(); };
    auto spot = [&](const QVector3D &p) {
        return QPoint(qRound(number("stageX") + p.x() * number("mmScale")), qRound(number("stageY") + p.y() * number("mmScale")));
    };
    auto under = [&](quint32 id, const QPoint &point) { return (spot(place(id)) - point).manhattanLength() <= 4; };

    // a click with a trembling hand
    QPoint from = spot(place(ids[0]));
    page.dragTo(from, from + QPoint(4, 0));
    page.release(from + QPoint(4, 0));
    QCOMPARE(place(ids[0]).x(), 3000.0f);
    page.nextFrame();

    // the wheel in the middle of the drag
    QPoint to = from + QPoint(150, 90);
    page.dragTo(from, to);
    page.wheel(to, -3);
    QVERIFY(number("zoom") > 1.4);
    page.release(to);
    QVERIFY2(under(ids[0], to), qPrintable(QString("%1,%2").arg(place(ids[0]).x()).arg(place(ids[0]).y())));
    page.nextFrame();

    // zoomed in, to an edge: the view goes on to the end of the stage
    QVERIFY(QMetaObject::invokeMethod(plan, "zoomAt", Q_ARG(QVariant, from.x()), Q_ARG(QVariant, from.y()), Q_ARG(QVariant, 2.0)));
    page.nextFrame();
    from = spot(place(ids[0]));
    QVERIFY(plan->contains(plan->mapFromScene(from)));
    auto right = [&]() { return number("stageX") + 10000 * number("mmScale"); };
    QVERIFY(right() > plan->width() + 200);
    to = PageView::at(plan, plan->width() - 6, plan->height() / 2);
    page.dragTo(from, to);
    QTRY_VERIFY_WITH_TIMEOUT(right() <= plan->width(), 10000);
    // (no further)
    QTest::qWait(200);
    QVERIFY2(right() > plan->width() - 60, qPrintable(QString::number(right())));
    page.release(to);
    // (past the edge of the stage: at the edge)
    QCOMPARE(place(ids[0]).x(), 10000.0f);
    QVERIFY(qAbs(spot(place(ids[0])).y() - to.y()) <= 2);

    // a tenth of a notch: a tenth of its zoom
    const qreal zoom = number("zoom");
    const QPoint middle = PageView::centre(plan);
    QWheelEvent event(QPointF(middle), QPointF(page.view.mapToGlobal(middle)), QPoint(), QPoint(0, -12), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(&page.view, &event);
    QVERIFY2(number("zoom") < zoom && number("zoom") > zoom * 0.97, qPrintable(QString::number(number("zoom") / zoom)));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** What plays while it is held plays until it is let go, though the hand
 *  slides on it: no list takes the press away */
void Pages_Test::heldKeepsPlaying()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Zone *zone = core.zones()->zone(0);
    QList<quint32> ids;
    for (int i = 0; i < 40; i++)
        ids << newScene(core, zone, QString("S%1").arg(i))->id();
    zone->setOption(ids[0], "flash", true);
    std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
    /* slides over $list from $from, held ($plays all the way), with the
     * mouse and with a finger; then let go. @return "" done, else what failed */
    auto slide = [&finger](PageView &page, QQuickItem *list, const QPoint &from, const QPoint &by, const std::function<bool()> &plays) {
        const QPointF before(list->property("contentX").toDouble(), list->property("contentY").toDouble());
        for (const bool touch : { false, true })
        {
            const QString who = touch ? "finger: " : "mouse: ";
            if (touch)
                QTest::touchEvent(&page.view, finger.get()).press(0, from, &page.view);
            else
                QTest::mousePress(&page.view, Qt::LeftButton, Qt::NoModifier, from);
            if (plays() == false)
                return who + "press";
            for (int step = 1; step <= 10; step++)
            {
                if (touch)
                    QTest::touchEvent(&page.view, finger.get()).move(0, from + by * step / 10, &page.view);
                else
                    QTest::mouseMove(&page.view, from + by * step / 10);
                QTest::qWait(10);
                if (plays() == false)
                    return who + "slide";
            }
            if (QPointF(list->property("contentX").toDouble(), list->property("contentY").toDouble()) != before)
                return who + "the list moved";
            if (touch)
                QTest::touchEvent(&page.view, finger.get()).release(0, from + by, &page.view);
            else
                QTest::mouseRelease(&page.view, Qt::LeftButton, Qt::NoModifier, from + by);
            if (QTest::qWaitFor([&plays]() { return plays() == false; }, 1000) == false)
                return who + "release";
        }
        return QString();
    };

    {
        PageView page(&core);
        QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *grid = page.item("groupScenes");
        QCOMPARE(slide(page, grid, PageView::at(grid, 40, 60), QPoint(0, -50), [&]() { return zone->isActive(ids[0]); }), QString());
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    // the SHOW, a table that scrolls
    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->updateSection(0, sid, { { "cols", 2 }, { "rows", 40 } });
    core.surface()->setItem(0, sid, 0, { { "action", "scene" }, { "functionId", int(ids[1]) }, { "mode", "flash" } });
    {
        PageView page(&core);
        QCOMPARE(page.open("ShowPage { anchors.fill: parent }", QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *table = page.item("sectionTable");
        QVERIFY(table->property("contentHeight").toDouble() > table->height() + 100);
        QCOMPARE(slide(page, table, PageView::centre(page.item("cell0")), QPoint(0, -45), [&]() { return zone->isActive(ids[1]); }), QString());
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    // the playbacks, and the mixer
    core.playbacks()->setSlotsPerPage(20);
    core.playbacks()->assign(0, 0, int(ids[2]));
    {
        PageView page(&core);
        QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(900, 650)), QString());
        page.nextFrame();
        QCOMPARE(slide(page, page.item("playbackStrips"), PageView::centre(page.item("playbackButton3")), QPoint(-45, 0),
                       [&]() { return core.playbacks()->slotInfo(0, 0).value("flashHeld").toBool(); }), QString());
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    const quint32 fixture = core.doc()->fixtures().first()->id();
    for (int i = 0; i < 10; i++)
        core.patch()->createGroup(QString("F%1").arg(i), { fixture });
    PageView page(&core);
    QCOMPARE(page.open("MixerRow { objectName: \"mixers\"; anchors.fill: parent }", QSize(900, 600)), QString());
    page.nextFrame();
    QQuickItem *row = page.item("mixers");
    QTRY_VERIFY(row->property("contentWidth").toDouble() > row->width() + 100);
    page.nextFrame();
    QCOMPARE(slide(page, row, PageView::centre(page.item("flash")), QPoint(-45, 0),
                   [&]() { return core.mixer()->mixers().first().toMap().value("flash").toBool(); }), QString());
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A finger that moves a list plays none of its scenes; a tap plays, and what
 *  is for now (Stop all, the Tap) doesn't wait for the finger to leave */
void Pages_Test::fingerSwipePlaysNothing()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Zone *zone = core.zones()->zone(0);
    QList<quint32> ids;
    for (int i = 0; i < 40; i++)
        ids << newScene(core, zone, QString("S%1").arg(i))->id();
    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->updateSection(0, sid, { { "cols", 2 }, { "rows", 40 } });
    for (int i = 0; i < 40; i++)
        core.surface()->setItem(0, sid, i, { { "action", "scene" }, { "functionId", int(ids[i]) } });
    core.surface()->setItem(0, sid, 0, { { "action", "stopAll" } });
    std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
    auto touch = [&finger](PageView &page) { return QTest::touchEvent(&page.view, finger.get()); };

    struct Case { const char *qml; const char *list; std::function<QPoint(PageView &)> second; };
    const QList<Case> cases = {
        { "LivePage { anchors.fill: parent }", "groupScenes", [](PageView &page) { return PageView::at(page.item("groupScenes"), 40, 250); } },
        { "ShowPage { anchors.fill: parent }", "sectionTable", [](PageView &page) { return PageView::centre(page.item("cell8")); } }
    };
    for (const Case &c : cases)
    {
        PageView page(&core);
        QCOMPARE(page.open(c.qml, QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *list = page.item(c.list);
        QVERIFY(list != nullptr);
        const QPoint from = c.second(page);
        touch(page).press(0, from, &page.view);
        for (int step = 1; step <= 10; step++)
        {
            touch(page).move(0, from - QPoint(0, step * 12), &page.view);
            QTest::qWait(10);
        }
        touch(page).release(0, from - QPoint(0, 120), &page.view);
        QVERIFY2(list->property("contentY").toDouble() > 0, c.list);
        QVERIFY2(zone->activeCount() == 0, c.list);
        QTRY_VERIFY(list->property("moving").toBool() == false);

        // a tap; with the mouse, at once
        list->setProperty("contentY", 0.0);
        page.nextFrame();
        touch(page).press(0, from, &page.view);
        touch(page).release(0, from, &page.view);
        QVERIFY2(zone->activeCount() == 1, c.list);
        zone->stopAll();
        QTest::mousePress(&page.view, Qt::LeftButton, Qt::NoModifier, from);
        QVERIFY2(zone->activeCount() == 1, c.list);
        QTest::mouseRelease(&page.view, Qt::LeftButton, Qt::NoModifier, from);
        zone->stopAll();
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    PageView page(&core);
    QCOMPARE(page.open("ShowPage { anchors.fill: parent }", QSize(900, 600)), QString());
    page.nextFrame();
    zone->start(ids[3]);
    const QPoint stop = PageView::centre(page.item("cell0"));
    touch(page).press(0, stop, &page.view);
    QCOMPARE(zone->activeCount(), 0);
    touch(page).release(0, stop, &page.view);
}

/** The colour bars and the picker show the colour of what is selected: the
 *  next change starts from it */
void Pages_Test::colourPickersFollow()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.doc()->fixtureDefCache()->load(QDir(QStringLiteral(DTC_QML "/../fixtures/Generic")));
    QCOMPARE(core.patch()->addFixtures("Generic", "LED PAR RGB", "3ch RGB", "Par", 0, 1, 3), 3);
    QList<quint32> ids;
    for (const Fixture *f : core.doc()->fixtures())
        ids << f->id();
    Programmer *programmer = core.programmer();
    programmer->select(ids[0]);
    programmer->setColor(QColor::fromHsvF(0.6f, 0.5f, 1.0f));
    programmer->select(ids[1]);
    programmer->setColor(QColor::fromHsvF(0.25f, 1.0f, 1.0f));

    for (const char *qml : { "ProgrammerPage { anchors.fill: parent }", "ColorField { objectName: \"field\" }" })
    {
        programmer->clearSelection();
        PageView page(&core);
        QCOMPARE(page.open(qml, QSize(1300, 800)), QString());
        QQuickItem *field = page.item("field");
        auto shows = [&](qreal hue, qreal saturation) {
            const qreal h = field != nullptr ? field->property("hue").toDouble() : page.item("hueSlider")->property("value").toDouble();
            const qreal s = field != nullptr ? field->property("saturation").toDouble() : page.item("satSlider")->property("value").toDouble();
            return qAbs(h - hue) < 0.01 && qAbs(s - saturation) < 0.01;
        };
        programmer->select(ids[0]);
        QTRY_VERIFY2(shows(0.6, 0.5), qml);
        programmer->select(ids[1]);
        QTRY_VERIFY2(shows(0.25, 1.0), qml);
        // white has no hue: the one it had; no colour: as it was
        programmer->setColor(Qt::white);
        QTRY_VERIFY2(shows(0.25, 0.0), qml);
        programmer->select(ids[2]);
        QTest::qWait(50);
        QVERIFY2(shows(0.25, 0.0), qml);
        programmer->select(ids[1]);
        programmer->setColor(QColor::fromHsvF(0.25f, 1.0f, 1.0f));
        QCOMPARE(page.warnings.join('\n'), QString());
    }
}

/** The manual stays beside the page while one works on it; F12 closes it */
void Pages_Test::helpStaysOpen()
{
    ScopedTestSettings settings;
    DtcCore core;
    Program program(&core);
    QCOMPARE(program.open(), QString());
    QObject *help = program.object("helpPanel");
    // (a drag from the right edge of the window is the page's)
    const QPoint edge(program.window()->width() - 2, program.window()->height() / 2);
    program.dragTo(edge, edge - QPoint(300, 0));
    program.release(edge - QPoint(300, 0));
    QTest::qWait(300);
    QVERIFY(help->property("visible").toBool() == false);
    program.key(Qt::Key_F12);
    QTRY_VERIFY(help->property("opened").toBool());
    program.nextFrame();
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, QPoint(300, 400));
    QTest::qWait(400);
    QVERIFY(help->property("opened").toBool());
    program.key(Qt::Key_F12);
    QTRY_VERIFY(help->property("visible").toBool() == false);
}

/** A playback dragged by its name to another place; over the tab of a page,
 *  the page comes. Locked, it stays */
void Pages_Test::playbacksMove()
{
    ScopedTestSettings settings;
    DtcCore core;
    PlaybackManager *playbacks = core.playbacks();
    while (playbacks->pageCount() < 2)
        playbacks->addPage("");
    playbacks->setCurrentPage(0);
    const int a = int(newScene(core, nullptr, "A")->id()), b = int(newScene(core, nullptr, "B")->id());
    playbacks->assign(0, 0, a);
    playbacks->assign(0, 1, b);
    PageView page(&core);
    QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(1200, 800)), QString());
    auto name = [&page](int slot) { return PageView::at(page.item(QString("playbackStrip%1").arg(slot)), 40, 12); };
    // a click selects
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, name(0));
    QTRY_COMPARE(playbacks->selected().value("functionId", -1).toInt(), a);
    // onto another one: they change places
    page.dragTo(name(0), name(1));
    page.release(name(1));
    QTRY_COMPARE(playbacks->functionAt(0, 1), a);
    QCOMPARE(playbacks->functionAt(0, 0), b);
    // to the next page
    const QPoint tab = PageView::centre(page.item("playbackTab1"));
    page.dragTo(name(1), tab);
    QCOMPARE(playbacks->currentPage(), 0);
    QTRY_COMPARE(playbacks->currentPage(), 1);
    page.nextFrame();
    QTest::mouseMove(&page.view, name(4));
    QTest::mouseMove(&page.view, name(4) + QPoint(3, 3));
    page.nextFrame();
    page.release(name(4) + QPoint(3, 3));
    QTRY_COMPARE(playbacks->functionAt(1, 4), a);
    QCOMPARE(playbacks->functionAt(0, 1), -1);
    core.settings()->setLockedScreens({ "program" });
    page.nextFrame();
    page.dragTo(name(4), name(2));
    page.release(name(2));
    QTest::qWait(50);
    QCOMPARE(playbacks->functionAt(1, 4), a);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The SHOW being edited: a control dragged to another section, and copied to
 *  another page with Ctrl+C and Ctrl+V */
void Pages_Test::controlsBetweenSections()
{
    ScopedTestSettings settings;
    DtcCore core;
    ShowSurface *surface = core.surface();
    const int a = int(newScene(core, nullptr, "A")->id());
    surface->addPage("One", "buttons");
    surface->addPage("Two", "buttons");
    auto rootOf = [surface](int page) { return surface->pages().at(page).toMap().value("root").toMap().value("id").toString(); };
    const QString left = rootOf(0), other = rootOf(1);
    const QString right = surface->splitSection(0, left, "h");
    surface->updateSection(0, right, { { "type", "faders" }, { "cols", 3 } });
    surface->setItem(0, left, 0, { { "action", "scene" }, { "functionId", a }, { "label", "Mine" }, { "key", "a" } });
    surface->setItem(0, left, 1, { { "action", "stopAll" } });
    auto fades = [&](int cell) {
        const QVariantList targets = surface->item(0, right, cell).value("targets").toList();
        return targets.isEmpty() ? -1 : targets.first().toMap().value("functionId", -1).toInt();
    };
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { objectName: \"page\"; anchors.fill: parent; property string said; onMessage: (text) => said = text }",
                       QSize(1400, 800)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    QQuickItem *show = page.item("page");
    show->setProperty("currentPage", 0);
    show->setProperty("editing", true);
    page.nextFrame();
    // (the cells of the two sections have the same names: the faders are at the right)
    auto cell = [&page](const char *name, bool faders) {
        QPoint point;
        for (QObject *object : page.objects(name))
        {
            const QPoint at = PageView::centre(qobject_cast<QQuickItem *>(object));
            if (point.isNull() || (at.x() > point.x()) == faders)
                point = at;
        }
        return point;
    };
    // a button: a fader of its scene
    page.dragTo(cell("cell0", false), cell("cell1", true));
    page.release(cell("cell1", true));
    QTRY_COMPARE(fades(1), a);
    QVERIFY(surface->item(0, left, 0).isEmpty());
    // Stop all is no fader: it stays, and it is told
    page.dragTo(cell("cell1", false), cell("cell2", true));
    page.release(cell("cell2", true));
    QTRY_VERIFY(show->property("said").toString().isEmpty() == false);
    QCOMPARE(surface->item(0, left, 1).value("action").toString(), QString("stopAll"));
    // onto a fader of two things, which is no button: both stay as they are
    const QVariantList both({ QVariantMap({ { "target", "scene" }, { "functionId", a } }), QVariantMap({ { "target", "bpm" } }) });
    surface->setItem(0, right, 0, { { "targets", both } });
    surface->setItem(0, left, 2, { { "action", "scene" }, { "functionId", a } });
    page.nextFrame();
    page.dragTo(cell("cell2", false), cell("cell0", true));
    page.release(cell("cell0", true));
    QTest::qWait(50);
    QCOMPARE(surface->item(0, right, 0).value("targets").toList(), both);
    QCOMPARE(surface->item(0, left, 2).value("functionId", -1).toInt(), a);
    page.nextFrame();
    // back: a button again
    page.dragTo(cell("cell1", true), cell("cell3", false));
    page.release(cell("cell3", false));
    QTRY_COMPARE(surface->item(0, left, 3).value("functionId", -1).toInt(), a);
    QCOMPARE(surface->item(0, left, 3).value("label").toString(), QString("Mine"));
    QCOMPARE(fades(1), -1);

    // copied to the other page
    surface->setItem(0, left, 3, { { "key", "a" } });
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, cell("cell3", false));
    QTest::keyClick(&page.view, Qt::Key_C, Qt::ControlModifier);
    show->setProperty("currentPage", 1);
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, cell("cell2", false));
    QTest::keyClick(&page.view, Qt::Key_V, Qt::ControlModifier);
    QTRY_COMPARE(surface->item(1, other, 2).value("functionId", -1).toInt(), a);
    // (its key stays with the first one)
    QCOMPARE(surface->item(1, other, 2).value("key").toString(), QString());
    QCOMPARE(surface->item(0, left, 3).value("key").toString(), QString("a"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A table of the SHOW with more or fewer columns: its buttons stay in their
 *  row and column, and none is lost */
void Pages_Test::columnsKeepTheTable()
{
    ScopedTestSettings settings;
    DtcCore core;
    ShowSurface *surface = core.surface();
    surface->addPage("P", "buttons");
    const QString sid = surface->pages().at(0).toMap().value("root").toMap().value("id").toString();
    surface->updateSection(0, sid, { { "cols", 4 }, { "rows", 2 } });
    for (int cell : { 0, 3, 4, 7 })
        surface->setItem(0, sid, cell, { { "action", "scene" }, { "label", QString::number(cell) } });
    auto labels = [&]() {
        QStringList list;
        for (int cell = 0; cell < 32; cell++)
            if (surface->item(0, sid, cell).isEmpty() == false)
                list << QString("%1:%2").arg(cell).arg(surface->item(0, sid, cell).value("label").toString());
        return list.join(' ');
    };
    surface->updateSection(0, sid, { { "cols", 5 } });
    QCOMPARE(labels(), QString("0:0 3:3 5:4 8:7"));
    surface->updateSection(0, sid, { { "cols", 4 } });
    QCOMPARE(labels(), QString("0:0 3:3 4:4 7:7"));
    // the last column goes: to the first free places
    surface->updateSection(0, sid, { { "cols", 3 } });
    QCOMPARE(labels(), QString("0:0 1:3 2:7 3:4"));
    // no place left: more rows
    surface->updateSection(0, sid, { { "cols", 1 } });
    QCOMPARE(labels(), QString("0:0 1:4 2:3 3:7"));
    QCOMPARE(surface->section(0, sid).value("rows").toInt(), 4);

    // a row not shown stays out of sight...
    surface->updateSection(0, sid, { { "cols", 2 } });
    QCOMPARE(labels(), QString("0:0 2:4 4:3 6:7"));
    surface->updateSection(0, sid, { { "rows", 2 } });
    surface->setItem(0, sid, 7, { { "action", "scene" }, { "label", "8" } });
    surface->updateSection(0, sid, { { "cols", 1 } });
    QCOMPARE(labels(), QString("0:0 1:4 2:3 3:7 4:8"));
    QCOMPARE(surface->section(0, sid).value("rows").toInt(), 2);
    // ... and a single row that grows shows it again
    surface->updateSection(0, sid, { { "rows", 1 } });
    surface->updateSection(0, sid, { { "cols", 5 } });
    QCOMPARE(labels(), QString("0:0 1:4 2:3 3:7 4:8"));
}

/** The window comes back where it was, and out of full screen as it was */
void Pages_Test::windowPlaceKept()
{
    ScopedTestSettings settings;
    DtcCore core;
    {
        Program program(&core);
        QCOMPARE(program.open(), QString());
        QCOMPARE(program.window()->size(), QSize(1440, 900));
        program.window()->setGeometry(60, 50, 1200, 720);
        program.nextFrame();
        program.window()->close();
        QTRY_VERIFY(program.window()->isVisible() == false);
    }
    Program program(&core);
    QCOMPARE(program.open(), QString());
    QCOMPARE(program.window()->geometry(), QRect(60, 50, 1200, 720));
    program.window()->showMaximized();
    program.key(Qt::Key_F11);
    QTRY_COMPARE(program.window()->visibility(), QWindow::FullScreen);
    program.key(Qt::Key_F11);
    QTRY_COMPARE(program.window()->visibility(), QWindow::Maximized);
    program.window()->close();
    // (maximized: the size it had before it is kept)
    QCOMPARE(core.settings()->property("mainWindow").toMap().value("maximized").toBool(), true);
    QCOMPARE(core.settings()->property("mainWindow").toMap().value("width").toInt(), 1200);

    // closed while it is minimized: maximized, as it was before
    core.settings()->setProperty("mainWindow", QVariantMap());
    Program again(&core);
    QCOMPARE(again.open(), QString());
    again.window()->showMaximized();
    QTRY_COMPARE(again.window()->visibility(), QWindow::Maximized);
    again.window()->showMinimized();
    QTRY_COMPARE(again.window()->visibility(), QWindow::Minimized);
    again.window()->close();
    QCOMPARE(core.settings()->property("mainWindow").toMap().value("maximized").toBool(), true);

    // full size on another screen than the one it was left on: that one
    core.settings()->setProperty("mainWindow", QVariantMap({ { "x", 9000 }, { "y", 50 }, { "width", 1200 }, { "height", 750 }, { "maximized", true } }));
    Program there(&core);
    QCOMPARE(there.open(), QString());
    QTRY_COMPARE(there.window()->visibility(), QWindow::Maximized);
    there.window()->close();
    const QVariantMap kept = core.settings()->property("mainWindow").toMap();
    const QRect screen = there.window()->screen()->geometry();
    QVERIFY(screen.contains(kept.value("x").toInt() + kept.value("width").toInt() / 2, kept.value("y").toInt() + 20));
    QCOMPARE(kept.value("maximized").toBool(), true);
}

/** The list of mappings: a search, the arrows, and Del asks and goes on to the
 *  next one */
void Pages_Test::mappingListFound()
{
    ScopedTestSettings settings;
    DtcCore core;
    QList<int> ids;
    for (const char *target : { "blackout", "stopAll", "tap" })
        ids << core.mapping()->addMapping({ { "target", target }, { "source", "key" } });
    PageView page(&core);
    QCOMPARE(page.open("MappingsPage { objectName: \"page\"; anchors.fill: parent }", QSize(1200, 800)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    page.nextFrame();
    QQuickItem *list = page.item("mappingRows");
    QQuickItem *search = page.item("mappingSearch");
    QVERIFY(list != nullptr && search != nullptr);
    auto selected = [&page]() { return page.item("page")->property("selectedId").toInt(); };
    search->setProperty("text", core.mapping()->describeTarget(core.mapping()->mapping(ids[1])).toUpper());
    QTRY_COMPARE(list->property("count").toInt(), 1);
    auto seen = [&page]() { return page.item("mappingNothing") != nullptr && page.item("mappingNothing")->isVisible(); };
    QVERIFY(seen() == false);
    search->setProperty("text", "zzz");
    QTRY_COMPARE(list->property("count").toInt(), 0);
    QTRY_VERIFY(seen());
    search->setProperty("text", "");
    QTRY_COMPARE(list->property("count").toInt(), 3);
    QVERIFY(seen() == false);
    page.nextFrame();

    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, list->mapToScene(QPointF(120, 23)).toPoint());
    QTRY_COMPARE(selected(), ids[0]);
    QTest::keyClick(&page.view, Qt::Key_Down);
    QCOMPARE(selected(), ids[1]);
    QTest::keyClick(&page.view, Qt::Key_Delete);
    auto asking = [&page]() -> QObject * {
        for (QObject *o : page.objects("confirmDialog"))
            if (o->property("opened").toBool())
                return o;
        return nullptr;
    };
    QTRY_VERIFY(asking() != nullptr);
    QCOMPARE(int(core.mapping()->mappings().count()), 3);
    QVERIFY(QMetaObject::invokeMethod(asking(), "accept"));
    QTRY_COMPARE(int(core.mapping()->mappings().count()), 2);
    QCOMPARE(selected(), ids[2]);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Steps: the ones selected are copied, deleted and dragged by their number
 *  together, each time one change to undo */
void Pages_Test::stepsTogether()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    EffectEditor *effects = core.effects();
    const quint32 id = quint32(effects->createSteps("Steps"));
    for (int i = 0; i < 5; i++)
        QVERIFY(effects->addStep(id, -1));
    for (int i = 0; i < 6; i++)
        effects->setStepTimes(id, { i }, (i + 1) * 100, -1, -1);
    auto order = [&]() {
        QStringList steps;
        for (const QVariant &v : effects->steps(id))
            steps << QString::number(v.toMap().value("fadeIn").toInt() / 100);
        return steps.join(' ');
    };
    QCOMPARE(order(), QString("1 2 3 4 5 6"));
    PageView page(&core);
    QCOMPARE(page.open(QString("StepsEditor { objectName: \"steps\"; id: steps; anchors.fill: parent; property int again: 0; info: { again; return Core.effects.info(%1) } }"
                               "Connections { target: Core.effects; function onEdited() { steps.again++ } }").arg(id), QSize(1100, 600)), QString());
    QQuickItem *editor = page.item("steps");
    auto grip = [&page](int i) { return PageView::centre(page.item("stepGrip", page.item(QString("step%1").arg(i)))); };
    auto pick = [&](int from, int to) {
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, grip(from));
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::ShiftModifier, grip(to));
        page.nextFrame();
    };
    auto click = [&page](const char *name) {
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item(name)));
    };
    auto selected = [editor]() { return editor->property("selected").toList(); };

    pick(1, 2);
    QCOMPARE(selected(), QVariantList({ 1, 2 }));
    click("duplicateStep");
    QTRY_COMPARE(order(), QString("1 2 3 2 3 4 5 6"));
    QCOMPARE(selected(), QVariantList({ 3, 4 }));
    page.nextFrame();
    click("deleteStep");
    QTRY_COMPARE(order(), QString("1 2 3 4 5 6"));
    page.nextFrame();

    // dragged by the number of one of them: a trembling hand moves nothing
    pick(1, 2);
    page.dragTo(grip(1), grip(1) + QPoint(2, 3));
    page.release(grip(1) + QPoint(2, 3));
    QCOMPARE(order(), QString("1 2 3 4 5 6"));
    pick(1, 2);
    const QPoint after5 = grip(4) + QPoint(0, 15);
    page.dragTo(grip(1), after5);
    page.release(after5);
    QTRY_COMPARE(order(), QString("1 4 5 2 3 6"));
    QCOMPARE(selected(), QVariantList({ 3, 4 }));
    QVERIFY(effects->undo(id));
    QCOMPARE(order(), QString("1 2 3 4 5 6"));
    // one that isn't selected: alone
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, grip(0));
    const QPoint first = grip(0) - QPoint(0, 15);
    page.dragTo(grip(5), first);
    page.release(first);
    QTRY_COMPARE(order(), QString("6 1 2 3 4 5"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A cuelist: the cues selected are dragged by their number between others
 *  (they take numbers from there), and numbered one after the other */
void Pages_Test::cuesTogether()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    CuelistEditor *cuelists = core.cuelists();
    const quint32 id = quint32(cuelists->create("Cues"));
    for (int i = 2; i <= 6; i++)
        QVERIFY(cuelists->recordCue(id, QString::number(i)) >= 0);
    for (int i = 0; i < 6; i++)
        cuelists->setCueName(id, i, QString::number(i + 1));
    auto all = [&](const char *what) {
        QStringList cues;
        for (const QVariant &v : cuelists->cues(id))
            cues << v.toMap().value(what).toString();
        return cues.join(' ');
    };
    QCOMPARE(all("name"), QString("1 2 3 4 5 6"));
    PageView page(&core);
    QCOMPARE(page.open(QString("CuelistView { objectName: \"view\"; anchors.fill: parent; info: ({ id: %1 }) }").arg(id), QSize(1200, 700)), QString());
    QQuickItem *view = page.item("view");
    auto grip = [&page](int i) { return PageView::centre(page.item("cueGrip", page.item(QString("cue%1").arg(i)))); };
    auto pick = [&](int from, int to) {
        page.nextFrame();
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, grip(from));
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::ShiftModifier, grip(to));
        page.nextFrame();
    };
    auto drag = [&page](const QPoint &from, const QPoint &to) {
        page.dragTo(from, to);
        page.release(to);
    };

    pick(1, 2);
    drag(grip(1), grip(4) + QPoint(0, 13));
    QTRY_COMPARE(all("name"), QString("1 4 5 2 3 6"));
    QCOMPARE(all("number"), QString("1 4 5 5.4 5.5 6"));
    QCOMPARE(view->property("selected").toList(), QVariantList({ 3, 4 }));
    QCOMPARE(cuelists->undo(id) >= 0, true);
    QCOMPARE(all("number"), QString("1 2 3 4 5 6"));
    QCOMPARE(all("name"), QString("1 2 3 4 5 6"));
    // ... after the last one: whole numbers
    pick(0, 1);
    drag(grip(0), grip(5) + QPoint(0, 13));
    QTRY_COMPARE(all("name"), QString("3 4 5 6 1 2"));
    QCOMPARE(all("number"), QString("3 4 5 6 7 8"));

    // the numbers of several, from the first one
    auto number = [&](const QByteArray &text) {
        page.nextFrame();
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("cueNumber")));
        page.nextFrame();
        for (const char c : text)
            QTest::keyClick(&page.view, c);
        QTest::keyClick(&page.view, Qt::Key_Return);
    };
    pick(1, 3);
    number("20");
    QTRY_COMPARE(all("number"), QString("3 7 8 20 21 22"));
    QCOMPARE(all("name"), QString("3 1 2 4 5 6"));
    QCOMPARE(view->property("selected").toList(), QVariantList({ 3, 4, 5 }));
    number("2.5");
    QTRY_COMPARE(all("number"), QString("2.5 2.6 2.7 3 7 8"));
    // ... one of another cue: nothing changes
    number("6");
    QTest::qWait(50);
    QCOMPARE(all("number"), QString("2.5 2.6 2.7 3 7 8"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The timeline: all of it in sight at a click, − and + about what is seen,
 *  the ruler while it plays, and the view as it was on coming back to it */
void Pages_Test::timelineView()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "A scene");
    TimelineEditor *timeline = core.timeline();
    const quint32 song = quint32(core.effects()->createSuperScene("Song", -1));
    const quint32 other = quint32(core.effects()->createSuperScene("Other", -1));
    const int track = timeline->show(song).value("tracks").toList().at(0).toMap().value("id").toInt();
    timeline->resizeBlock(song, timeline->addBlock(song, track, scene->id(), 200000), 200000, 10000);
    PageView page(&core);
    QCOMPARE(page.open("ScenesPage { objectName: \"scenes\"; anchors.fill: parent }", QSize(1300, 700)), QString());
    QQuickItem *scenes = page.item("scenes");
    auto select = [scenes](quint32 id) { return QMetaObject::invokeMethod(scenes, "select", Q_ARG(QVariant, id)); };
    QVERIFY(select(song));
    QTRY_VERIFY(page.item("superScene") != nullptr);
    page.nextFrame();
    QQuickItem *editor = page.item("superScene");
    auto is = [&editor](const char *name) { return editor->property(name).toDouble(); };
    auto click = [&page](const char *name) {
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item(name)));
    };

    QVERIFY(editor->setProperty("scrollX", 500.0));
    click("timelineFit");
    QCOMPARE(is("scrollX"), 0.0);
    QVERIFY2(210000 * is("pxPerMs") <= is("viewWidth") && 210000 * is("pxPerMs") > is("viewWidth") * 0.8,
             qPrintable(QString::number(is("pxPerMs"))));

    // the cursor is at the start, out of sight: the middle stays in its place
    QVERIFY(editor->setProperty("pxPerMs", 0.05));
    QVERIFY(editor->setProperty("scrollX", 3000.0));
    auto middle = [&is]() { return (is("scrollX") + is("viewWidth") / 2) / is("pxPerMs"); };
    const qreal seen = middle();
    click("timelineZoomIn");
    QVERIFY(is("pxPerMs") > 0.06);
    QVERIFY2(qAbs(middle() - seen) < 5, qPrintable(QString("%1 %2").arg(middle()).arg(seen)));

    // another scene and another timeline, and back
    const qreal px = is("pxPerMs"), x = is("scrollX");
    QVERIFY(select(scene->id()));
    QTRY_VERIFY(page.item("superScene") == nullptr);
    QVERIFY(select(song));
    QTRY_VERIFY((editor = page.item("superScene")) != nullptr);
    QCOMPARE(is("pxPerMs"), px);
    QCOMPARE(is("scrollX"), x);
    QVERIFY(select(other));
    page.nextFrame();
    QCOMPARE(is("scrollX"), 0.0);
    QVERIFY(select(song));
    page.nextFrame();
    QCOMPARE(is("pxPerMs"), px);
    QCOMPARE(is("scrollX"), x);

    // it plays, in sight (out of it, the view would go after it): a click on
    // the ruler goes there
    const int from = int(middle());
    timeline->play(song, from);
    QTRY_VERIFY(timeline->position() > from);
    QCOMPARE(is("scrollX"), x);
    QQuickItem *ruler = page.item("timelineRuler");
    QVERIFY(ruler != nullptr);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::at(ruler, 300, 15));
    QCOMPARE(timeline->playingId(), int(song));
    const qreal there = (x + 300) / px;
    // (the last time told of the run before may still come in between)
    QTRY_VERIFY2(qAbs(timeline->position() - there) < 600, qPrintable(QString("%1 %2").arg(timeline->position()).arg(there)));
    timeline->stop();
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Several scenes: into a group, copied and deleted at once */
void Pages_Test::scenesTogether()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    QList<quint32> ids;
    for (int i = 0; i < 5; i++)
        ids << newScene(core, nullptr, QString("S%1").arg(i))->id();
    PageView page(&core);
    QCOMPARE(page.open("ScenesPage { anchors.fill: parent }", QSize(1200, 700)), QString());
    auto row = [&](int i) { return PageView::centre(page.item(QString("row:/%1").arg(ids.at(i)))); };
    auto choose = [&](const char *entry) {
        QTest::mouseClick(&page.view, Qt::RightButton, Qt::NoModifier, row(2));
        QTest::qWait(20);
        const QList<QObject *> found = page.objects(entry);
        return found.isEmpty() == false && QMetaObject::invokeMethod(found.first(), "triggered");
    };
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, row(1));
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::ControlModifier, row(2));

    QVERIFY(choose("sceneToGroup0"));
    QCOMPARE(core.zones()->zone(0)->functionIDs(), QList<quint32>({ ids.at(1), ids.at(2) }));
    const int before = int(core.doc()->functions().count());
    QVERIFY(choose("scenesDuplicate"));
    QCOMPARE(core.doc()->functions().count(), before + 2);

    // the copies are the ones selected now
    page.nextFrame();
    QTest::keyClick(&page.view, Qt::Key_Escape);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, row(1));
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::ControlModifier, row(2));
    QVERIFY(choose("scenesDelete"));
    auto asking = [&page]() -> QObject * {
        for (QObject *o : page.objects("confirmDialog"))
            if (o->property("opened").toBool())
                return o;
        return nullptr;
    };
    QTRY_VERIFY(asking() != nullptr);
    QVERIFY(core.doc()->function(ids.at(1)) != nullptr);
    QVERIFY(QMetaObject::invokeMethod(asking(), "accept"));
    QVERIFY(core.doc()->function(ids.at(1)) == nullptr);
    QVERIFY(core.doc()->function(ids.at(2)) == nullptr);
    QVERIFY(core.doc()->function(ids.at(3)) != nullptr);
    QCOMPARE(core.doc()->functions().count(), before);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Patch: the selection added to a group that has others */
void Pages_Test::patchGroupGrows()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 6, 0, 1);
    QVariantList ids;
    for (const Fixture *fixture : core.doc()->fixtures())
        ids << fixture->id();
    QVERIFY(core.patch()->createGroup("Front", { ids.at(0), ids.at(1) }) >= 0);
    PageView page(&core);
    QCOMPARE(page.open("PatchPage { objectName: \"patch\"; anchors.fill: parent }", QSize(1300, 750)), QString());
    QQuickItem *patch = page.item("patch");
    QVERIFY(patch->setProperty("selectedIds", QVariantList({ ids.at(4), ids.at(1), ids.at(3) })));
    page.nextFrame();
    QQuickItem *grip = page.item("patchGroupGrip");
    QVERIFY(grip != nullptr);
    QTest::mouseClick(&page.view, Qt::RightButton, Qt::NoModifier, PageView::centre(grip) + QPoint(80, 0));
    QTest::qWait(20);
    const QList<QObject *> found = page.objects("groupAddSelection");
    QCOMPARE(found.count(), 1);
    QVERIFY(QMetaObject::invokeMethod(found.first(), "triggered"));
    QCOMPARE(core.patch()->groups().first().toMap().value("fixtures").toList(), QVariantList({ ids.at(0), ids.at(1), ids.at(4), ids.at(3) }));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** What a grey button is for, and a name that doesn't fit: said over them */
void Pages_Test::greyAndCutAreTold()
{
    ScopedTestSettings settings;
    DtcCore core;
    PageView page(&core);
    QCOMPARE(page.open("AppButton { objectName: \"grey\"; x: 100; y: 60; width: 120; text: \"Go\"; enabled: false\n"
                       "    ToolTip.text: \"why\"; ToolTip.visible: hovered; ToolTip.delay: 50\n"
                       "    property QtObject tip: ToolTip.toolTip }\n"
                       "CutText { objectName: \"cut\"; x: 100; y: 200; width: 60; text: \"A very long name of a scene\"\n"
                       "    property QtObject tip: ToolTip.toolTip }\n"
                       "CutText { objectName: \"whole\"; x: 300; y: 200; width: 150; text: \"Short\"\n"
                       "    property QtObject tip: ToolTip.toolTip }", QSize(500, 300)), QString());
    page.nextFrame();
    auto told = [&page](const char *name) {
        const QObject *tip = page.item(name)->property("tip").value<QObject *>();
        return tip != nullptr && tip->property("visible").toBool() ? tip->property("text").toString() : QString();
    };
    QTest::mouseMove(&page.view, PageView::centre(page.item("grey")));
    QTRY_COMPARE(told("grey"), QString("why"));
    QTest::mouseMove(&page.view, QPoint(5, 5));
    QTRY_COMPARE(told("grey"), QString());
    QTest::mouseMove(&page.view, PageView::centre(page.item("cut")));
    QTRY_COMPARE(told("cut"), QString("A very long name of a scene"));
    QTest::mouseMove(&page.view, PageView::at(page.item("whole"), 10, 8));
    QTRY_COMPARE(told("cut"), QString());
    QTest::qWait(700);
    QCOMPARE(told("whole"), QString());
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A finger held still opens the menu that the right button opens, and does
 *  nothing else; a flash of the SHOW held goes on playing */
void Pages_Test::fingerOpensMenus()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 6, 0, 1);
    QVariantList ids;
    for (const Fixture *fixture : core.doc()->fixtures())
        ids << fixture->id();
    QVERIFY(core.patch()->createGroup("Front", { ids.at(0), ids.at(1) }) >= 0);
    std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
    auto touch = [&finger](PageView &page) { return QTest::touchEvent(&page.view, finger.get()); };
    const int hold = QGuiApplication::styleHints()->mousePressAndHoldInterval() + 300;
    {
        PageView page(&core);
        QCOMPARE(page.open("PatchPage { objectName: \"patch\"; anchors.fill: parent }", QSize(1300, 750)), QString());
        page.nextFrame();
        auto open = [&page]() {
            const QList<QObject *> found = page.objects("groupAddSelection");
            return found.isEmpty() == false && qobject_cast<QQuickItem *>(found.first())->isVisible();
        };
        auto selected = [&page]() { return page.item("patch")->property("selectedIds").toList().count(); };
        const QPoint row = PageView::centre(page.item("patchGroupGrip")) + QPoint(80, 0);
        // a tap chooses the group
        touch(page).press(0, row, &page.view);
        touch(page).release(0, row, &page.view);
        QTRY_COMPARE(int(selected()), 2);
        QVERIFY(open() == false);
        page.item("patch")->setProperty("selectedIds", QVariantList());
        // held, its menu
        touch(page).press(0, row, &page.view);
        QTest::qWait(hold);
        QTRY_VERIFY(open());
        touch(page).release(0, row, &page.view);
        QTest::qWait(50);
        QVERIFY(open());
        QCOMPARE(int(selected()), 0);
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    core.zones()->addZone("G1");
    Zone *zone = core.zones()->zone(0);
    const quint32 scene = newScene(core, zone, "S")->id();

    // under a layer that only watches the presses, and one that is there for
    // the mappings
    core.playbacks()->assign(0, 0, int(scene));
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QVERIFY(core.programmer()->setDimmer(200) > 0);
    QVERIFY(core.palettes()->record("intensity", "Mine") > 0);
    std::function<QQuickItem *(QQuickItem *)> named = [&named](QQuickItem *from) -> QQuickItem * {
        if (from->property("text").toString() == "Mine")
            return from;
        for (QQuickItem *child : from->childItems())
            if (QQuickItem *found = named(child))
                return found;
        return nullptr;
    };
    for (const char *qml : { "PlaybacksPage { anchors.fill: parent }", "PalettesView { anchors.fill: parent }" })
    {
        PageView page(&core);
        QCOMPARE(page.open(qml, QSize(1200, 700)), QString());
        page.nextFrame();
        QQuickItem *strip = page.item("playbackStrip0");
        const QPoint point = strip != nullptr ? PageView::at(strip, 40, 12) : PageView::centre(named(page.view.contentItem()));
        QVERIFY2(point.x() > 0, qml);
        touch(page).press(0, point, &page.view);
        QTest::qWait(hold);
        const bool open = ControlMapper::dialogOpen(&page.view);
        touch(page).release(0, point, &page.view);
        QVERIFY2(open, qml);
        QCOMPARE(page.warnings.join('\n'), QString());
    }

    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->setItem(0, sid, 0, { { "action", "scene" }, { "functionId", int(scene) }, { "mode", "flash" } });
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { anchors.fill: parent }", QSize(900, 600)), QString());
    page.nextFrame();
    const QPoint cell = PageView::centre(page.item("cell0"));
    touch(page).press(0, cell, &page.view);
    QTRY_COMPARE(zone->activeCount(), 1);
    QTest::qWait(hold);
    QCOMPARE(zone->activeCount(), 1);
    touch(page).release(0, cell, &page.view);
    QTRY_COMPARE(zone->activeCount(), 0);
}

/** The SHOW with many pages: their buttons go by, the ones of the page stay
 *  in the window; the page shown is in sight */
void Pages_Test::manyShowPages()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 24; i++)
        core.surface()->addPage(QString("Page %1").arg(i), "buttons");
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { objectName: \"page\"; anchors.fill: parent }", QSize(1000, 600)), QString());
    page.nextFrame();
    QQuickItem *tabs = page.item("showPages");
    QQuickItem *edit = page.item("showEdit");
    QVERIFY(tabs != nullptr && edit != nullptr);
    QVERIFY(edit->mapToScene(QPointF(edit->width(), 0)).x() <= 1000);
    QVERIFY(tabs->width() > 200);
    page.wheel(PageView::centre(tabs), 2);
    QTRY_VERIFY(tabs->property("contentX").toDouble() > 0);
    page.item("page")->setProperty("currentPage", 23);
    QTRY_COMPARE(tabs->property("contentX").toDouble(), tabs->property("contentWidth").toDouble() - tabs->width());
    page.item("page")->setProperty("currentPage", 0);
    QTRY_COMPARE(tabs->property("contentX").toDouble(), 0.0);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** «All the groups» of the SHOW: with many, each one keeps the width to read
 *  its scenes and they go by */
void Pages_Test::allGroupsWide()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 12; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    core.surface()->addPage("P", "groups");
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { anchors.fill: parent }", QSize(1000, 600)), QString());
    page.nextFrame();
    QQuickItem *flick = page.item("sectionGroups");
    QVERIFY(flick != nullptr);
    QVERIFY(flick->property("contentWidth").toDouble() >= 12 * 160);
    QCOMPARE(flick->property("contentHeight").toDouble(), flick->height());
    page.wheel(PageView::centre(flick), 3);
    QTRY_VERIFY(flick->property("contentX").toDouble() > 0);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The palettes in a narrow window: each pool has two in a row, and the
 *  pools go by */
void Pages_Test::palettePoolsWide()
{
    ScopedTestSettings settings;
    DtcCore core;
    PageView page(&core);
    QCOMPARE(page.open("PalettesView { anchors.fill: parent }", QSize(700, 300)), QString());
    page.nextFrame();
    QQuickItem *pools = page.item("palettePools");
    QVERIFY(pools != nullptr);
    QVERIFY(pools->property("contentWidth").toDouble() >= 5 * 194);
    page.wheel(PageView::centre(pools), 2);
    QTRY_VERIFY(pools->property("contentX").toDouble() > 0);
    page.view.resize(1500, 300);
    QTRY_COMPARE(pools->property("contentWidth").toDouble(), pools->width());
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Patch: a search without a hit says so, not that there are no fixtures */
void Pages_Test::patchFindsNothing()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 3, 0, 1);
    PageView page(&core);
    QCOMPARE(page.open("PatchPage { anchors.fill: parent }", QSize(1300, 750)), QString());
    page.nextFrame();
    auto seen = [&page](const char *name) { return page.item(name) != nullptr && page.item(name)->isVisible(); };
    QVERIFY(seen("patchNothing") == false);
    page.item("patchSearch")->setProperty("text", "zzz");
    QTRY_VERIFY(seen("patchNothing"));
    QVERIFY(seen("patchFirst") == false);
    core.patch()->removeFixtures([&core]() {
        QVariantList ids;
        for (const Fixture *fixture : core.doc()->fixtures())
            ids << fixture->id();
        return ids;
    }());
    QTRY_VERIFY(seen("patchFirst"));
    QVERIFY(seen("patchNothing") == false);
}

/** The channels of the patch: the right button opens the menu of the fixture,
 *  and one dragged over another universe goes there */
void Pages_Test::gridMenuAndUniverse()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    const Fixture *fixture = core.doc()->fixtures().first();
    PageView page(&core);
    QCOMPARE(page.open("PatchGrid { objectName: \"grid\"; anchors.fill: parent; fixtures: Core.patch.fixtures\n"
                       "    property int asked: -1; onMenuRequested: (id, item, x, y) => asked = id }", QSize(1200, 700)), QString());
    page.nextFrame();
    QQuickItem *area = page.item("gridChannels");
    QVERIFY(area != nullptr);
    const QPoint first = PageView::at(area, area->width() / 64, area->height() / 32);
    QTest::mouseClick(&page.view, Qt::RightButton, Qt::NoModifier, first);
    QTRY_COMPARE(page.item("grid")->property("asked").toInt(), int(fixture->id()));

    page.dragTo(first, PageView::centre(page.item("gridUniverse1")));
    QTRY_COMPARE(page.item("grid")->property("universe").toInt(), 1);
    const QPoint third = first + QPoint(int(area->width() / 16), 0);
    QTest::mouseMove(&page.view, third);
    page.release(third);
    QTRY_COMPARE(int(fixture->universe()), 1);
    QCOMPARE(int(fixture->address()), 2); // (0-based: from channel 3)
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Values typed: the crossfade of a group, the level of a playback, the speed
 *  of an FX and the limits of a fixture; the colour of a group, chosen */
void Pages_Test::exactValues()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Zone *zone = core.zones()->zone(0);
    const quint32 scene = newScene(core, zone, "S")->id();
    auto answer = [](PageView &page, const QString &text) {
        QQuickItem *field = nullptr;
        if (QTest::qWaitFor([&]() { return (field = page.item("textPromptField")) != nullptr && field->hasActiveFocus(); }) == false)
            return false;
        field->setProperty("text", text);
        QTest::keyClick(&page.view, Qt::Key_Return);
        return true;
    };
    {
        PageView page(&core);
        QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *fade = page.item("groupFade");
        QVERIFY(fade != nullptr);
        QVERIFY(QMetaObject::invokeMethod(fade, "activated", Q_ARG(int, fade->property("count").toInt() - 1)));
        QVERIFY(answer(page, "2,5 s"));
        QCOMPARE(zone->fadeTime(), 2500);
        QTRY_VERIFY(fade->property("displayText").toString().contains("2") && fade->property("displayText").toString().contains("5"));
        page.nextFrame();
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("groupMenuButton")));
        QQuickItem *red = nullptr;
        QTRY_VERIFY((red = page.item("groupColour3")) != nullptr && red->isVisible());
        page.nextFrame();
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(red));
        QTRY_COMPARE(zone->color(), QColor("#d63939"));
        QCOMPARE(page.warnings.join('\n'), QString());
    }
    {
        core.playbacks()->assign(0, 0, int(scene));
        PageView page(&core);
        QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(1300, 750)), QString());
        page.nextFrame();
        QQuickItem *level = page.item("playbackLevel", page.item("playbackStrip0"));
        QVERIFY(level != nullptr);
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(level));
        QVERIFY(answer(page, "37 %"));
        QTRY_COMPARE(level->property("text").toString(), QString("37%"));
    }
    {
        PageView page(&core);
        QCOMPARE(page.open("FxControls { objectName: \"fx\"; width: 420; height: 700; property var last; onEdit: (p) => last = p\n"
                           "    fx: ({ param: \"dimmer\", bpm: 30, multiplier: 1 }) }", QSize(500, 750)), QString());
        page.nextFrame();
        QQuickItem *speed = page.item("fxSpeed");
        QVERIFY(speed != nullptr);
        QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(speed));
        QVERIFY(answer(page, "127.5"));
        QCOMPARE(page.item("fx")->property("last").value<QJSValue>().property("bpm").toNumber(), 127.5);
    }
    {
        core.doc()->fixtureDefCache()->load(QDir(QStringLiteral(DTC_QML "/../fixtures/Generic")));
        QCOMPARE(core.patch()->addFixtures("Generic", "Moving Head Spot", "9ch Basic", "Spot", 1, 1, 1), 1);
        int head = -1;
        for (const Fixture *fixture : core.doc()->fixtures())
            if (fixture->universe() == 1)
                head = int(fixture->id());
        PageView page(&core);
        QCOMPARE(page.open(QString("FixtureOptionsDialog { id: dialog } Component.onCompleted: dialog.openFor([%1])").arg(head), QSize(900, 800)),
                 QString());
        page.nextFrame();
        QQuickItem *least = page.item("panMin");
        QVERIFY(least != nullptr);
        QCOMPARE(least->property("value").toInt(), 0);
        least->setProperty("value", 25);
        QVERIFY(QMetaObject::invokeMethod(least, "valueModified"));
        QTRY_COMPARE(core.patch()->fixtureOptions(quint32(head)).value("panMin").toInt(), 25);
        QTRY_COMPARE(page.item("panMin")->property("value").toInt(), 25);
    }
}

/** «Opciones»: a click goes to a section, and opens a recent show */
void Pages_Test::optionsAtHand()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.settings()->addRecentShow("C:/Shows/One.qxw");
    PageView page(&core);
    QCOMPARE(page.open("OptionsPage { objectName: \"page\"; anchors.fill: parent; property string wanted; onShowWanted: (path) => wanted = path }",
                       QSize(1200, 500)), QString());
    page.nextFrame();
    QQuickItem *scroll = page.item("optionsScroll");
    QVERIFY(scroll != nullptr);
    QQuickItem *flick = scroll->property("contentItem").value<QQuickItem *>();
    QCOMPARE(flick->property("contentY").toDouble(), 0.0);
    const QVariantList sections = page.item("page")->property("sections").toList();
    QVERIFY2(sections.count() >= 10, qPrintable(QString::number(sections.count())));
    for (int i = 0; i < sections.count(); i++)
    {
        QQuickItem *section = sections.at(i).value<QQuickItem *>();
        QVERIFY2(section->isVisible() && page.item(QString("optionsGo%1").arg(i))->isVisible(), qPrintable(section->property("text").toString()));
    }
    QQuickItem *third = page.item("optionsGo3");
    QVERIFY(third != nullptr);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(third));
    QTRY_VERIFY(flick->property("contentY").toDouble() > 100);
    page.nextFrame();
    QQuickItem *title = sections.at(3).value<QQuickItem *>();
    QVERIFY(title != nullptr);
    const qreal top = title->mapToItem(scroll, QPointF(0, 0)).y();
    QVERIFY2(top >= 0 && top < 60, qPrintable(QString::number(top)));
    QQuickItem *recent = page.item("recentShow0");
    QVERIFY(recent != nullptr);
    QVERIFY(QMetaObject::invokeMethod(recent, "clicked"));
    QCOMPARE(page.item("page")->property("wanted").toString(), QString("C:/Shows/One.qxw"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The scene of a mapping: from the list with its search, not one of a
 *  hundred in a drop-down */
void Pages_Test::sceneOfAMapping()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 0; i < 60; i++)
        newScene(core, nullptr, QString("Scene %1").arg(i));
    const quint32 wanted = newScene(core, nullptr, "Blue rain")->id();
    const int id = core.mapping()->addMapping({ { "target", "scene" }, { "source", "key" } });
    PageView page(&core);
    QCOMPARE(page.open("MappingsPage { objectName: \"page\"; anchors.fill: parent }", QSize(1200, 800)), QString());
    page.item("page")->setProperty("selectedId", id);
    page.nextFrame();
    QQuickItem *button = page.item("mappingScene");
    QVERIFY(button != nullptr && button->isVisible());
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(button));
    QQuickItem *list = nullptr;
    QTRY_VERIFY((list = page.item("mappingSceneList")) != nullptr && list->isVisible());
    // (Esc closes it, it is not Stop all)
    page.nextFrame();
    QVERIFY(core.mapping()->takeEsc(&page.view));
    QTRY_VERIFY(list->isVisible() == false);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(button));
    QTRY_VERIFY(list->isVisible());
    QVERIFY(QMetaObject::invokeMethod(list, "sceneClicked", Q_ARG(int, int(wanted))));
    QTRY_COMPARE(core.mapping()->mapping(id).value("functionId").toInt(), int(wanted));
    QTRY_COMPARE(button->property("text").toString(), QString("Blue rain"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The manual beside the page doesn't take the keyboard: with a group isolated,
 *  Esc ends that, and Esc again stops all */
void Pages_Test::escWithTheManual()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    const int group = core.patch()->createGroup("Front", { core.doc()->fixtures().first()->id() });
    QVERIFY(group >= 0);
    Program program(&core);
    QCOMPARE(program.open(), QString());
    program.root->setProperty("currentPage", 2);
    core.programmer()->isolateGroup(quint32(group));
    QCOMPARE(int(core.programmer()->isolatedGroups().count()), 1);
    core.zones()->zone(0)->trigger(scene->id());
    QTRY_VERIFY(scene->isRunning());
    program.key(Qt::Key_F12);
    QTRY_VERIFY(program.object("helpPanel")->property("opened").toBool());

    program.key(Qt::Key_Escape);
    QTRY_VERIFY(core.programmer()->isolatedGroups().isEmpty());
    QVERIFY(scene->isRunning());
    program.key(Qt::Key_Escape);
    QTRY_VERIFY(scene->isRunning() == false);
    QCOMPARE(program.warnings.join('\n'), QString());
}

/** The keyboard in the name of a scene, another scene is opened: Esc doesn't
 *  give it the name of the first one, it stops all */
void Pages_Test::escAfterAnotherScene()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *one = newScene(core, core.zones()->zone(0), "One");
    Scene *two = newScene(core, core.zones()->zone(0), "Two");
    Program program(&core);
    QCOMPARE(program.open(), QString());
    core.zones()->zone(0)->trigger(one->id());
    QTRY_VERIFY(one->isRunning());
    program.key(Qt::Key_F4);
    QQuickItem *scenes = nullptr;
    QTRY_VERIFY((scenes = program.item("scenesPage")) != nullptr && scenes->isVisible());
    auto select = [scenes](Scene *scene) { return QMetaObject::invokeMethod(scenes, "select", Q_ARG(QVariant, scene->id())); };
    QVERIFY(select(one));
    QQuickItem *name = nullptr;
    QTRY_VERIFY((name = program.item("sceneName")) != nullptr && name->isVisible());
    program.nextFrame();
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(name));
    QTRY_VERIFY(name->hasActiveFocus());
    QVERIFY(select(two));
    QTRY_COMPARE(name->property("text").toString(), QString("Two"));
    program.key(Qt::Key_Escape);
    QTRY_VERIFY(one->isRunning() == false);
    QCOMPARE(two->name(), QString("Two"));
    QCOMPARE(name->property("text").toString(), QString("Two"));
}

/** A command that is wrong, and Enter: Esc empties the line, and Esc again
 *  stops all (the command doesn't come back) */
void Pages_Test::escAfterAWrongCommand()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.zones()->addZone("G1");
    Scene *scene = newScene(core, core.zones()->zone(0), "S1");
    Program program(&core);
    QCOMPARE(program.open(), QString());
    program.root->setProperty("currentPage", 2);
    QQuickItem *line = nullptr;
    QTRY_VERIFY((line = program.item("commandLine")) != nullptr && line->isVisible());
    program.nextFrame();
    core.zones()->zone(0)->trigger(scene->id());
    QTRY_VERIFY(scene->isRunning());
    QTest::mouseClick(program.window(), Qt::LeftButton, Qt::NoModifier, Screen::centre(line));
    QTRY_VERIFY(line->hasActiveFocus());
    program.type("zzz");
    program.key(Qt::Key_Return);
    QCOMPARE(line->property("text").toString().toLower(), QString("zzz"));
    program.key(Qt::Key_Escape);
    QCOMPARE(line->property("text").toString(), QString());
    QVERIFY(scene->isRunning());
    program.key(Qt::Key_Escape);
    QTRY_VERIFY(scene->isRunning() == false);
    QCOMPARE(line->property("text").toString(), QString());
}

/** While Stop all fades, Esc stops at once, whatever has the keyboard: no
 *  field takes it for itself then */
void Pages_Test::escStopsAtOnce()
{
    QStringList takers;
    int lines = 0;
    QDirIterator it(QStringLiteral(DTC_QML), { "*.qml" }, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        QFile file(it.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QStringList text = QString::fromUtf8(file.readAll()).split('\n');
        for (int i = 0; i < text.count(); i++)
        {
            if (text.at(i).contains("onShortcutOverride") == false || text.at(i).contains("Qt.Key_Escape") == false)
                continue;
            lines++;
            if (text.at(i).contains("!Core.stopFading") == false)
                takers << QString("%1:%2").arg(QFileInfo(file).fileName()).arg(i + 1);
        }
    }
    QVERIFY(lines > 10);
    QCOMPARE(takers.join('\n'), QString());
}

/** What is asked of a playback of the page shown is done to that one, though
 *  another page comes before the answer */
void Pages_Test::playbackPageKept()
{
    ScopedTestSettings settings;
    DtcCore core;
    PlaybackManager *playbacks = core.playbacks();
    while (playbacks->pageCount() < 2)
        playbacks->addPage("");
    playbacks->setCurrentPage(0);
    const int a = int(newScene(core, nullptr, "A")->id()), b = int(newScene(core, nullptr, "B")->id());
    playbacks->assign(0, 0, a);
    playbacks->assign(1, 0, b);
    auto level = [playbacks](int page) { return qRound(playbacks->slotInfo(page, 0).value("level").toDouble() * 100); };
    const int before = level(1);
    PageView page(&core);
    QCOMPARE(page.open("PlaybacksPage { anchors.fill: parent }", QSize(1300, 750)), QString());
    page.nextFrame();

    QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier,
                       PageView::centre(page.item("playbackLevel", page.item("playbackStrip0"))));
    QQuickItem *field = nullptr;
    QTRY_VERIFY((field = page.item("textPromptField")) != nullptr && field->hasActiveFocus());
    playbacks->setCurrentPage(1);
    field->setProperty("text", "37");
    QTest::keyClick(&page.view, Qt::Key_Return);
    QTRY_COMPARE(level(0), 37);
    QCOMPARE(level(1), before);

    playbacks->setCurrentPage(0);
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::RightButton, Qt::NoModifier, PageView::at(page.item("playbackStrip0"), 40, 12));
    QTest::qWait(50);
    const QList<QObject *> clear = page.objects("playbackClear");
    QVERIFY(clear.isEmpty() == false);
    QVERIFY(QMetaObject::invokeMethod(clear.first(), "triggered"));
    auto asking = [&page]() -> QObject * {
        for (QObject *o : page.objects("confirmDialog"))
            if (o->property("opened").toBool())
                return o;
        return nullptr;
    };
    QTRY_VERIFY(asking() != nullptr);
    playbacks->setCurrentPage(1);
    QVERIFY(QMetaObject::invokeMethod(asking(), "accept"));
    QTRY_COMPARE(playbacks->functionAt(0, 0), -1);
    QCOMPARE(playbacks->functionAt(1, 0), b);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** Enter in a form whose button is done and gone presses nothing, and held
 *  down it adds the fixtures once */
void Pages_Test::enterPressesOnce()
{
    ScopedTestSettings settings;
    DtcCore core;
    {
        PageView page(&core);
        QCOMPARE(page.open("Item { objectName: \"form\"; property int clicks: 0; property bool done: false\n"
                           "    function enter() { Theme.accept(button) }\n"
                           "    AppButton { id: button; visible: !parent.done; onClicked: { parent.clicks++; parent.done = true } } }", QSize(300, 200)),
                 QString());
        QQuickItem *form = page.item("form");
        for (int i = 0; i < 2; i++)
            QVERIFY(QMetaObject::invokeMethod(form, "enter"));
        QCOMPARE(form->property("clicks").toInt(), 1);
    }
    PageView page(&core);
    QCOMPARE(page.open("AddFixtureDialog { id: form; objectName: \"add\" }\n"
                       "function add() { form.open() }", QSize(1200, 800)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    QObject *root = page.view.rootObject();
    QVERIFY(QMetaObject::invokeMethod(root, "add"));
    QTRY_VERIFY(root->findChild<QObject *>("add")->property("opened").toBool());
    page.nextFrame();
    // the first Enter chooses the one found, the next one adds it
    page.item("librarySearch")->setProperty("text", "Generic Dimmer");
    QVERIFY(QMetaObject::invokeMethod(page.item("librarySearch"), "textEdited"));
    for (int added = 0; added < 3; added++)
    {
        for (const bool repeats : { false, true, true })
        {
            QKeyEvent press(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, "\r", repeats);
            QCoreApplication::sendEvent(&page.view, &press);
        }
        QCOMPARE(int(core.doc()->fixtures().count()), added);
    }
}

/** A drag whose press is taken away is over: the list stays */
void Pages_Test::cancelledDragEnds()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 8; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    QVariantList ids;
    for (int i = 0; i < 40; i++)
        ids << int(newScene(core, core.zones()->zone(0), QString("S%1").arg(i))->id());
    core.playbacks()->setSlotsPerPage(20);
    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->updateSection(0, sid, { { "cols", 24 }, { "rows", 2 } });
    core.surface()->setItem(0, sid, 0, { { "action", "scene" }, { "functionId", ids.first() } });
    const int song = core.effects()->createSuperScene("Song", -1);
    const QByteArray row = "row:/" + QByteArray::number(ids.first().toInt());

    struct Case { QByteArray qml; const char *from; QByteArray in; const char *list; const char *position; bool down; };
    const QList<Case> cases = {
        { "LivePage { anchors.fill: parent }", "groupGrip", "liveGroup0", "liveGroups", "contentX", false },
        { "LivePage { anchors.fill: parent }", "sceneGrip", "liveGroup0", "liveGroups", "contentX", false },
        { "ShowPage { anchors.fill: parent; editing: true }", "cell0", "", "sectionTable", "contentX", false },
        { "SceneBrowser { anchors.fill: parent }", row.constData(), "", "sceneList", "contentY", true },
        { "PlaybacksPage { anchors.fill: parent; assignOpen: true }", row.constData(), "", "playbackStrips", "contentX", false },
        { "SuperSceneEditor { objectName: \"editor\"; anchors.fill: parent; info: ({ id: " + QByteArray::number(song) + " }) }",
          row.constData(), "", "timelineGrid", "scrollX", false }
    };
    for (const Case &c : cases)
    {
        PageView page(&core);
        QCOMPARE(page.open(c.qml, QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *in = c.in.isEmpty() ? nullptr : page.item(c.in);
        QQuickItem *list = page.item(c.list);
        QVERIFY2(list != nullptr, c.list);
        QQuickItem *moves = page.item("editor") != nullptr ? page.item("editor") : list;
        const QPoint edge = c.down ? PageView::at(list, list->width() / 2, list->height() - 4)
                                   : PageView::at(list, list->width() - 4, list->height() / 2);
        // (the grip of a scene shows with the hand on it)
        if (qstrcmp(c.from, "sceneGrip") == 0)
        {
            QTest::mouseMove(&page.view, PageView::at(page.item("groupScenes", in), 40, 60));
            QTRY_VERIFY(page.item(c.from, in) != nullptr && page.item(c.from, in)->isVisible());
        }
        // (first well inside: what comes from beside the list doesn't move it on its way)
        page.dragTo(PageView::centre(page.item(c.from, in)), PageView::centre(list));
        QTest::mouseMove(&page.view, edge, 5);
        const QString failed = page.cancelDrag([&]() { return moves->property(c.position).toDouble(); });
        QVERIFY2(failed.isEmpty(), qPrintable(QString("%1 %2: %3").arg(QString(c.qml).section(' ', 0, 0), c.from, failed)));
        page.release(edge);
        QCOMPARE(page.warnings.join('\n'), QString());
    }
}

/** The wheel in the middle of a drag: what is dragged lands on what came under
 *  the hand, without moving it */
void Pages_Test::wheelWhileDragging()
{
    ScopedTestSettings settings;
    DtcCore core;
    for (int i = 1; i <= 8; i++)
        core.zones()->addZone(QString("G%1").arg(i));
    const quint32 scene = newScene(core, core.zones()->zone(0), "S")->id();
    PageView page(&core);
    QCOMPARE(page.open("LivePage { anchors.fill: parent }", QSize(900, 600)), QString());
    page.nextFrame();
    QQuickItem *flick = page.item("liveGroups");
    QQuickItem *one = page.item("liveGroup0");
    QTest::mouseMove(&page.view, PageView::at(page.item("groupScenes", one), 40, 60));
    QQuickItem *grip = nullptr;
    QTRY_VERIFY((grip = page.item("sceneGrip", one)) != nullptr && grip->isVisible());
    const QPoint there = PageView::centre(page.item("liveGroup1"));
    page.dragTo(PageView::centre(grip), there);
    QTest::qWait(50);
    // (two groups go by, and the hand is still)
    const qreal column = page.item("liveGroup2")->x() - page.item("liveGroup1")->x();
    page.wheel(there, qRound(2 * column / 120));
    QTRY_VERIFY(flick->property("contentX").toDouble() > column);
    QTest::qWait(400);
    int under = -1;
    for (int i = 0; i < 8; i++)
        if (QQuickItem *group = page.item(QString("liveGroup%1").arg(i)))
            if (group->contains(group->mapFromScene(QPointF(there))))
                under = i;
    QVERIFY(under > 1);
    page.release(there);
    QTRY_VERIFY2(core.zones()->zone(under)->functionIDs().contains(scene), qPrintable(QString::number(under)));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A fader and a dial of a table that scrolls: the Flash is held and the dial
 *  turns though the hand slides */
void Pages_Test::faderHeldOnATable()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "S");
    std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
    for (const char *type : { "faders", "dials" })
    {
        core.surface()->addPage(type, type);
        const int index = int(core.surface()->pages().count()) - 1;
        const QString sid = core.surface()->pages().at(index).toMap().value("root").toMap().value("id").toString();
        core.surface()->updateSection(index, sid, { { "cols", 24 } });
        core.surface()->setItem(index, sid, 0, { { "targets", QVariantList({ QVariantMap({ { "target", "scene" }, { "functionId", int(scene->id()) } }) }) } });
        PageView page(&core);
        QCOMPARE(page.open(QString("ShowPage { anchors.fill: parent; currentPage: %1 }").arg(index), QSize(900, 600)), QString());
        page.nextFrame();
        QQuickItem *table = page.item("sectionTable");
        QVERIFY(table != nullptr);
        QVERIFY(table->property("contentWidth").toDouble() > table->width() + 100);
        const bool fader = qstrcmp(type, "faders") == 0;
        QQuickItem *control = page.item(fader ? "faderFlash" : "surfaceDial");
        QVERIFY(control != nullptr);
        const QVariantMap item = core.surface()->item(index, sid, 0);
        auto held = [&]() { return fader ? core.surface()->level(item) > 0.9 : control->property("held").toDouble() >= 0; };
        const QPoint from = PageView::centre(control);
        QTest::touchEvent(&page.view, finger.get()).press(0, from, &page.view);
        QVERIFY2(held(), type);
        for (int step = 1; step <= 10; step++)
        {
            QTest::touchEvent(&page.view, finger.get()).move(0, from - QPoint(5 * step, 0), &page.view);
            QTest::qWait(10);
            QVERIFY2(held(), type);
        }
        QCOMPARE(table->property("contentX").toDouble(), 0.0);
        QTest::touchEvent(&page.view, finger.get()).release(0, from - QPoint(50, 0), &page.view);
        QTRY_VERIFY2(held() == false, type);
        QCOMPARE(page.warnings.join('\n'), QString());
    }
}

/** A double click on the ruler plays from there, once */
void Pages_Test::rulerDoubleClick()
{
    ScopedTestSettings settings;
    DtcCore core;
    const quint32 song = quint32(core.effects()->createSuperScene("Song", -1));
    PageView page(&core);
    QCOMPARE(page.open(QString("SuperSceneEditor { anchors.fill: parent; info: ({ id: %1 }) }").arg(song), QSize(1000, 600)), QString());
    page.nextFrame();
    QSignalSpy started(core.timeline(), &TimelineEditor::playingChanged);
    QTest::mouseDClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::at(page.item("timelineRuler"), 300, 15));
    QCOMPARE(core.timeline()->playingId(), int(song));
    QCOMPARE(int(started.count()), 1);
    core.timeline()->stop();
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** More or fewer columns: the panel doesn't go on with another control, the
 *  one that took the place of the one selected */
void Pages_Test::columnsLeaveTheSelection()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.surface()->addPage("P", "buttons");
    const QString sid = core.surface()->pages().at(0).toMap().value("root").toMap().value("id").toString();
    core.surface()->updateSection(0, sid, { { "cols", 3 }, { "rows", 2 } });
    for (int cell = 0; cell < 6; cell++)
        core.surface()->setItem(0, sid, cell, { { "action", "scene" }, { "label", QString::number(cell) } });
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { objectName: \"page\"; anchors.fill: parent; editing: true }", QSize(1200, 800)), QString());
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("cell3")));
    QCOMPARE(page.item("page")->property("selectedCell").toInt(), 3);
    page.nextFrame();
    QQuickItem *columns = page.item("sectionColumns");
    QVERIFY(columns != nullptr);
    columns->setProperty("value", 4);
    QVERIFY(QMetaObject::invokeMethod(columns, "valueModified"));
    QCOMPARE(core.surface()->item(0, sid, 4).value("label").toString(), QString("3"));
    QCOMPARE(page.item("page")->property("selectedCell").toInt(), -1);
    QCOMPARE(page.item("page")->property("selectedSection").toString(), sid);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The mapping of a control of the SHOW goes with it to another cell, to
 *  another section and with the columns; undone, it comes back */
void Pages_Test::mappingsFollowTheControls()
{
    ScopedTestSettings settings;
    DtcCore core;
    ShowSurface *surface = core.surface();
    surface->addPage("P", "dials");
    const QString left = surface->pages().at(0).toMap().value("root").toMap().value("id").toString();
    const QString right = surface->splitSection(0, left, "h");
    surface->updateSection(0, left, { { "cols", 3 }, { "rows", 2 } });
    surface->updateSection(0, right, { { "type", "faders" }, { "cols", 3 } });
    const QVariantList bpm({ QVariantMap({ { "target", "bpm" } }) });
    surface->setItem(0, left, 3, { { "targets", bpm }, { "label", "One" } });
    surface->setItem(0, left, 0, { { "targets", bpm }, { "label", "Two" } });
    const int id = core.mapping()->addMapping({ { "target", "surfaceFader" }, { "source", "midi" }, { "page", 0 }, { "section", left }, { "cell", 3 } });
    const int first = core.mapping()->addMapping({ { "target", "surfaceFader" }, { "source", "midi" }, { "page", 0 }, { "section", left }, { "cell", 0 } });
    auto at = [&core, &left](int mapping) {
        const QVariantMap m = core.mapping()->mapping(mapping);
        return QString("%1 %2").arg(m.value("section").toString() == left ? "left" : "right").arg(m.value("cell").toInt());
    };
    // (the edits are one each: undone one by one)
    QTest::qWait(700);
    surface->moveItem(0, left, 3, 0);
    QCOMPARE(at(id), QString("left 0"));
    QCOMPARE(at(first), QString("left 3"));
    QTest::qWait(700);
    surface->updateSection(0, left, { { "cols", 4 } });
    QCOMPARE(at(id), QString("left 0"));
    QCOMPARE(at(first), QString("left 4"));
    QTest::qWait(700);
    QVERIFY(surface->moveItemTo(0, left, 4, right, 2));
    QCOMPARE(at(first), QString("right 2"));
    QTest::qWait(700);

    surface->undo();
    QCOMPARE(at(first), QString("left 4"));
    surface->undo();
    QCOMPARE(at(first), QString("left 3"));
    surface->undo();
    QCOMPARE(at(first), QString("left 0"));
    QCOMPARE(at(id), QString("left 3"));
    surface->redo();
    QCOMPARE(at(first), QString("left 3"));
    surface->redo();
    surface->redo();
    QCOMPARE(at(first), QString("right 2"));
    QCOMPARE(at(id), QString("left 0"));
}

/** A control copied is of its show (the scenes of another one have other IDs),
 *  and it isn't pasted once its scene is deleted */
void Pages_Test::copiedStaysInItsShow()
{
    ScopedTestSettings settings;
    DtcCore core;
    ShowSurface *surface = core.surface();
    const int scene = int(newScene(core, nullptr, "S")->id());
    surface->addPage("P", "buttons");
    auto root = [surface]() { return surface->pages().at(0).toMap().value("root").toMap().value("id").toString(); };
    surface->setItem(0, root(), 0, { { "action", "scene" }, { "functionId", scene } });
    const QVariantMap copied = surface->item(0, root(), 0);
    PageView page(&core);
    QCOMPARE(page.open("ShowPage { objectName: \"page\"; anchors.fill: parent; editing: true }", QSize(1200, 800)), QString());
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("cell0")));
    QVERIFY(QMetaObject::invokeMethod(page.item("page"), "copyCell"));
    QVERIFY(page.item("page")->property("copied").isNull() == false);
    QVERIFY(surface->pasteItem(0, root(), 1, copied, "buttons"));
    core.doc()->deleteFunction(quint32(scene));
    QCOMPARE(surface->pasteItem(0, root(), 2, copied, "buttons"), false);
    core.newShow();
    QVERIFY(page.item("page")->property("copied").isNull());
}

/** Another scene of steps opens on its first step, not on the ones selected in
 *  the one before */
void Pages_Test::stepsOfAnotherScene()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    QList<int> ids;
    for (const char *name : { "One", "Two" })
    {
        ids << core.effects()->createSteps(name);
        for (int i = 0; i < 3; i++)
            QVERIFY(core.effects()->addStep(quint32(ids.last()), -1));
    }
    PageView page(&core);
    QCOMPARE(page.open(QString("StepsEditor { objectName: \"steps\"; anchors.fill: parent; property int shown: %1; info: Core.effects.info(shown) }").arg(ids[0]),
                       QSize(1100, 600)), QString());
    QQuickItem *editor = page.item("steps");
    editor->setProperty("selected", QVariantList({ 2, 3 }));
    editor->setProperty("shown", ids[1]);
    QCOMPARE(editor->property("selected").toList(), QVariantList({ 0 }));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The time being typed in a step is of that step, though the step is dragged
 *  before Enter */
void Pages_Test::typedStaysWithItsStep()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.patch()->addFixtures("Generic", KGenericDimmerModel, "", "Dimmer", 0, 1, 1, 0, 1);
    core.programmer()->select(core.doc()->fixtures().first()->id());
    QCOMPARE(core.programmer()->setDimmer(200), 1);
    const quint32 id = quint32(core.effects()->createSteps("Steps"));
    for (int i = 0; i < 3; i++)
        QVERIFY(core.effects()->addStep(id, -1));
    for (int i = 0; i < 4; i++)
        core.effects()->setStepTimes(id, { i }, (i + 1) * 100, -1, -1);
    PageView page(&core);
    QCOMPARE(page.open(QString("StepsEditor { objectName: \"steps\"; id: steps; anchors.fill: parent; property int again: 0; info: { again; return Core.effects.info(%1) } }"
                               "Connections { target: Core.effects; function onEdited() { steps.again++ } }").arg(id), QSize(1100, 600)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    page.nextFrame();
    auto row = [&page](int i) { return page.item(QString("step%1").arg(i)); };
    auto grip = [&](int i) { return PageView::centre(page.item("stepGrip", row(i))); };
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item("stepFadeIn", row(0))));
    QTest::keyClick(&page.view, 'A', Qt::ControlModifier);
    QTest::keyClick(&page.view, '9');
    const QPoint end = grip(3) + QPoint(0, 15);
    page.dragTo(grip(0), end);
    page.release(end);
    page.nextFrame();
    // (whatever takes the keyboard next)
    page.item("steps")->forceActiveFocus();
    QStringList times;
    for (const QVariant &v : core.effects()->steps(id))
        times << QString::number(v.toMap().value("fadeIn").toInt());
    QCOMPARE(times.join(' '), QString("200 300 400 9000"));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The name being typed is of the scene on screen, though another one is
 *  opened before Enter. The search keeps the keyboard */
void Pages_Test::typedStaysWithItsScene()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *one = newScene(core, nullptr, "One"), *two = newScene(core, nullptr, "Two");
    PageView page(&core);
    QCOMPARE(page.open("ScenesPage { anchors.fill: parent }", QSize(1300, 750)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    page.nextFrame();
    auto open = [&page](Scene *scene) {
        QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(page.item(QString("row:/%1").arg(scene->id()))));
        page.nextFrame();
    };
    open(one);
    QQuickItem *name = page.item("sceneName");
    QVERIFY(name != nullptr && name->isVisible());
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(name));
    QTest::keyClick(&page.view, 'A', Qt::ControlModifier);
    QTest::keyClick(&page.view, 'x');
    open(two);
    QCOMPARE(one->name(), QString("x"));
    QCOMPARE(two->name(), QString("Two"));
    QCOMPARE(name->property("text").toString(), QString("Two"));

    QQuickItem *search = page.item("sceneSearch");
    QVERIFY(search != nullptr);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(search));
    open(one);
    QVERIFY(search->hasActiveFocus());
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A key typed for a mapping takes it out of the ones the search shows: the
 *  mapping clicked is the one chosen, not the one that goes to its place */
void Pages_Test::typedStaysWithItsMapping()
{
    ScopedTestSettings settings;
    DtcCore core;
    QList<int> ids;
    for (int i = 0; i < 3; i++)
        ids << core.mapping()->addMapping({ { "target", "blackout" }, { "source", "key" }, { "key", "z" } });
    PageView page(&core);
    QCOMPARE(page.open(QString("MappingsPage { objectName: \"page\"; anchors.fill: parent; selectedId: %1 }").arg(ids[0]), QSize(1200, 800)), QString());
    page.view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&page.view));
    page.item("mappingSearch")->setProperty("text", "z");
    page.nextFrame();
    QQuickItem *list = page.item("mappingRows");
    QCOMPARE(list->property("count").toInt(), 3);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, Screen::centre(page.item("mappingKey")));
    QTest::keyClick(&page.view, 'A', Qt::ControlModifier);
    QTest::keyClick(&page.view, 'q');
    // (the second row: 46 high, 3 between them)
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, list->mapToScene(QPointF(120, 46 + 3 + 23)).toPoint());
    QCOMPARE(core.mapping()->mapping(ids[0]).value("key").toString(), QString("q"));
    QCOMPARE(page.item("page")->property("selectedId").toInt(), ids[1]);
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The handles of a block of the timeline: its fades, dragged */
void Pages_Test::fadeHandles()
{
    ScopedTestSettings settings;
    DtcCore core;
    Scene *scene = newScene(core, nullptr, "A scene");
    TimelineEditor *timeline = core.timeline();
    const quint32 song = quint32(core.effects()->createSuperScene("Song", -1));
    const int track = timeline->show(song).value("tracks").toList().at(0).toMap().value("id").toInt();
    const int id = timeline->addBlock(song, track, scene->id(), 0);
    timeline->resizeBlock(song, id, 0, 5000);
    PageView page(&core);
    QCOMPARE(page.open(QString("SuperSceneEditor { objectName: \"editor\"; anchors.fill: parent; info: ({ id: %1 }) }").arg(song), QSize(1000, 600)),
             QString());
    page.nextFrame();
    QQuickItem *editor = page.item("editor");
    QVERIFY(editor->setProperty("snapOn", false));
    const qreal px = editor->property("pxPerMs").toDouble();
    auto block = [&]() { return page.item(QString("block%1").arg(id)); };
    auto fade = [&](const char *name) {
        for (const QVariant &b : timeline->show(song).value("tracks").toList().at(0).toMap().value("blocks").toList())
            if (b.toMap().value("id").toInt() == id)
                return b.toMap().value(name).toInt();
        return -1;
    };
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(block()));
    page.nextFrame();
    QVERIFY(block()->width() > 100);
    const int wanted = qRound(40 / px);
    QPoint at = PageView::at(block(), 1, 1);
    page.dragTo(at, at + QPoint(40, 0));
    page.release(at + QPoint(40, 0));
    QVERIFY2(qAbs(fade("fadeIn") - wanted) <= 2 / px, qPrintable(QString("%1 %2").arg(fade("fadeIn")).arg(wanted)));
    page.nextFrame();
    at = PageView::at(block(), block()->width() - 1, 1);
    page.dragTo(at, at - QPoint(40, 0));
    page.release(at - QPoint(40, 0));
    QVERIFY2(qAbs(fade("fadeOut") - wanted) <= 2 / px, qPrintable(QString("%1 %2").arg(fade("fadeOut")).arg(wanted)));
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** A long time is read as it is written (no thousands), and the − and + of a
 *  time in hundredths go by tenths */
void Pages_Test::longTimes()
{
    ScopedTestSettings settings;
    DtcCore core;
    PageView page(&core);
    QCOMPARE(page.open("Item { objectName: \"times\"; function read(text) { return Theme.parseNumber(text, -1) }\n"
                       "    function again(spin, name) { const l = Qt.locale(name), text = spin.textFromValue(spin.to, l);\n"
                       "    return spin.valueFromText(text, l) === spin.to && (text.match(spin.validator.regularExpression) || [])[0] === text ? \"\" : text } }\n"
                       "TimeSpin { objectName: \"tenths\"; engineValue: 1000 }\n"
                       "TimeSpin { objectName: \"hundredths\"; decimals: 2; engineValue: 1000 }", QSize(400, 200)), QString());
    // (typed with thousands too)
    const QList<QPair<QString, double>> numbers = { { "2,5 s", 2.5 }, { "1.5 m", 1.5 }, { "-3", -3 }, { "1,200.0 s", 1200 }, { "1.200,5", 1200.5 },
                                                    { "1.234.567,5", 1234567.5 }, { "", -1 }, { "s", -1 } };
    for (const auto &number : numbers)
    {
        QVariant read;
        QVERIFY(QMetaObject::invokeMethod(page.item("times"), "read", Q_RETURN_ARG(QVariant, read), Q_ARG(QVariant, number.first)));
        QVERIFY2(qFuzzyCompare(read.toDouble(), number.second), qPrintable(QString("%1: %2").arg(number.first).arg(read.toDouble())));
    }
    for (const char *name : { "tenths", "hundredths" })
    {
        QQuickItem *spin = page.item(name);
        const double second = spin->property("perSecond").toDouble();
        QVERIFY(QMetaObject::invokeMethod(spin, "increase"));
        QCOMPARE(spin->property("value").toInt() / second, 1.1);
        for (const char *language : { "en_US", "es_ES", "fr_FR" })
        {
            QVariant wrong;
            QVERIFY(QMetaObject::invokeMethod(page.item("times"), "again", Q_RETURN_ARG(QVariant, wrong),
                                              Q_ARG(QVariant, QVariant::fromValue(spin)), Q_ARG(QVariant, language)));
            QCOMPARE(wrong.toString(), QString());
        }
    }
    QCOMPARE(page.warnings.join('\n'), QString());
}

/** The view of a super scene is not that of the one with its ID in the show
 *  before */
void Pages_Test::timelineOfAnotherShow()
{
    ScopedTestSettings settings;
    DtcCore core;
    PageView page(&core);
    QCOMPARE(page.open("ScenesPage { objectName: \"scenes\"; anchors.fill: parent }", QSize(1300, 700)), QString());
    auto song = [&]() {
        const int id = core.effects()->createSuperScene("Song", -1);
        const int track = core.timeline()->show(quint32(id)).value("tracks").toList().at(0).toMap().value("id").toInt();
        core.timeline()->addBlock(quint32(id), track, newScene(core, nullptr, "S")->id(), 200000);
        QMetaObject::invokeMethod(page.item("scenes"), "select", Q_ARG(QVariant, id));
        const bool open = QTest::qWaitFor([&page]() { return page.item("superScene") != nullptr; }, 3000);
        page.nextFrame();
        return open ? id : -1;
    };
    const int id = song();
    QVERIFY(page.item("superScene") != nullptr);
    QVERIFY(page.item("superScene")->setProperty("scrollX", 900.0));
    core.newShow();
    QTRY_VERIFY(page.item("superScene") == nullptr);
    QCOMPARE(song(), id);
    QVERIFY(page.item("superScene") != nullptr);
    QCOMPARE(page.item("superScene")->property("scrollX").toDouble(), 0.0);
}

/** «Fijar»: the button holds the selected heads that have a position (grey
 *  without one, half lit with some of them) and the plan of Program puts a
 *  padlock on them */
void Pages_Test::heldOnScreen()
{
    ScopedTestSettings settings;
    DtcCore core;
    core.doc()->fixtureDefCache()->load(QDir(QStringLiteral(DTC_QML "/../fixtures/Generic")));
    QCOMPARE(core.patch()->addFixtures("Generic", "Moving Head Wash RGBW", "10ch Basic", "Head", 0, 21, 3), 3);
    QList<quint32> ids;
    for (const Fixture *f : core.doc()->fixtures())
        ids << f->id();
    PageView page(&core);
    QCOMPARE(page.open("XYGrid { }", QSize(700, 500)), QString());
    core.programmer()->selectFixtures({ ids[0], ids[1] });
    page.nextFrame();
    QQuickItem *hold = page.item("holdPosition");
    QVERIFY(hold != nullptr);
    QVERIFY(hold->isEnabled() == false);
    core.programmer()->setPosition(0.2, 0.9);
    QTRY_VERIFY(hold->isEnabled());
    QVERIFY(hold->property("highlighted").toBool() == false);
    page.nextFrame();
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(hold));
    QTRY_VERIFY(hold->property("highlighted").toBool());
    QCOMPARE(core.programmer()->heldFixtures().count(), 2);
    // (with one that has no position: not all of them stay still, and it lets
    // go the ones that do)
    core.programmer()->selectAll();
    QTRY_VERIFY(hold->property("partial").toBool());
    QVERIFY(hold->property("highlighted").toBool() == false);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(hold));
    QCOMPARE(core.programmer()->heldFixtures().count(), 0);
    QTest::mouseClick(&page.view, Qt::LeftButton, Qt::NoModifier, PageView::centre(hold));
    QCOMPARE(core.programmer()->heldFixtures().count(), 2);
    core.programmer()->setPosition(0.4, 0.4);
    QTRY_VERIFY(hold->property("partial").toBool());
    QVERIFY(hold->property("highlighted").toBool() == false);
    // (before the next page: opened with heads selected, FxPanel tells of a
    // loop in its paramLabel, and both pages hear it)
    QCOMPARE(page.warnings.join('\n'), QString());

    PageView program(&core);
    QCOMPARE(program.open("ProgrammerPage { anchors.fill: parent }", QSize(1200, 700)), QString());
    program.nextFrame();
    // (seen or not: the page opens with the cards)
    auto locks = [&program]() {
        int count = 0;
        for (QObject *badge : program.objects("lockBadge"))
            count += badge->property("held").toBool() ? 1 : 0;
        return count;
    };
    QTRY_COMPARE(locks(), 2);
    core.programmer()->selectFixtures({ ids[0] });
    core.programmer()->setPositionHeld(false);
    QTRY_COMPARE(locks(), 1);
}

#include "pages_test.moc"
