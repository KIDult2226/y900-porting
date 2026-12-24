import QtQuick

Timer {
    required property bool ready
    required property bool pluggedIn
    required property bool charging
    property bool armed: false
    signal startedCharging()

    // USB presence and battery current arrive separately. A charging pause,
    // full battery or brief renegotiation must not announce a new cable.
    interval: 600
    onReadyChanged: {
        if (!ready) armed = false;
        restart();
    }
    onPluggedInChanged: restart()
    onChargingChanged: restart()
    Component.onCompleted: restart()
    onTriggered: {
        if (!ready) return;
        if (!pluggedIn) {
            armed = true;
        } else if (armed && charging) {
            armed = false;
            startedCharging();
        }
    }
}
