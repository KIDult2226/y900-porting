import QtQuick

// Both the row and its switch own native button grabs. Retire those grabs
// together when the allowed operation changes, even for ready(A) → ready(B).
Loader {
    readonly property Item row: item as Item
    required property string requestKey
    signal requested(string key)

    onRequestKeyChanged: {
        if (!row)
            return;
        const focused = row.activeFocus;
        active = false;
        active = true;
        if (focused && row && requestKey)
            row.forceActiveFocus(Qt.OtherFocusReason);
    }

    function submit(origin: Item) {
        if (origin === row && requestKey)
            requested(requestKey);
    }
}
