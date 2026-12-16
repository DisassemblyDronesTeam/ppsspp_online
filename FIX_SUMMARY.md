# Infrastructure Network Fix Summary

## Problem
When opening network settings in XMB (XrossMediaBar) in PPSSPP, the error `WirelessSwitchOffError` appeared with the message "A connection error has occurred. The Wireless switch on the PSP system is off (network is disabled)."

## Root Cause
In `Core/Config.cpp` line 1445, the `EnableWlan` config setting had a default value of `false`:
```cpp
ConfigSetting("EnableWlan", SETTING(g_Config, bEnableWlan), false, CfgFlag::PER_GAME)
```

In `Core/Dialog/PSPNetconfDialog.cpp` line 90, this caused `showNoWlanNotice_ = !g_Config.bEnableWlan` to be `true`, which displayed the `WirelessSwitchOffError` message.

## Fix Applied
Changed the default value of `bEnableWlan` from `false` to `true` in `Core/Config.cpp`:

```cpp
ConfigSetting("EnableWlan", SETTING(g_Config, bEnableWlan), true, CfgFlag::PER_GAME)
```

## Effect
- When opening network settings in XMB, the `WirelessSwitchOffError` no longer appears
- The network configuration dialog now proceeds to show the connection screen
- The `sceNetApctlConnect` function can now proceed past the WLAN switch check
- Infrastructure network functionality can now be configured and used

## Files Modified
- `Core/Config.cpp` - Changed `bEnableWlan` default from `false` to `true` (line 1445)

## Additional Notes
The infrastructure internet functionality in PPSSPP is partially implemented - it uses the Adhoc server for infrastructure grouping via the `connectAdHocForGrouping` flag. After this fix, users can configure network settings in XMB and attempt connections. Full infrastructure support may require additional configuration (DNS settings, etc.) and game-specific compatibility.