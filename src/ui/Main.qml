pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    width: 1280
    height: 800
    minimumWidth: 980
    minimumHeight: 640
    visible: true
    title: qsTr("Postale — Già consegnato.")
    color: window.darkMode ? "#171915" : "#f4f0e7"

    property bool darkMode: true
    property color ink: window.darkMode ? "#f2ead9" : "#272820"
    property color mutedInk: window.darkMode ? "#aaa795" : "#6f7067"
    property color panel: window.darkMode ? "#20231d" : "#fffaf0"
    property color raisedPanel: window.darkMode ? "#292d25" : "#f8f1e3"
    property color divider: window.darkMode ? "#3b4036" : "#ddd5c6"
    property color accent: "#df6847"
    property color accentSoft: window.darkMode ? "#593428" : "#f7d6c8"

    // qmllint disable unqualified
    readonly property bool safeMode: postaleSafeMode
    readonly property bool scenicMode: postaleScenicMode
    readonly property string appVersion: postaleVersion
    readonly property bool logReady: postaleLogReady
    readonly property var accounts: accountModel
    readonly property bool animationsEnabled: postaleAnimationsEnabled
    readonly property int animationDuration: postaleAnimationDuration
    readonly property bool soundsEnabled: postaleSoundsEnabled
    readonly property var theater: postaleTheater
    // qmllint enable unqualified

    Behavior on color {
        ColorAnimation {
            duration: window.animationsEnabled
                ? window.animationDuration
                : 0
        }
    }

    ListModel {
        id: demoMessages

        ListElement {
            sender: "Squadra Postale"
            subject: "Benvenuto a bordo"
            preview: "Le fondamenta sono pronte. Da qui comincia il viaggio."
            time: "09:42"
            unread: true
            category: "Progetto"
        }
        ListElement {
            sender: "Marta"
            subject: "Le fotografie di Torino"
            preview: "Ho raccolto gli scatti in una cartella, dimmi quali preferisci."
            time: "Ieri"
            unread: true
            category: "Personale"
        }
        ListElement {
            sender: "Officina 27"
            subject: "Preventivo aggiornato"
            preview: "In allegato trovi la versione rivista del documento."
            time: "Lun"
            unread: false
            category: "Lavoro"
        }
        ListElement {
            sender: "Biblioteca Civica"
            subject: "Il tuo libro è disponibile"
            preview: "La prenotazione può essere ritirata entro sabato."
            time: "18 giu"
            unread: false
            category: "Notifiche"
        }
    }

    header: Rectangle {
        implicitHeight: 72
        color: window.panel

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22
            anchors.rightMargin: 18
            spacing: 14

            Rectangle {
                Layout.preferredWidth: 42
                Layout.preferredHeight: 48
                radius: 5
                color: window.accent
                border.color: "#f2b091"
                border.width: 2

                Text {
                    anchors.centerIn: parent
                    text: "P"
                    color: "#fff7e8"
                    font.pixelSize: 24
                    font.bold: true
                    font.family: "serif"
                }
            }

            ColumnLayout {
                spacing: -2

                Label {
                    text: "Postale"
                    color: window.ink
                    font.pixelSize: 24
                    font.bold: true
                    font.family: "serif"
                }
                Label {
                    text: window.safeMode
                        ? qsTr("Modalità sicura")
                        : qsTr("Già consegnato.")
                    color: window.safeMode ? "#f1ad72" : window.mutedInk
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            ToolButton {
                id: themeButton
                text: window.darkMode ? "☀" : "☾"
                font.pixelSize: 20
                onClicked: window.darkMode = !window.darkMode
                ToolTip.visible: themeButton.hovered
                ToolTip.text: window.darkMode ? qsTr("Tema chiaro") : qsTr("Tema scuro")
            }

            ToolButton {
                id: settingsButton
                text: "⚙"
                font.pixelSize: 20
                onClicked: settingsDialog.open()
                ToolTip.visible: settingsButton.hovered
                ToolTip.text: qsTr("Impostazioni")
            }
        }

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: window.divider
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            visible: window.safeMode
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 38 : 0
            color: window.darkMode ? "#4a3322" : "#ffead4"

            Label {
                anchors.centerIn: parent
                text: qsTr("Modalità sicura: animazioni, suoni e pacchetti esterni sono disattivati.")
                color: window.darkMode ? "#ffd5ac" : "#6b371e"
                font.pixelSize: 13
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 226
                Layout.fillHeight: true
                color: window.panel

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 6

                    Button {
                        id: composeButton
                        Layout.fillWidth: true
                        Layout.preferredHeight: 46
                        text: qsTr("＋  Nuovo messaggio")
                        font.bold: true
                        onClicked: composerDialog.open()

                        background: Rectangle {
                            radius: 8
                            color: composeButton.down ? "#bd4e32" : window.accent
                        }
                        contentItem: Label {
                            text: composeButton.text
                            color: "#fff9ef"
                            font: composeButton.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Item { Layout.preferredHeight: 10 }

                    Repeater {
                        model: [
                            ["▣", qsTr("In arrivo"), "2"],
                            ["☆", qsTr("Preferiti"), ""],
                            ["⌁", qsTr("Bozze"), "1"],
                            ["➤", qsTr("Inviata"), ""],
                            ["⌂", qsTr("Archivio"), ""],
                            ["⌫", qsTr("Cestino"), ""]
                        ]

                        delegate: Rectangle {
                            id: folderDelegate

                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 39
                            radius: 7
                            color: folderDelegate.index === 0
                                ? window.accentSoft
                                : "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 11
                                anchors.rightMargin: 10

                                Label {
                                    text: folderDelegate.modelData[0]
                                    color: folderDelegate.index === 0
                                        ? window.accent
                                        : window.mutedInk
                                    font.pixelSize: 16
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: folderDelegate.modelData[1]
                                    color: window.ink
                                    font.pixelSize: 14
                                    font.bold: folderDelegate.index === 0
                                }
                                Label {
                                    text: folderDelegate.modelData[2]
                                    visible: text !== ""
                                    color: window.accent
                                    font.bold: true
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Button {
                        id: accountCard

                        readonly property var firstAccount: window.accounts.count > 0
                            ? window.accounts.get(0)
                            : ({})

                        Layout.fillWidth: true
                        Layout.preferredHeight: 72
                        onClicked: accountDialog.open()

                        background: Rectangle {
                            radius: 8
                            color: accountCard.hovered
                                ? window.accentSoft
                                : window.raisedPanel
                        }

                        Column {
                            anchors.centerIn: parent
                            spacing: 4
                            Label {
                                text: window.accounts.count > 0
                                    ? accountCard.firstAccount.displayName
                                    : qsTr("Demo locale")
                                color: window.ink
                                font.bold: true
                            }
                            Label {
                                text: window.accounts.count > 0
                                    ? accountCard.firstAccount.emailAddress
                                    : qsTr("Aggiungi un account")
                                color: window.mutedInk
                                font.pixelSize: 11
                            }
                        }
                    }
                }

                Rectangle {
                    anchors.right: parent.right
                    height: parent.height
                    width: 1
                    color: window.divider
                }
            }

            Rectangle {
                Layout.preferredWidth: 390
                Layout.fillHeight: true
                color: window.raisedPanel

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 68
                        Layout.leftMargin: 20
                        Layout.rightMargin: 15

                        ColumnLayout {
                            spacing: 1
                            Label {
                                text: qsTr("In arrivo")
                                color: window.ink
                                font.pixelSize: 21
                                font.bold: true
                                font.family: "serif"
                            }
                            Label {
                                text: qsTr("4 messaggi · contenuto dimostrativo")
                                color: window.mutedInk
                                font.pixelSize: 11
                            }
                        }
                        Item { Layout.fillWidth: true }
                        ToolButton {
                            id: syncButton
                            text: "✉"
                            onClicked: window.theater.previewNewMailEffect()
                            ToolTip.visible: syncButton.hovered
                            ToolTip.text: qsTr("Anteprima locale: nuova posta")
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: window.divider
                    }

                    ListView {
                        id: messageList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: demoMessages
                        currentIndex: 0

                        delegate: ItemDelegate {
                            id: messageDelegate

                            required property int index
                            required property string sender
                            required property string subject
                            required property string preview
                            required property string time
                            required property bool unread

                            width: ListView.view.width
                            height: 104
                            onClicked: messageList.currentIndex = messageDelegate.index

                            background: Rectangle {
                                color: messageList.currentIndex === messageDelegate.index
                                    ? window.panel
                                    : (messageDelegate.hovered ? window.panel : "transparent")
                                Rectangle {
                                    visible: messageList.currentIndex
                                        === messageDelegate.index
                                    width: 3
                                    height: parent.height
                                    color: window.accent
                                }
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    anchors.right: parent.right
                                    width: parent.width - 20
                                    height: 1
                                    color: window.divider
                                }
                            }

                            contentItem: ColumnLayout {
                                spacing: 4
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.fillWidth: true
                                        text: messageDelegate.sender
                                        color: window.ink
                                        font.bold: messageDelegate.unread
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: messageDelegate.time
                                        color: messageDelegate.unread
                                            ? window.accent
                                            : window.mutedInk
                                        font.pixelSize: 11
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: messageDelegate.subject
                                    color: window.ink
                                    font.bold: messageDelegate.unread
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: messageDelegate.preview
                                    color: window.mutedInk
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }

                NewMailEnvelopeEffect {
                    id: newMailEnvelopeEffect
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: 72
                    anchors.rightMargin: 18
                    z: 20
                }

                Connections {
                    target: window.theater

                    function onEffectCommand(
                        effectId,
                        variant,
                        durationMs,
                        animationDurationMs,
                        soundEnabled) {
                        if (effectId === "new_mail_envelope") {
                            newMailEnvelopeEffect.play(
                                variant,
                                durationMs,
                                animationDurationMs)
                        }
                    }

                    function onStopEffects() {
                        newMailEnvelopeEffect.stop()
                    }
                }

                Rectangle {
                    anchors.right: parent.right
                    height: parent.height
                    width: 1
                    color: window.divider
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: window.panel

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 30
                    spacing: 16

                    RowLayout {
                        Layout.fillWidth: true

                        Rectangle {
                            Layout.preferredWidth: 42
                            Layout.preferredHeight: 42
                            radius: 21
                            color: window.accentSoft
                            Label {
                                anchors.centerIn: parent
                                text: "SP"
                                color: window.accent
                                font.bold: true
                            }
                        }
                        ColumnLayout {
                            spacing: 1
                            Label {
                                text: qsTr("Squadra Postale")
                                color: window.ink
                                font.bold: true
                            }
                            Label {
                                text: qsTr("demo@postale.local")
                                color: window.mutedInk
                                font.pixelSize: 11
                            }
                        }
                        Item { Layout.fillWidth: true }
                        ToolButton { text: "↩"; enabled: false }
                        ToolButton { text: "⋯"; enabled: false }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: window.divider
                    }

                    Label {
                        text: messageList.currentIndex >= 0
                            ? demoMessages.get(messageList.currentIndex).subject
                            : ""
                        color: window.ink
                        font.pixelSize: 28
                        font.bold: true
                        font.family: "serif"
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Questo è il primo telaio di Postale: una superficie espressiva costruita sopra fondamenta semplici e verificabili.")
                        color: window.ink
                        wrapMode: Text.WordWrap
                        font.pixelSize: 16
                        lineHeight: 1.35
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 132
                        radius: 10
                        color: window.raisedPanel
                        border.color: window.divider

                        Column {
                            anchors.centerIn: parent
                            width: parent.width - 48
                            spacing: 10
                            Label {
                                text: window.scenicMode
                                    ? qsTr("Motore serio, anima scenografica.")
                                    : qsTr("Modalità classica attiva.")
                                color: window.accent
                                font.pixelSize: 17
                                font.bold: true
                                font.family: "serif"
                            }
                            Label {
                                width: parent.width
                                text: qsTr("La posta reale arriverà nei prossimi moduli. Nessun dato remoto è caricato da questa schermata.")
                                color: window.mutedInk
                                wrapMode: Text.WordWrap
                                font.pixelSize: 13
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Label {
                        text: qsTr("Postale %1 · Privacy locale · Nessuna telemetria").arg(window.appVersion)
                        color: window.mutedInk
                        font.pixelSize: 11
                    }
                }
            }
        }
    }

    Dialog {
        id: accountDialog
        anchors.centerIn: parent
        width: Math.min(window.width - 80, 620)
        modal: true
        title: qsTr("Account")
        standardButtons: Dialog.Close

        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: window.accounts.count > 0 ? 72 : 0
                visible: window.accounts.count > 0
                radius: 8
                color: window.raisedPanel

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12

                    ColumnLayout {
                        Label {
                            text: window.accounts.count > 0
                                ? window.accounts.get(0).displayName
                                : ""
                            color: window.ink
                            font.bold: true
                        }
                        Label {
                            text: window.accounts.count > 0
                                ? window.accounts.get(0).emailAddress
                                : ""
                            color: window.mutedInk
                        }
                    }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: qsTr("Rimuovi")
                        onClicked: removeAccountDialog.open()
                    }
                }
            }

            Label {
                text: qsTr("Aggiungi account")
                color: window.ink
                font.bold: true
                font.pixelSize: 17
            }
            TextField {
                id: accountName
                Layout.fillWidth: true
                placeholderText: qsTr("Nome visualizzato")
            }
            TextField {
                id: accountEmail
                Layout.fillWidth: true
                placeholderText: qsTr("Indirizzo email")
                inputMethodHints: Qt.ImhEmailCharactersOnly
            }
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    id: imapHost
                    Layout.fillWidth: true
                    placeholderText: qsTr("Server IMAP")
                }
                SpinBox {
                    id: imapPort
                    from: 1
                    to: 65535
                    value: 993
                    editable: true
                }
                ComboBox {
                    id: imapSecurity
                    textRole: "text"
                    valueRole: "value"
                    model: [
                        { text: "TLS", value: "tls" },
                        { text: "STARTTLS", value: "starttls" },
                        { text: qsTr("Nessuna"), value: "none" }
                    ]
                }
            }
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    id: smtpHost
                    Layout.fillWidth: true
                    placeholderText: qsTr("Server SMTP")
                }
                SpinBox {
                    id: smtpPort
                    from: 1
                    to: 65535
                    value: 465
                    editable: true
                }
                ComboBox {
                    id: smtpSecurity
                    textRole: "text"
                    valueRole: "value"
                    model: [
                        { text: "TLS", value: "tls" },
                        { text: "STARTTLS", value: "starttls" },
                        { text: qsTr("Nessuna"), value: "none" }
                    ]
                }
            }
            ComboBox {
                id: authentication
                Layout.fillWidth: true
                textRole: "text"
                valueRole: "value"
                model: [
                    { text: qsTr("Password tramite keyring"), value: "password" },
                    { text: "OAuth 2", value: "oauth2" }
                ]
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("In questa fase non viene richiesta né salvata alcuna credenziale.")
                color: window.mutedInk
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: window.accounts.lastError !== ""
                text: window.accounts.lastError
                color: "#d16b58"
                wrapMode: Text.WordWrap
            }
            Button {
                Layout.alignment: Qt.AlignRight
                text: qsTr("Salva account")
                enabled: accountName.text !== ""
                    && accountEmail.text !== ""
                    && imapHost.text !== ""
                    && smtpHost.text !== ""
                onClicked: {
                    if (window.accounts.addAccount(
                            accountName.text,
                            accountEmail.text,
                            imapHost.text,
                            imapPort.value,
                            imapSecurity.currentValue,
                            smtpHost.text,
                            smtpPort.value,
                            smtpSecurity.currentValue,
                            authentication.currentValue)) {
                        accountName.clear()
                        accountEmail.clear()
                        imapHost.clear()
                        smtpHost.clear()
                        accountDialog.close()
                    }
                }
            }
        }
    }

    Dialog {
        id: removeAccountDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("Rimuovere l’account?")
        standardButtons: Dialog.Yes | Dialog.No

        Label {
            text: qsTr("La configurazione locale verrà rimossa. Nessuna email remota sarà modificata.")
            color: window.ink
        }

        onAccepted: {
            if (window.accounts.removeAccount(0))
                accountDialog.close()
        }
    }

    Dialog {
        id: composerDialog
        anchors.centerIn: parent
        width: Math.min(window.width - 80, 720)
        height: Math.min(window.height - 80, 590)
        modal: true
        title: qsTr("Nuovo messaggio")
        standardButtons: Dialog.Close

        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: qsTr("Il composer è una shell dimostrativa: l’invio non è ancora collegato.")
                color: window.mutedInk
                wrapMode: Text.WordWrap
            }
            TextField { Layout.fillWidth: true; placeholderText: qsTr("A") }
            TextField { Layout.fillWidth: true; placeholderText: qsTr("Oggetto") }
            TextArea {
                Layout.fillWidth: true
                Layout.fillHeight: true
                placeholderText: qsTr("Scrivi il tuo messaggio…")
                wrapMode: TextEdit.Wrap
            }
            Button {
                id: sendButton
                text: qsTr("Invia")
                enabled: false
                ToolTip.visible: sendButton.hovered
                ToolTip.text: qsTr("SMTP non ancora configurato")
            }
        }
    }

    Dialog {
        id: settingsDialog
        anchors.centerIn: parent
        width: 470
        modal: true
        title: qsTr("Impostazioni")
        standardButtons: Dialog.Close

        ColumnLayout {
            anchors.fill: parent
            Label {
                text: qsTr("Aspetto")
                font.bold: true
            }
            Switch {
                id: darkModeSwitch
                text: qsTr("Tema scuro")
                checked: window.darkMode
                onToggled: window.darkMode = darkModeSwitch.checked
            }
            Switch {
                text: qsTr("Esperienza scenografica")
                checked: window.scenicMode
                enabled: false
            }
            Label {
                Layout.fillWidth: true
                text: window.safeMode
                    ? qsTr("Disattivata dalla modalità sicura.")
                    : qsTr("Il cambio di modalità sarà persistente in una fase successiva.")
                color: window.mutedInk
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.topMargin: 12
                text: window.logReady
                    ? qsTr("Log locale attivo")
                    : qsTr("Impossibile inizializzare il log locale")
                color: window.logReady ? "#76a86f" : "#d16b58"
            }
        }
    }
}
