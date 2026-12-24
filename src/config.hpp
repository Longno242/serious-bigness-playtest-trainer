#pragma once

namespace il2cpp_base::config {

inline constexpr const char* kName = "Serious Bigness Trainer";

// Virtual-key code that opens and closes the menu.
inline constexpr int kMenuKey = 0x2E; // VK_DELETE

inline constexpr const char* kLogFileName = "SeriousBignessTrainer.log";
inline constexpr const char* kConfigFileName = "SeriousBignessTrainer.cfg";
inline constexpr bool kShowConsole = true;

// Class the Player List looks for. "Namespace.Class" or just "Class". Can also be changed in the menu.
inline constexpr const char* kPlayerClass = "Kaiju.PlayerController";

inline constexpr const char* kGameAssemblyModule = "GameAssembly.dll";
inline constexpr const char* kUnityPlayerModule = "UnityPlayer.dll";
inline constexpr const char* kGameProcess = "kaiju.exe";

} // namespace il2cpp_base::config
