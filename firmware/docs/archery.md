[简体中文](archery.zh_CN.md)

# Archery training

This branch targets offline, three-button operation on both editions. The main component uses the official BSP and a portable source snapshot in main/shared. Changes to shared code originate in the parent ArcheryPassport workspace. The badge uses private NVS storage. Desktop files are never imported. No flashing is part of this build.

The BSP posts press and release events to a 16-entry queue. The application task detects 650 ms holds and swaps UP and DOWN when inverted. Dates remain unknown until the clock is set. The power menu controls dimming, blanking, deep sleep and low battery alerts. CW2017 provides SOC and voltage, not charging status. Preferences use NVS power1 v1. GPIO0 wakes the device with a 12-hour timer fallback. RTC memory retains navigation and the paused draft remains in NVS. Battery, sleep, wake, stack margins and endurance still need hardware tests.

The archery NVS namespace stores train1 in AP format version 1. Settings, optional draft and history use little-endian fields followed by a 32-bit FNV-1a checksum. The first applicable limit is enforced at 4096 bytes, 32 sessions including the draft or 600 arrows per session. Unknown or damaged snapshots block writes without erasing NVS. Delete older history manually when space runs out.
