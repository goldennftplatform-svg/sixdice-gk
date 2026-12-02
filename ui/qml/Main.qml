// SixDice: six dice, three rolls, fifteen categories, thirteen rounds against a deterministic
// opponent. On gamekit (the Logos game SDK): sixdice_core runs the rules, the loop, the record,
// the proof of work and the check; this view only draws the table and sends taps.
//
// Inputs are taps, not held keys: each tap bumps a counter and sets the action code, so the same
// action can be tapped twice in a row and still read as a new tap. GameShell.qml (vendored from
// gamekit) does the rest: start and end screens, the frame loop, pause and give-up, the panel.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Logos.Theme
import Logos.Controls

GameShell {
    id: root
    width: 1200
    height: 760
    coreName: "sixdice_core"
    title: "SixDice"
    blurb: "Six dice, three rolls, fifteen categories, thirteen rounds. Each round you and a deterministic opponent roll a hand and write it in one of the categories still open: the upper half pays the dice (84 or more there earns 35), the lower half pays the card (180 or more earns 20), and the highest total wins. Every hand you write is proven with proof of work; a win holds all thirteen."
    help: "Click a die to hold it, Roll to throw the rest · when the rolls are done, tap a category to write the hand · P pause · Esc give up"
    unitName: "hands"
    panelWidth: 320

    // ── taps: (seq << 8) | act, so a repeated action still reads as a new tap
    property int tapAct: 0
    property int tapSeq: 0
    function tap(a) {
        if (a <= 0) return
        var n = (root.tapSeq + 1) & 0x7ff
        if (n === 0) n = 1
        root.tapSeq = n
        root.tapAct = a
    }
    inputFn: function () { return { act: root.tapAct, seq: root.tapSeq } }

    // ── the picture (sixdice_core's frame["sd"])
    readonly property var sd: root.fr && root.fr.sd ? root.fr.sd : null
    readonly property var diceVals: root.sd && root.sd.dice ? root.sd.dice : []
    readonly property var diceHeld: root.sd && root.sd.held ? root.sd.held : []
    readonly property var avail: root.sd && root.sd.avail ? root.sd.avail : []
    readonly property var catNames: root.sd && root.sd.names ? root.sd.names : []
    readonly property bool myRoll: !!root.sd && root.sd.phase === "roll" && root.sd.rollsLeft > 0
    readonly property bool myScore: !!root.sd && root.sd.phase === "score"
    readonly property bool aiTurn: !!root.sd && root.sd.phase === "ai"
    readonly property bool winding: !!root.sd && root.sd.finished && !(root.fr && root.fr.over)
    readonly property int rollsLeft: root.sd ? root.sd.rollsLeft : 0
    readonly property bool canPush: myRoll && root.rollsLeft === 1 && root.sd && !root.sd.pushUsed
    readonly property int youTotal: root.sd && root.sd.you ? root.sd.you.total : 0
    readonly property int aiTotal: root.sd && root.sd.ai ? root.sd.ai.total : 0

    function turnLine() {
        if (!root.sd) return "Starting…"
        if (root.sd.phase === "ai") return "Opponent's turn…"
        if (root.sd.phase === "score") return "Write the hand in a category"
        if (root.sd.phase === "roll") return "Hold dice, then roll"
        if (root.winding) return "Game complete: proving your hands (" + (root.fr && root.fr.proofs ? root.fr.proofs.found : 0) + "/13)"
        return "Game over"
    }

    prepareFn: function (info, done, fail) {
        root.tapAct = 0
        root.tapSeq = 0
        done()
    }
    wonText: function (f) { return "You won " + root.youTotal + " to " + root.aiTotal }
    whyText: function (f) { return f.why === "" ? "The game ended." : f.why }

    // ── keys: R/space roll, 1–6 hold a die, Q push
    keyFn: function (e, down) {
        if (!down) return false
        const k = e.key
        if (k === Qt.Key_R || k === Qt.Key_Space) { if (root.myRoll) root.tap(1); return true }
        if (k === Qt.Key_Q) { if (root.canPush) root.tap(8); return true }
        if (k >= Qt.Key_1 && k <= Qt.Key_6) { if (root.myRoll) root.tap(2 + (k - Qt.Key_1)); return true }
        return false
    }

    // ── the pips of a die, in face-relative coordinates
    function pips(v) {
        if (v === 1) return [[0.5, 0.5]]
        if (v === 2) return [[0.28, 0.28], [0.72, 0.72]]
        if (v === 3) return [[0.28, 0.28], [0.5, 0.5], [0.72, 0.72]]
        if (v === 4) return [[0.28, 0.28], [0.72, 0.28], [0.28, 0.72], [0.72, 0.72]]
        if (v === 5) return [[0.28, 0.28], [0.72, 0.28], [0.5, 0.5], [0.28, 0.72], [0.72, 0.72]]
        if (v === 6) return [[0.28, 0.24], [0.72, 0.24], [0.28, 0.5], [0.72, 0.5], [0.28, 0.76], [0.72, 0.76]]
        return []
    }

    component Die: Rectangle {
        id: die
        property int value: 0
        property bool held: false
        property bool live: false
        signal tapped()
        width: 60
        height: 60
        radius: 12
        color: held ? "#2c333d" : "#20242b"
        border.width: held ? 3 : 1
        border.color: held ? root.cWarn : "#343b46"
        y: held ? -7 : 0
        Behavior on y { NumberAnimation { duration: 90; easing.type: Easing.OutQuad } }
        Behavior on color { ColorAnimation { duration: 90 } }

        Text {
            anchors.centerIn: parent
            visible: die.value === 0
            text: "–"
            color: root.cFaint
            font.pixelSize: 26
        }
        Repeater {
            model: root.pips(die.value)
            delegate: Rectangle {
                required property var modelData
                width: die.width * 0.15
                height: width
                radius: width / 2
                x: die.width * modelData[0] - width / 2
                y: die.height * modelData[1] - height / 2
                color: die.held ? "#fff2e2" : "#e8ecf2"
            }
        }
        MouseArea {
            anchors.fill: parent
            enabled: die.live
            cursorShape: die.live ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: die.tapped()
        }
    }

    // ── the table
    Item {
        anchors.fill: parent

        Column {
            id: left
            x: 6
            y: 2
            width: parent.width - 384
            spacing: 14

            Row {
                spacing: 12
                Text {
                    text: root.sd ? ("ROUND " + root.sd.round + " / " + root.sd.rounds) : "ROUND -"
                    color: root.cText; font.pixelSize: 20; font.bold: true
                }
                Text {
                    text: root.sd ? (root.sd.phase === "ai" ? "OPPONENT" : "YOU") : ""
                    color: root.aiTurn ? root.cWarn : root.cOk
                    font.pixelSize: 20; font.bold: true
                }
            }
            Text {
                width: parent.width
                text: root.turnLine()
                color: root.cSub; font.pixelSize: 14; wrapMode: Text.Wrap
            }

            Item { width: 1; height: 4 }

            Row {
                spacing: 10
                Repeater {
                    model: 6
                    delegate: Die {
                        required property int index
                        value: root.diceVals.length > index ? root.diceVals[index] : 0
                        held: root.diceHeld.length > index ? root.diceHeld[index] : false
                        live: root.myRoll && root.diceVals.length > index && root.diceVals[index] > 0
                        onTapped: root.tap(2 + index)
                    }
                }
            }

            Row {
                spacing: 12
                LogosButton {
                    text: root.rollsLeft > 0 ? ("Roll (" + root.rollsLeft + " left)") : "Roll"
                    enabled: root.myRoll
                    onClicked: root.tap(1)
                }
                LogosButton {
                    text: root.sd && root.sd.pushUsed ? "Pushed" : "Push"
                    enabled: root.canPush
                    onClicked: root.tap(8)
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.sd && root.sd.pushUsed ? "Push used: a zero hand scores -5 this round" : (root.canPush ? "Push: keep the hand now, and a zero scores -5" : "")
                    color: root.cFaint; font.pixelSize: 12
                    width: left.width - 250
                    wrapMode: Text.Wrap
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: "#2a3038"
            }

            Text {
                width: parent.width
                readonly property var last: root.sd ? root.sd.last : null
                text: last && last.by !== undefined
                      ? ("Last: " + (last.by === "you" ? "you" : "the opponent") + " wrote " + last.pts + " in " + last.name)
                      : "Hold the dice worth keeping; roll the rest. When the rolls are done, write the hand in a category."
                color: root.cSub; font.pixelSize: 13; wrapMode: Text.Wrap
            }

            Text {
                width: parent.width
                text: "Upper half: ones to sixes, pays the dice; 84 or more earns +35.  Lower half: three of a kind, four of a kind, full house, small straight, large straight, five of a kind, six of a kind, chance, joker; 180 or more earns +20.  A joker needs five of a kind."
                color: root.cFaint; font.pixelSize: 12; wrapMode: Text.Wrap
            }

            Text {
                visible: root.winding
                width: parent.width
                text: "All thirteen hands are written. Each one is being proven with proof of work; the game counts when the last proof lands."
                color: root.cWarn; font.pixelSize: 13; wrapMode: Text.Wrap
            }
        }

        // ── the scorecard
        Column {
            id: card
            x: parent.width - 372
            y: 2
            width: 366
            spacing: 2

            Row {
                width: parent.width
                height: 22
                Text { width: 196; text: "CATEGORY"; color: root.cFaint; font.pixelSize: 11; font.bold: true }
                Text { width: 80; text: "YOU"; color: root.cOk; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                Text { width: 80; text: "OPPONENT"; color: root.cWarn; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
            }

            Repeater {
                model: 15
                delegate: Rectangle {
                    id: row
                    required property int index
                    readonly property bool used: root.sd && root.sd.you && root.sd.you.cats ? root.sd.you.cats[row.index] >= 0 : false
                    readonly property bool open: !row.used
                    readonly property bool take: root.myScore && root.avail.length > row.index && root.avail[row.index].ok
                    readonly property int youVal: root.sd && root.sd.you && root.sd.you.cats ? root.sd.you.cats[row.index] : -1
                    readonly property int aiVal: root.sd && root.sd.ai && root.sd.ai.cats ? root.sd.ai.cats[row.index] : -1
                    width: card.width
                    height: 23
                    color: row.take ? "#22362b" : (row.index === 5 ? "#1b2027" : "transparent")
                    radius: 5
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        Text {
                            width: 188
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.catNames.length > row.index ? root.catNames[row.index] : ""
                            color: row.take ? root.cOk : row.used ? root.cSub : root.cText
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Text {
                            width: 80
                            anchors.verticalCenter: parent.verticalCenter
                            horizontalAlignment: Text.AlignRight
                            text: row.youVal >= 0 ? String(row.youVal) : (row.take ? ("+" + root.avail[row.index].pts) : "·")
                            color: row.take ? root.cOk : row.youVal >= 0 ? root.cText : root.cFaint
                            font.pixelSize: 12
                            font.bold: row.take
                        }
                        Text {
                            width: 80
                            anchors.verticalCenter: parent.verticalCenter
                            horizontalAlignment: Text.AlignRight
                            text: row.aiVal >= 0 ? String(row.aiVal) : "·"
                            color: row.aiVal >= 0 ? root.cSub : root.cFaint
                            font.pixelSize: 12
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: row.take
                        cursorShape: row.take ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.tap(9 + row.index)
                    }
                }
            }

            Rectangle { width: parent.width; height: 1; color: "#2a3038" }

            Row {
                width: parent.width
                height: 24
                Text {
                    width: 196
                    text: "Upper" + (root.sd && root.sd.you ? "  (" + root.sd.you.upper + "/84)" : "")
                    color: root.cSub; font.pixelSize: 12
                }
                Text { width: 80; text: root.sd && root.sd.you ? String(root.sd.you.upper) : "0"; color: root.cText; font.pixelSize: 12; horizontalAlignment: Text.AlignRight }
                Text { width: 80; text: root.sd && root.sd.ai ? String(root.sd.ai.upper) : "0"; color: root.cSub; font.pixelSize: 12; horizontalAlignment: Text.AlignRight }
            }
            Text {
                width: parent.width
                text: root.sd ? (root.sd.you.upperBonus > 0 ? "Upper bonus earned: +35" : (84 - root.sd.you.upper) + " more in the upper half for +35") : ""
                color: root.sd && root.sd.you.upperBonus > 0 ? root.cOk : root.cFaint
                font.pixelSize: 11
            }
            Row {
                width: parent.width
                height: 24
                Text {
                    width: 196
                    text: "Lower" + (root.sd && root.sd.you ? "  (" + root.sd.you.lower + "/180)" : "")
                    color: root.cSub; font.pixelSize: 12
                }
                Text { width: 80; text: root.sd && root.sd.you ? String(root.sd.you.lower) : "0"; color: root.cText; font.pixelSize: 12; horizontalAlignment: Text.AlignRight }
                Text { width: 80; text: root.sd && root.sd.ai ? String(root.sd.ai.lower) : "0"; color: root.cSub; font.pixelSize: 12; horizontalAlignment: Text.AlignRight }
            }
            Text {
                width: parent.width
                text: root.sd ? (root.sd.you.lowerBonus > 0 ? "Lower bonus earned: +20" : (180 - root.sd.you.lower) + " more in the lower half for +20") : ""
                color: root.sd && root.sd.you.lowerBonus > 0 ? root.cOk : root.cFaint
                font.pixelSize: 11
            }
            Rectangle { width: parent.width; height: 1; color: "#2a3038" }
            Row {
                width: parent.width
                height: 30
                Text { width: 196; text: "TOTAL"; color: root.cText; font.pixelSize: 15; font.bold: true }
                Text { width: 80; text: String(root.youTotal); color: root.cOk; font.pixelSize: 18; font.bold: true; horizontalAlignment: Text.AlignRight }
                Text { width: 80; text: String(root.aiTotal); color: root.cWarn; font.pixelSize: 18; font.bold: true; horizontalAlignment: Text.AlignRight }
            }
        }
    }

    // ── the side panel
    panel: [
        Text {
            text: root.sd ? ("Round " + root.sd.round + " of " + root.sd.rounds) : "Round -"
            color: root.cSub; font.pixelSize: 13
        },
        Text {
            text: root.sd ? (root.myScore ? "You: write the hand" : root.aiTurn ? "Opponent is playing" : (root.rollsLeft > 0 ? ("Rolls left: " + root.rollsLeft) : "Rolls done")) : ""
            color: root.cText; font.pixelSize: 14; font.bold: true
        },
        Text {
            visible: !!(root.sd && root.sd.pushUsed)
            text: "Push used this round: a zero hand scores -5."
            color: root.cWarn; font.pixelSize: 12; wrapMode: Text.Wrap; Layout.fillWidth: true
        },
        Item { height: 4 },
        Text { text: "Proof of work"; color: root.cSub; font.pixelSize: 13 },
        Rectangle {
            Layout.fillWidth: true; height: 12; radius: 6; color: "#2a332d"
            Rectangle {
                height: parent.height; radius: 6; color: root.cOk
                width: parent.width * Math.min(1, (root.fr && root.fr.proofs ? root.fr.proofs.found : 0) / 13)
            }
        },
        Text {
            text: (root.fr && root.fr.proofs ? root.fr.proofs.found : 0) + " / 13 hands proven" + (root.fr && root.fr.proofs && root.fr.proofs.queued ? "  (+" + root.fr.proofs.queued + " being proven)" : "")
            color: root.cText; font.pixelSize: 12
        },
        Item { height: 4 },
        Text {
            text: "Every hand you write is a chunk; a win holds all thirteen, each proven with proof of work. A win can claim an RLN membership for Logos Messaging, and can post a score to the leaderboard."
            color: root.cFaint; font.pixelSize: 12; wrapMode: Text.Wrap; Layout.fillWidth: true
        }
    ]
}
