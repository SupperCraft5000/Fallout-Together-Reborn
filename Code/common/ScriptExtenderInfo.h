#pragma once

#include <array>
#include <cstdint>

// F4SE details shared by the client, the launcher and the server (after upstream dev-ft 67fc5a36).
// Fallout 4 only: the server and launcher do not define TP_FALLOUT4, so there is no per-game switch here.
namespace ScriptExtender
{
inline constexpr char kName[] = "F4SE";
inline constexpr wchar_t kDllPrefix[] = L"f4se";
inline constexpr wchar_t kPluginDirectory[] = L"Data\\F4SE\\Plugins";
inline constexpr char kEntrypoint[] = "StartF4SE";
// F4SE 0.7.9 for Fallout 4 1.11.240 uses FILEVERSION 0,0,7,9. Old-gen (1.10.163) has no minimum here,
// the core DLL is picked by its runtime-specific file name.
inline constexpr std::array<uint32_t, 4> kMinimumNextGenFileVersion{0, 0, 7, 9};
} // namespace ScriptExtender
