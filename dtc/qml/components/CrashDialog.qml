/*
  DMX Total Control
  CrashDialog.qml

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

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DMXTotalControl
import DMXTotalControl.Backend

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: the dialog of the start after a
 * session that didn't end cleanly (Core.startup), one at a time:
 *
 * - "resume": «El programa se cerró de golpe», what played and «Volver a lo
 *   que sonaba» (Core.liveResume), with «Recuperar también los cambios sin
 *   guardar» ticked when there is a copy of its show;
 * - "copy": «¿Recuperar el show sin guardar?» and how it closed;
 * - "opening": «El programa se cerró al abrir un show».
 *
 * What has no dialog (nothing to offer, the show opened again after a power
 * cut, a safe start) is a banner of the window: notice and safeNotice.
 *
 * The stage stays at rest until the operator chooses. The dialog never takes
 * the keyboard: no button has a key, Esc stays Parar todo (nothing plays:
 * nothing happens) and never answers it, and a click in its first 500 ms
 * does nothing (a click meant for what was under it). A recovery copy is
 * never deleted by an answer of «Volver» or «Ahora no»: not used, it is kept
 * aside (Open ▾ › «Copias de recuperación»).
 */
Popup {
    id: dialog

    /** The SHOW locked (a kiosk): no «Contar el fallo» */
    property bool locked: false
    /** "resume", "copy", "opening" or "" (closed) */
    property string mode: ""
    /** The banner of the start (nothing to offer...), and the one of a safe start */
    property string notice: ""
    property string safeNotice: ""
    /** The copy pending was offered with what played (resume) */
    readonly property bool copyShown: mode === "resume" && Core.startup.copySameShow && Core.hasRecovery
    /** When it appeared (a click in the first 500 ms does nothing) */
    property double shownAt: 0
    /** The copy dialog comes after this one (case A with a copy pending) */
    property bool copyNext: false
    /** «Volver» is being answered (the offer ends inside it) */
    property bool answering: false
    /** It opened with the copy of its show (resume): unused, it went aside */
    property bool copyOffered: false
    /** (w2fix) «Volver» opens another show than the one open now (its title) */
    property string otherShow: ""
    /** «Contar el fallo» on this log (empty: the session before) */
    signal reportWanted(string log)
    signal message(string text, bool isError)
    /** Answered: what comes next at the start (the problems of the show) */
    signal finished()
    /** (w2fix) «Volver» would replace the show open, which has changes: the
     *  window asks «¿Guardar cambios?», then resumeAnswered() */
    signal saveWanted()

    /** The start: the dialog, or the banners. @return a dialog opened (its
     *  finished() follows); false: nothing to answer */
    function begin() {
        const s = Core.startup
        // (w2fix: a show given from the Explorer opens all the same: the
        // last one isn't opened by itself)
        safeNotice = s.safeStart === 1
            ? qsTr("Safe start: the program closed twice in a row while starting, so the last show hasn't been opened by itself")
            : s.safeStart >= 2
            ? qsTr("Safe start: the program closed three times in a row while starting, so neither has the last show been opened by itself nor the fixtures of your folder been loaded")
            : ""
        if (!s.pending)
            return false
        let shown = ""
        switch (s.kind) {
        case "resume":
            if (Core.liveResume.offered)
                shown = "resume"
            else
                notice = noticeText()
            break
        case "opening":
            if (s.heldBack || s.openingCopy) {
                shown = "opening"
                copyNext = Core.hasRecovery
            } else {
                notice = noticeText()
                if (Core.hasRecovery)
                    shown = "copy"
            }
            break
        case "resuming":
            if (Core.hasRecovery)
                shown = "copy"
            else
                notice = noticeText()
            break
        case "copy":
            if (Core.hasRecovery)
                shown = "copy"
            else if (s.endKind !== "clean" && s.endKind !== "update")
                notice = noticeText()
            break
        case "notice":
            notice = noticeText()
            break
        }
        // (the banner is the answer: nothing more to show at the start)
        if (shown.length === 0) {
            s.dismiss()
            return false
        }
        show(shown)
        return true
    }
    function show(kind) {
        mode = kind
        open()
    }
    /** Done with this one: the next, or the end of the start */
    function done() {
        close()
        if (copyNext && Core.hasRecovery) {
            copyNext = false
            show("copy")
            return
        }
        copyNext = false
        mode = ""
        Core.startup.dismiss()
        finished()
    }
    /** A click within 500 ms of its appearing does nothing */
    function ready() {
        return Date.now() - shownAt >= 500
    }

    /** "23:41", or "23:41 on 21/11/26" another day */
    function clock(d) {
        if (!d || isNaN(d.getTime()))
            return "—"
        const time = d.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
        if (d.toDateString() === new Date().toDateString())
            return time
        return qsTr("%1 on %2").arg(time).arg(d.toLocaleDateString(Qt.locale(), Locale.ShortFormat))
    }
    /** How it closed, the show it had open ($show: its title) */
    function closeLine(show) {
        const at = clock(Core.startup.closedAt)
        const name = show.length > 0 ? show : qsTr("Untitled show")
        let line
        if (Core.startup.endKind === "fault")
            line = qsTr("Last time, at %1, DMX Total Control closed because of a fault, with “%2” open.").arg(at).arg(name)
        else if (Core.startup.endKind === "windows")
            line = qsTr("Last time, at %1, Windows shut down with DMX Total Control open and “%2” loaded.").arg(at).arg(name)
        else
            line = qsTr("Last time, at %1, DMX Total Control closed without being asked to (a power cut, the Task Manager or Windows), with “%2” open.").arg(at).arg(name)
        if (Core.startup.afterFault)
            line += " " + qsTr("The program opened again by itself.")
        return line
    }
    /** The banner when nothing is to be answered */
    function noticeText() {
        const s = Core.startup
        const at = clock(s.closedAt)
        let text
        if (s.kind === "opening")
            text = qsTr("Last time the program closed while opening “%1” (%2): this time it has opened").arg(s.openingTitle).arg(at)
        else if (s.kind === "resuming")
            text = qsTr("Last time the program closed while bringing back what was playing (%1): this time it is not offered").arg(at)
                   // (w2fix: it closed while the copy itself was opening)
                   + (s.copyAside ? "  ·  " + qsTr("The recovery copy was kept aside, not deleted: Open ▾ › Recovery copies") : "")
        else if (s.whileClosing)
            text = qsTr("Last time the program closed unexpectedly while it was closing (%1)").arg(at)
        else if (s.endKind === "fault")
            text = qsTr("Last time the program closed because of a fault (%1)").arg(at)
        else if (s.endKind === "windows")
            text = qsTr("Last time Windows shut down with the program open (%1)").arg(at)
        else
            text = qsTr("Last time the program closed unexpectedly (%1)").arg(at)
        if (s.untitledLost)
            text += "  ·  " + qsTr("What was playing was of an untitled show that had not been saved")
        if (Core.liveResume.showStopRestored)
            text += "  ·  " + qsTr("The show stop was on: it is on again")
        if (s.afterFault)
            text += "  ·  " + qsTr("The program opened again by itself")
        return text
    }

    /** «Volver a lo que sonaba» (the button; the guard of 500 ms checked) */
    function resumeNow() {
        const withCopy = copyShown
        Core.liveResume.useCopy = withCopy && copyBox.checked
        // (w2fix) the show open has changes and «Volver» replaces it: asked
        // first («¿Guardar cambios?»), then resumeAnswered()
        if (Core.modified && Core.liveResume.replacesOpenShow()) {
            saveWanted()
            return
        }
        resumeAnswered()
    }
    /** ... once the changes of the show open were saved or left */
    function resumeAnswered() {
        const withCopy = copyShown
        // (the offer ends inside: this answer closes the dialog, not onEnded)
        answering = true
        const answered = Core.liveResume.resume(true)
        answering = false
        // (the copy couldn't be opened: the offer stands, without it now)
        if (!answered && Core.liveResume.offered)
            return
        if (withCopy && !copyBox.checked && !Core.hasRecovery)
            message(qsTr("The unsaved changes are kept aside: Open ▾ › Recovery copies"), false)
        done()
    }
    /** «Ahora no»: the copy decided now, the offer stays as the bar */
    function notNow() {
        const withCopy = copyShown
        Core.liveResume.useCopy = withCopy && copyBox.checked
        Core.liveResume.notNow()
        if (withCopy && !copyBox.checked && !Core.hasRecovery)
            message(qsTr("The unsaved changes are kept aside: Open ▾ › Recovery copies"), false)
        done()
    }
    /** The developer option --crash-ui (screenshots only) */
    function devStep(step) {
        if (step === "notnow" && mode === "resume")
            notNow()
        else if (step === "nocopy" && copyShown) {
            copyBox.checked = false
            Core.liveResume.useCopy = false
        }
        else if (step === "report")
            reportWanted("")
    }

    // the offer ended while it is asked (the pad, the phone, a start by hand,
    // 30 minutes): the dialog goes, the stage as it is
    Connections {
        target: Core.liveResume
        function onEnded(reason) {
            if (!dialog.visible || dialog.mode !== "resume" || dialog.answering)
                return
            if (reason !== "used")
                dialog.message(qsTr("What was playing before the close is no longer offered"), false)
            if (dialog.copyOffered && !copyBox.checked && !Core.hasRecovery)
                dialog.message(qsTr("The unsaved changes are kept aside: Open ▾ › Recovery copies"), false)
            dialog.done()
        }
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    // (as wide as its buttons need: four for a copy that closed it while opening)
    width: Math.min(Math.max(560, buttonRow.implicitWidth + leftPadding + rightPadding), parent ? parent.width - 48 : 560)
    modal: true
    // (never the keyboard: Esc stays Stop all, no key answers it)
    focus: false
    closePolicy: Popup.NoAutoClose
    padding: 20
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
    onOpened: {
        shownAt = Date.now()
        copyOffered = copyShown
        // (w2fix: the pad, a key, the phone in its first 500 ms: no answer)
        if (mode === "resume") {
            Core.liveResume.markAsked()
            const its = Core.liveResume.showTitle.length > 0 ? Core.liveResume.showTitle : qsTr("Untitled show")
            otherShow = Core.liveResume.otherShowOpen() && Core.showTitle !== its ? Core.showTitle : ""
        }
    }

    contentItem: ColumnLayout {
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            IconLabel {
                icon: dialog.mode === "copy" ? Theme.iconUndo : Theme.iconWarning
                size: 18
                color: dialog.mode === "copy" ? Theme.accent : Theme.readable(Theme.warning, Theme.surface)
            }
            Text {
                Layout.fillWidth: true
                text: dialog.mode === "resume" ? qsTr("The program closed unexpectedly")
                    : dialog.mode === "opening" ? qsTr("The program closed while opening a show")
                    : qsTr("Recover the unsaved show?")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
            }
        }

        // how it closed (the copy of a clean end: only the copy)
        Text {
            Layout.fillWidth: true
            visible: dialog.mode === "resume" || (dialog.mode === "copy" && Core.startup.endKind !== "clean"
                                                 && Core.startup.endKind !== "update" && Core.startup.endKind !== "")
            text: dialog.mode === "resume" ? dialog.closeLine(Core.liveResume.showTitle) : dialog.closeLine(Core.recoveryShow)
            color: Theme.text
            wrapMode: Text.WordWrap
        }

        // «El programa se cerró de golpe»: what played, the stage now
        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.mode === "resume"
            spacing: 6
            Text {
                Layout.fillWidth: true
                // (w2fix: of the session before the last one, kept while it
                // was offered then: its own time)
                text: Core.startup.heldSnapshot
                      ? qsTr("At %1 it was playing: %2.").arg(dialog.clock(Core.liveResume.closedAt)).arg(Core.liveResume.summary)
                      : qsTr("It was playing: %1.").arg(Core.liveResume.summary)
                color: Theme.text
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            // (w2fix) «Volver» opens its show over the one open now
            Text {
                Layout.fillWidth: true
                visible: dialog.otherShow.length > 0
                text: qsTr("Back to what was playing opens “%1” instead of “%2”.")
                      .arg(Core.liveResume.showTitle.length > 0 ? Core.liveResume.showTitle : qsTr("Untitled show"))
                      .arg(dialog.otherShow)
                color: Theme.readable(Theme.warning, Theme.surface)
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("The stage is at rest: nothing plays until you choose.")
                      + (Core.liveResume.hasParks ? " " + qsTr("The parked channels stay parked.") : "")
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: Core.liveResume.wasArmed || Core.liveResume.hasProtected
                text: qsTr("The special effects stay disarmed and never fire by themselves.")
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: Core.liveResume.showFileChanged
                text: qsTr("The show file has changed since then: only what is still in it comes back.")
                color: Theme.readable(Theme.warning, Theme.surface)
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: Core.liveResume.showStopRestored
                text: qsTr("The show stop was on: it is on again.")
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
            // the copy of its show: ticked; unticked, kept aside (never deleted)
            CheckBox {
                id: copyBox
                Layout.fillWidth: true
                visible: dialog.copyShown
                focusPolicy: Qt.NoFocus
                checked: Core.liveResume.useCopy
                // (the pad, the SHOW button and the phone accept it as it is shown)
                onToggled: Core.liveResume.useCopy = checked
                // (the time of the copy kept together: no break inside it)
                text: qsTr("Also recover the unsaved changes (copy of %1)").arg(Core.recoveryTime.replace(/ /g, " "))
                // (w2fix: a long label wraps, never cut: in German the time of
                // the copy, which decides the tick, was lost)
                contentItem: Text {
                    leftPadding: copyBox.indicator.width + copyBox.spacing
                    text: copyBox.text
                    font: copyBox.font
                    color: Theme.text
                    wrapMode: Text.WordWrap
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 28
                visible: dialog.copyShown && !copyBox.checked
                text: qsTr("The copy is kept aside, not deleted: Open ▾ › Recovery copies.")
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
        }

        // the copy (E; C: what was being brought back isn't offered again)
        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.mode === "copy"
            spacing: 6
            Text {
                Layout.fillWidth: true
                visible: Core.startup.kind === "resuming"
                text: qsTr("Last time it closed while bringing back what was playing: this time it is not offered.")
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("There is a recovery copy of “%1” from %2, with the changes that weren't saved.")
                      .arg(Core.recoveryShow).arg(Core.recoveryTime)
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
        }

        // a show (or a copy) that closed the program while it opened
        Text {
            Layout.fillWidth: true
            visible: dialog.mode === "opening"
            text: Core.startup.openingCopy
                  ? qsTr("Last time, the program closed while opening the recovery copy of “%1”. The copy has been kept aside, not deleted.").arg(Core.startup.openingTitle)
                  : qsTr("Last time, the program closed while opening “%1”. So that it doesn't happen again at the start, it hasn't been opened by itself this time.").arg(Core.startup.openingTitle)
            color: Theme.text
            wrapMode: Text.WordWrap
        }

        RowLayout {
            id: buttonRow
            Layout.fillWidth: true
            Layout.topMargin: 4
            spacing: 8
            // (on the session that closed; the dialog stays)
            AppButton {
                visible: !dialog.locked && Core.startup.endKind !== "clean" && Core.startup.endKind !== "update"
                         && Core.startup.endKind !== ""
                text: qsTr("Report the fault")
                flat: true
                onClicked: if (dialog.ready()) dialog.reportWanted(Core.startup.previousLog)
            }
            Item { Layout.fillWidth: true }

            // resume
            AppButton {
                visible: dialog.mode === "resume"
                text: qsTr("Not now")
                onClicked: if (dialog.ready()) dialog.notNow()
            }
            AppButton {
                visible: dialog.mode === "resume"
                text: qsTr("Back to what was playing")
                iconGlyph: Theme.iconUndo
                primary: true
                onClicked: if (dialog.ready()) dialog.resumeNow()
            }

            // copy
            AppButton {
                visible: dialog.mode === "copy"
                text: qsTr("Discard")
                onClicked: {
                    if (!dialog.ready())
                        return
                    Core.discardRecovery()
                    dialog.done()
                }
            }
            AppButton {
                visible: dialog.mode === "copy"
                text: qsTr("Recover")
                primary: true
                onClicked: {
                    if (!dialog.ready())
                        return
                    const recovered = Core.recoverShow()
                    dialog.message(recovered ? qsTr("Show recovered. Remember to save it.") : Core.lastError, !recovered)
                    dialog.done()
                }
            }

            // opening
            AppButton {
                visible: dialog.mode === "opening"
                text: Core.startup.openingCopy ? qsTr("Open the copy anyway") : qsTr("Open it anyway")
                onClicked: {
                    if (!dialog.ready())
                        return
                    const opened = Core.startup.openAnyway()
                    dialog.message(opened ? qsTr("Opened %1").arg(Core.showTitle) : Core.lastError, !opened)
                    dialog.done()
                }
            }
            AppButton {
                visible: dialog.mode === "opening" && Core.startup.openingCopy
                text: qsTr("Open the saved show")
                onClicked: {
                    if (!dialog.ready())
                        return
                    const opened = Core.startup.openSavedShow()
                    dialog.message(opened ? qsTr("Opened %1").arg(Core.showTitle)
                                          : Core.lastError.length > 0 ? Core.lastError : qsTr("The saved show isn't there"), !opened)
                    dialog.done()
                }
            }
            AppButton {
                visible: dialog.mode === "opening"
                text: qsTr("Close")
                primary: true
                onClicked: if (dialog.ready()) dialog.done()
            }
        }
    }
}
