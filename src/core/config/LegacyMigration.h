#pragma once

namespace faxprogramm {

// The app was called "Faxwerk" before. On the first start under the new name
// this copies the old configuration file (Faxwerk/faxwerk.ini) and the old
// app data directory (contacts, journal) to their new places. Existing new
// files are never overwritten, and the old files stay where they are.
//
// Call after QCoreApplication::setApplicationName().
void migrateLegacyData();

// The keychain service and INI names the app used before the rename.
inline constexpr const char *kLegacyProductName = "Faxwerk";
inline constexpr const char *kLegacyIniName = "faxwerk";

} // namespace faxprogramm
