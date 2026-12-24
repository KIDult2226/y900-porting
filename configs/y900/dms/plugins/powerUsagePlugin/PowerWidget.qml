pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import Quickshell
import Quickshell.Io
import qs.Common
import qs.Services
import qs.Widgets
import qs.Modules.Plugins
import qs.Modules.DBar.Popouts
import qs.Modules.Settings.Widgets
import qs.DCommon.Widgets as CommonWidgets

PluginComponent {
    id: root

    property string magnitude: ""
    readonly property string powerUsage: {
        if (!magnitude || magnitude === "N/A" || magnitude === "0.00W") return magnitude;
        return BatteryService.isCharging ? "+" + magnitude : magnitude;
    }
    readonly property color batteryColor: BatteryService.colorFor("lowcharging", BatteryService.displayBatteryLevel, BatteryService.isCharging, Theme.surfaceText, BatteryService.isPluggedIn)
    property int refreshInterval: (pluginData.refreshInterval || 5) * 1000
    property string scriptPath: Qt.resolvedUrl("get-power-usage").toString().replace("file://", "")

    readonly property bool showProcesses: pluginData.selectedPopout === "processList"
    layerNamespacePlugin: "power-usage"
    pillClickAction: showProcesses ? openProcesses : null

    function openProcesses(x, y, width, section, screen) {
        if (PopoutService.processListPopoutLoader)
            PopoutService.processListPopoutLoader.active = true;
        Qt.callLater(() => PopoutService.toggleProcessList(x, y, width, section, screen));
    }

    // Authentication can outlive the popup; never let unloading the row kill it.
    BypassController {
        id: bypass
        active: root.interactionActive && root.surfaceLive && !root.showProcesses
    }

    popoutWidth: Math.min(Theme.iconButtonSize * 11, (root.parentScreen?.width ?? Screen.width) - Theme.spacingL * 2)
    popoutContent: Component {
        Column {
            id: panel
            property var closePopout: null
            spacing: BatteryPopoutMetrics.sectionGap

            BatteryPopoutContent {
                width: parent.width
                height: Math.min(implicitHeight, Math.max(0, Screen.height - Theme.barHeight - Theme.spacingXL * 2 - PopoutMetrics.contentPadding * 2 - panel.spacing - bypassRow.height))
                active: root.interactionActive
                contentPadding: 0
                origin: root.hostContext
                barId: root.barConfig?.id ?? ""
                onDismissRequested: panel.closePopout?.()
            }

            BypassTarget {
                id: bypassRow
                width: parent.width
                requestKey: bypass.requestKey
                onRequested: key => bypass.activate(key)

                sourceComponent: SettingsRow {
                    id: chargeButton
                    title: "旁路供电"
                    subtitle: bypass.detail
                    iconName: bypass.held ? "power" : "power_off"
                    iconColor: bypass.held ? Theme.primary : Theme.surfaceVariantText
                    clickable: bypass.action !== "" || bypass.retryable
                    Accessible.role: bypass.retryable ? Accessible.Button : Accessible.CheckBox
                    Accessible.checkable: !bypass.retryable
                    Accessible.checked: bypass.held
                    Accessible.onToggleAction: bypassRow.submit(chargeButton)
                    onClicked: bypassRow.submit(chargeButton)

                    CommonWidgets.DToggle {
                        anchors.verticalCenter: parent.verticalCenter
                        hideText: true
                        activeFocusOnTab: false
                        Accessible.ignored: true
                        checked: bypass.held
                        enabled: bypass.action !== ""
                        onToggled: bypassRow.submit(chargeButton)
                    }
                }
            }
        }
    }

    Process {
        id: powerProcess
        command: ["bash", root.scriptPath]
        running: false

        stdout: SplitParser {
            onRead: data => {
                root.magnitude = data.trim();
            }
        }
    }

    Timer {
        interval: root.refreshInterval
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            powerProcess.running = true;
        }
    }

    horizontalBarPill: Component {
        Row {
            spacing: Theme.spacingXS
            rightPadding: Theme.spacingS

            DankIcon {
                name: BatteryService.getBatteryIcon()
                size: Theme.fontSizeMedium
                color: root.batteryColor
                anchors.verticalCenter: parent.verticalCenter
            }

            StyledText {
                text: BatteryService.batteryAvailable ? `${BatteryService.displayBatteryLevelText}%` : ""
                font.pixelSize: Theme.fontSizeSmall
                font.weight: Font.Medium
                color: Theme.surfaceText
                anchors.verticalCenter: parent.verticalCenter
            }

            StyledText {
                text: root.powerUsage
                font.pixelSize: Theme.fontSizeSmall
                color: BatteryService.isCharging ? Theme.success : Theme.surfaceText
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    verticalBarPill: Component {
        Column {
            spacing: Theme.spacingXS

            DankIcon {
                name: BatteryService.getBatteryIcon()
                size: Theme.fontSizeMedium
                color: root.batteryColor
                anchors.horizontalCenter: parent.horizontalCenter
            }

            StyledText {
                text: BatteryService.batteryAvailable ? `${BatteryService.displayBatteryLevelText}%` : root.powerUsage
                font.pixelSize: Theme.fontSizeSmall
                font.weight: Font.Medium
                color: Theme.surfaceText
                anchors.horizontalCenter: parent.horizontalCenter
            }

            StyledText {
                text: root.powerUsage
                font.pixelSize: Theme.fontSizeSmall
                color: BatteryService.isCharging ? Theme.success : Theme.surfaceText
                anchors.horizontalCenter: parent.horizontalCenter
                visible: BatteryService.batteryAvailable
            }
        }
    }
}
