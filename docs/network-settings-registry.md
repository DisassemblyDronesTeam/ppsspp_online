# XMB network settings: registry imports

The 6.61 reproduction log (`network-debug.log`, 2026-12-16) shows
`sceUtilityCheckNetParam(1)` returning zero at 23:46:260, immediately followed by
an unresolved `sceReg_driver/DBA46704` call from `sceUtility_Driver`.
The module imports 13 registry functions; all were unresolved during loading.

The driver table now exposes those functions using the existing registry HLE
handlers. NID/name pairs are from JPCSP's `src/jpcsp/HLE/modules/sceReg.java`:
https://github.com/jpcsp/jpcsp/blob/master/src/jpcsp/HLE/modules/sceReg.java
Its paired 1.50/6.60 annotations identify the renamed exports. It labels
`9980519F` as `sceRegGetKeyInfo` (version 150); that NID is also imported by the
local 6.61 `sceUtility_Driver`. No older alias is inferred for that entry.

Registration is appended after existing HLE modules so their syscall indices
remain unchanged. Registry serialization is unchanged.

This addresses import resolution, not complete infrastructure support. Repeat
the XMB network-settings operation with the new binary and inspect registry
results, then verify DNS and an actual HTTP request. The same reproduction also
calls the unimplemented `sceHttpsEnableOption`; HTTPS remains unverified.
Existing registry HLE has limitations on writes and network-profile contents,
which firmware may reach after these imports resolve. No PSP hardware behavior
is claimed by this change.

The next reproduction reaches `sceUtilityCheckNetParam(1)` successfully at
56:35:012, then fails opening `/CONFIG/NETWORK/INFRASTRUCTURE/1` with
`SCE_REG_ERROR_CATEGORY_NOT_FOUND`. XMB displays `80110601`. The registry now
exposes profile 1 with the existing profile schema, the host connection's name
and SSID, and automatic address/DNS settings. Profile 0 remains the firmware
template. This fixes the missing category; connection setup and actual traffic
still require runtime validation. Existing utility parameters still contain
legacy static-IP/WEP defaults and need reconciliation before claiming complete
profile consistency.
