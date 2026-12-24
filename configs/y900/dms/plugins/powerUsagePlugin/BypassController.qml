pragma ComponentBehavior: Bound

import QtQuick
import Quickshell
import Quickshell.Io
import qs.Services

Scope {
    id: root

    required property bool active
    property var sample: null
    property bool confirmationExpired: false
    readonly property string mode: sample?.state ?? "offline"
    readonly property bool held: mode === "held"
    readonly property bool tracking: mode === "held" || mode === "releasing" || mode === "starting" || mode === "changing"
    readonly property bool retryable: active && !control.running && !watchdog.running && mode === "offline"
    readonly property string detail: {
        if (confirmationExpired)
            return retryable ? "确认超时，点按重新读取状态" : "确认超时，正在核对充电状态…";
        if (control.running)
            return control.command[3] === "off" ? "正在恢复自动充电…" : "正在确认充电器和固件应答…";
        if (!sample)
            return watchdog.running ? "正在读取供电状态…" : "未连接到充电服务，点按重试";
        return sample.reason;
    }
    readonly property string action: {
        if (!active || control.running)
            return "";
        if (mode === "ready" && sample?.action === "on" && sample.attachment)
            return "on";
        return sample?.action === "off" && (mode === "held" || mode === "releasing") ? "off" : "";
    }

    readonly property string requestKey: action === "on" ? (sample?.attachment ?? "") : (retryable ? "retry" : action)

    function activate(key) {
        if (!key || key !== requestKey)
            return;
        if (retryable) {
            refresh();
        } else if (action) {
            const command = ["/usr/bin/pkexec", "--disable-internal-agent", "/usr/local/libexec/y900-bypass-bar", action];
            if (action === "on") {
                activationLimit.start();
                command.push(key, String(Date.now()));
            }
            control.command = command;
            control.running = true;
        }
    }

    function refresh() {
        if (!active || watchdog.running)
            return;
        watchdog.start();
        channel.connected = true;
    }

    function finish(reply) {
        watchdog.stop();
        if (reply && !control.running && reply.state !== "starting" && reply.state !== "changing") {
            activationLimit.stop();
            confirmationExpired = false;
        }
        sample = reply;
        channel.connected = false;
    }

    function invalidate() {
        finish(null);
        refresh();
    }

    onActiveChanged: {
        if (active) {
            refresh();
        } else {
            activationLimit.stop();
            confirmationExpired = false;
            edgeDelay.stop();
            finish(null);
        }
    }

    // Merge UPower and Dux changes from the same cable insertion.
    Connections {
        target: BatteryService
        enabled: root.active
        function onIsPluggedInChanged() {
            root.invalidate();
            edgeDelay.restart();
        }
        function onIsChargingChanged() { edgeDelay.restart(); }
        function onBatteryAvailableChanged() { edgeDelay.restart(); }
    }
    Connections {
        target: DMSService
        enabled: root.active
        function onIsConnectedChanged() { edgeDelay.restart(); }
    }
    Timer {
        id: edgeDelay
        interval: 750
        onTriggered: watchdog.running ? restart() : root.refresh()
    }
    // A full battery can stay plugged in throughout a supply reset. Discard
    // the countdown on service exit; only the next snapshot can enable a tap.
    Process {
        running: root.active
        command: ["/usr/bin/inotifywait", "-mq", "-e", "delete", "--format", "%e",
                  "--include", "/invocation:y900-charge-hold@(connected|[0-9]+)-[1-9][0-9]*-[0-9a-f]{32}-[1-9][0-9]{0,14}\\.service$",
                  "/run/systemd/units"]
        stdout: SplitParser {
            onRead: {
                if (root.active && !control.running && (root.tracking || watchdog.running))
                    root.invalidate();
            }
        }
    }
    Socket {
        id: channel
        path: "/run/y900-bypass-bar.sock"
        parser: SplitParser {
            onRead: line => {
                if (!watchdog.running)
                    return;
                try {
                    root.finish(JSON.parse(line));
                } catch (e) {
                    root.finish(null);
                }
            }
        }
        onError: if (watchdog.running) root.finish(null)
    }
    // Foreground budget includes authorization and the final status read.
    // An overdue reply is neither success nor proof that charging resumed.
    Timer {
        id: activationLimit
        interval: 2900
        // A delayed read may still confirm a real hold; don't discard it.
        onTriggered: root.confirmationExpired = true
    }
    Timer {
        id: watchdog
        interval: 8000
        onTriggered: root.finish(null)
    }
    Timer {
        running: root.active && !control.running && (root.tracking || root.mode === "ready" || root.mode === "blocked" || root.mode === "unplugged")
        interval: root.tracking ? 2000 : 5000
        repeat: true
        onTriggered: root.refresh()
    }
    Process {
        id: control
        onExited: exitCode => {
            root.invalidate();
            if (exitCode === 126 || exitCode === 127)
                ToastService.showInfo("旁路供电", "授权已取消或不可用");
            else if (exitCode === 65)
                ToastService.showInfo("旁路供电", "供电条件或服务状态已变，操作已取消");
            else if (exitCode !== 0)
                ToastService.showInfo("旁路供电", "服务未确认操作，请检查充电状态");
        }
    }
}
