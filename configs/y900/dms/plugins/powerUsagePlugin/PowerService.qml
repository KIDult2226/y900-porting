import QtQuick
import qs.Common
import qs.Modules.Plugins
import qs.Services

// One listener per session, even if the same widget is on several bars.
PluginComponent {
    ChargePulse {
        ready: BatteryService.batteryAvailable && !BatteryService.suppressSound
        pluggedIn: BatteryService.isPluggedIn
        charging: BatteryService.isCharging
        onStartedCharging: {
            if (!SettingsData.dankIslandEnabled)
                ToastService.showInfo("开始充电  ·  " + BatteryService.displayBatteryLevelText + "%", "", "", "material:battery_charging_full");
        }
    }
}
