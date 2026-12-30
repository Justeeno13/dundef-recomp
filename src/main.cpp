// dundef - ReXGlue Recompiled Project
// Adds a Dungeon Defenders styled options menu. Press F1 in game. F10 opens the online Guide.

#include <array>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>

#include <rex/app/title_app.h>
#include <rex/kernel/title_runtime.h>
#include <rex/xam/achievement_manager.h>
#include <rex/hid/input_system.h>
#include <rex/input_keys.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>
#include <rex/xam/user_profile.h>

#include <rexglue_guide/guide.h>

#include "generated/default/dundef_init.h"

namespace {

constexpr const char* kMenuName = "dd_options";

// Set by the app before the menu is created.
rex::ISettingsRegistry* g_settings = nullptr;
rex::hid::IInputSystem* g_input = nullptr;
rex::xam::IAchievementManager* g_achievements = nullptr;

struct Bind {
  const char* action;
  const char* setting;
  const char* xbox;
};

constexpr std::array<Bind, 23> kBinds = {{
    {"Move Forward", "hid.keybind_lstick_up", "Left Stick Up"},
    {"Move Back", "hid.keybind_lstick_down", "Left Stick Down"},
    {"Move Left", "hid.keybind_lstick_left", "Left Stick Left"},
    {"Move Right", "hid.keybind_lstick_right", "Left Stick Right"},
    {"Jump / Confirm", "hid.keybind_a", "A"},
    {"Cancel / Call-Out", "hid.keybind_b", "B"},
    {"Activate / Store Equipment", "hid.keybind_x", "X"},
    {"Pickup Equipment", "hid.keybind_y", "Y"},
    {"Use Weapon / Confirm", "hid.keybind_right_trigger", "RT"},
    {"Alternate Weapon", "hid.keybind_left_trigger", "LT"},
    {"Action Wheel", "hid.keybind_right_shoulder", "RB"},
    {"Area Map", "hid.keybind_left_shoulder", "LB"},
    {"Show Inventory", "hid.keybind_back", "Back"},
    {"Pause Menu", "hid.keybind_start", "Start"},
    {"Cycle Camera Zoom", "hid.keybind_rstick_press", "Right Stick Press"},
    {"Ability Hotkey Up", "hid.keybind_dpad_up", "D-Pad Up"},
    {"Ability Hotkey Down", "hid.keybind_dpad_down", "D-Pad Down"},
    {"Ability Hotkey Left", "hid.keybind_dpad_left", "D-Pad Left"},
    {"Ability Hotkey Right", "hid.keybind_dpad_right", "D-Pad Right"},
    {"Camera Up", "hid.keybind_rstick_up", "Right Stick Up"},
    {"Camera Down", "hid.keybind_rstick_down", "Right Stick Down"},
    {"Camera Left", "hid.keybind_rstick_left", "Right Stick Left"},
    {"Camera Right", "hid.keybind_rstick_right", "Right Stick Right"},
}};

std::string Read(const char* name) {
  auto found = g_settings->Find(name);
  return found ? (*found)->GetText() : std::string();
}

void Write(const char* name, std::string_view value) {
  // A refused value leaves the old one in place, which the menu then shows.
  (void)g_settings->SetText(name, value);
}

rex::VirtualKey ToVirtualKey(ImGuiKey key) {
  using VK = rex::VirtualKey;
  auto offset = [](VK first, int n) {
    return static_cast<VK>(static_cast<int>(first) + n);
  };

  // Alphanumeric and function-key ranges.
  if (key >= ImGuiKey_A && key <= ImGuiKey_Z)
    return offset(VK::kA, key - ImGuiKey_A);
  if (key >= ImGuiKey_0 && key <= ImGuiKey_9)
    return offset(VK::k0, key - ImGuiKey_0);
  if (key >= ImGuiKey_F1 && key <= ImGuiKey_F12)
    return offset(VK::kF1, key - ImGuiKey_F1);
  if (key >= ImGuiKey_F13 && key <= ImGuiKey_F24)
    return offset(VK::kF13, key - ImGuiKey_F13);
  if (key >= ImGuiKey_Keypad0 && key <= ImGuiKey_Keypad9)
    return offset(VK::kNumpad0, key - ImGuiKey_Keypad0);

  switch (key) {
    // Main keyboard.
    case ImGuiKey_Space: return VK::kSpace;
    case ImGuiKey_Enter: return VK::kReturn;
    case ImGuiKey_Tab: return VK::kTab;
    case ImGuiKey_Backspace: return VK::kBack;
    case ImGuiKey_Escape: return VK::kEscape;
    case ImGuiKey_Delete: return VK::kDelete;
    case ImGuiKey_Insert: return VK::kInsert;
    case ImGuiKey_Home: return VK::kHome;
    case ImGuiKey_End: return VK::kEnd;
    case ImGuiKey_PageUp: return VK::kPrior;
    case ImGuiKey_PageDown: return VK::kNext;
    case ImGuiKey_LeftArrow: return VK::kLeft;
    case ImGuiKey_RightArrow: return VK::kRight;
    case ImGuiKey_UpArrow: return VK::kUp;
    case ImGuiKey_DownArrow: return VK::kDown;

    // Lock, system, and modifier keys.
    case ImGuiKey_CapsLock: return VK::kCapital;
    case ImGuiKey_ScrollLock: return VK::kScroll;
    case ImGuiKey_NumLock: return VK::kNumLock;
    case ImGuiKey_PrintScreen: return VK::kSnapshot;
    case ImGuiKey_Pause: return VK::kPause;
    case ImGuiKey_LeftShift: return VK::kLShift;
    case ImGuiKey_RightShift: return VK::kRShift;
    case ImGuiKey_LeftCtrl: return VK::kLControl;
    case ImGuiKey_RightCtrl: return VK::kRControl;
    case ImGuiKey_LeftAlt: return VK::kLMenu;
    case ImGuiKey_RightAlt: return VK::kRMenu;
    case ImGuiKey_LeftSuper: return VK::kLWin;
    case ImGuiKey_RightSuper: return VK::kRWin;
    case ImGuiKey_Menu: return VK::kApps;

    // Keypad operators and navigation.
    case ImGuiKey_KeypadEnter: return VK::kReturn;
    case ImGuiKey_KeypadDecimal: return VK::kDecimal;
    case ImGuiKey_KeypadDivide: return VK::kDivide;
    case ImGuiKey_KeypadMultiply: return VK::kMultiply;
    case ImGuiKey_KeypadSubtract: return VK::kSubtract;
    case ImGuiKey_KeypadAdd: return VK::kAdd;
    case ImGuiKey_KeypadEqual: return VK::kOemNecEqual;

    // Punctuation / OEM keys.
    case ImGuiKey_GraveAccent: return VK::kOem3;
    case ImGuiKey_Minus: return VK::kOemMinus;
    case ImGuiKey_Equal: return VK::kOemPlus;
    case ImGuiKey_LeftBracket: return VK::kOem4;
    case ImGuiKey_RightBracket: return VK::kOem6;
    case ImGuiKey_Backslash: return VK::kOem5;
    case ImGuiKey_Semicolon: return VK::kOem1;
    case ImGuiKey_Apostrophe: return VK::kOem7;
    case ImGuiKey_Comma: return VK::kOemComma;
    case ImGuiKey_Period: return VK::kOemPeriod;
    case ImGuiKey_Slash: return VK::kOem2;
    default: return VK::kNone;
  }
}

const ImVec4 kParchment(0.55f, 0.46f, 0.30f, 0.98f);
const ImVec4 kWood(0.27f, 0.18f, 0.10f, 1.0f);
const ImVec4 kWoodLight(0.40f, 0.28f, 0.15f, 1.0f);
const ImVec4 kRed(0.55f, 0.12f, 0.12f, 1.0f);
const ImVec4 kMetal(0.70f, 0.70f, 0.68f, 1.0f);
const ImVec4 kGreen(0.55f, 0.90f, 0.10f, 1.0f);
const ImVec4 kOrange(1.00f, 0.55f, 0.05f, 1.0f);
const ImVec4 kCream(1.00f, 0.96f, 0.70f, 1.0f);

class OptionsMenu : public rex::ui::DialogBase {
 public:
  explicit OptionsMenu(rex::ui::IUISystem& ui) : ui_(ui) {}

  bool WantsExclusiveInput() const override { return true; }

  void OnShow() override {
    capturing_ = nullptr;
    status_.clear();
  }

  bool Draw(ImGuiIO& io) override {
    const float font = io.DisplaySize.y / 36.0f;
    const ImVec2 size(io.DisplaySize.x * 0.78f, io.DisplaySize.y * 0.88f);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, kParchment);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0.18f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, kWood);
    ImGui::PushStyleColor(ImGuiCol_Border, kMetal);
    ImGui::PushStyleColor(ImGuiCol_Text, kCream);
    ImGui::PushStyleColor(ImGuiCol_Button, kWood);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kWoodLight);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kRed);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kWood);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, kWoodLight);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, kWoodLight);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, kOrange);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, kMetal);
    ImGui::PushStyleColor(ImGuiCol_Header, kRed);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kWoodLight);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(font, font));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(font * 0.5f, font * 0.25f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(font * 0.6f, font * 0.4f));

    ImGui::Begin("##dd_options", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::PushFont(nullptr, font * 2.2f);
    ImGui::TextColored(kGreen, "Options");
    ImGui::PopFont();

    ImGui::PushFont(nullptr, font);
    DrawTab("Display", 0, font);
    ImGui::SameLine();
    DrawTab("Mouse & Keyboard", 1, font);
    ImGui::SameLine();
    DrawTab("Key Binds", 2, font);
    ImGui::SameLine();
    DrawTab("Info", 4, font);
    ImGui::SameLine();
    DrawTab("Player Profile", 3, font);

    ImGui::BeginChild("##page", ImVec2(0, -font * 3.0f), ImGuiChildFlags_Borders);
    if (tab_ == 0) DrawDisplay(font);
    if (tab_ == 1) DrawMouse(font);
    if (tab_ == 2) DrawBinds(font);
    if (tab_ == 3) DrawProfile(font);
    if (tab_ == 4) DrawInfo(font);
    ImGui::EndChild();

    bool close = false;
    ImGui::PushStyleColor(ImGuiCol_Text, kOrange);
    if (ImGui::Button("Close", ImVec2(font * 7, 0))) close = true;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (ImGui::Button("Reset Tab", ImVec2(font * 7, 0))) ResetTab();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
    if (ImGui::Button("Save", ImVec2(font * 7, 0))) {
      status_ = rex::app::SaveSettings() ? "Saved" : "Could not save";
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::TextUnformatted(status_.c_str());

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleVar(7);
    ImGui::PopStyleColor(15);

    if (close) {
      capturing_ = nullptr;
      ui_.ShowOverlay(kMenuName, false);
    }
    return true;
  }

 private:
  void DrawTab(const char* label, int index, float font) {
    const bool selected = tab_ == index;
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? kOrange : kGreen);
    ImGui::PushStyleColor(ImGuiCol_Border, selected ? kRed : kMetal);
    if (ImGui::Button(label, ImVec2(ImGui::CalcTextSize(label).x + font * 1.6f, font * 1.8f))) {
      tab_ = index;
      capturing_ = nullptr;
    }
    ImGui::PopStyleColor(2);
  }

  static void Toggle(const char* label, const char* setting) {
    bool value = Read(setting) == "true";
    if (ImGui::Checkbox(label, &value)) Write(setting, value ? "true" : "false");
  }

  // One row of choices. The current one is highlighted.
  template <size_t N>
  static void Choice(const char* label, const char* const (&names)[N],
                     const double (&values)[N], const char* setting, const char* second,
                     float font) {
    const std::string text = Read(setting);
    const double current = text.empty() ? 0.0 : std::strtod(text.c_str(), nullptr);
    ImGui::PushID(setting);
    ImGui::TextUnformatted(label);
    ImGui::SameLine(font * 11);
    for (size_t i = 0; i < N; ++i) {
      if (i) ImGui::SameLine();
      const bool selected = current == values[i];
      ImGui::PushStyleColor(ImGuiCol_Button, selected ? kRed : kWood);
      if (ImGui::Button(names[i], ImVec2(font * 7, 0))) {
        const std::string value = std::to_string(static_cast<int>(values[i]));
        Write(setting, value);
        if (second) Write(second, value);
      }
      ImGui::PopStyleColor();
    }
    ImGui::PopID();
  }

  void DrawDisplay(float font) {
    Toggle("Fullscreen", "ui.fullscreen");
    Toggle("VSync", "gpu.vsync");

    static const char* const kScaleNames[] = {"720p", "1440p", "4K"};
    static const double kScales[] = {1, 2, 3};
    Choice("Resolution", kScaleNames, kScales, "gpu.resolution_scale_x",
           "gpu.resolution_scale_y", font);
    ImGui::TextDisabled("Resolution changes after you Save and restart the game.");

    static const char* const kLimitNames[] = {"None", "30", "60", "120"};
    static const double kLimits[] = {0, 30, 60, 120};
    Choice("Frame limit", kLimitNames, kLimits, "gpu.frame_limit", nullptr, font);

    static const char* const kRateNames[] = {"Standard", "High"};
    static const double kRates[] = {0, 120};
    Choice("Frame rate", kRateNames, kRates, "gpu.vblank_rate", nullptr, font);
    ImGui::TextDisabled("High is experimental. Go back to Standard if the game glitches.");
  }

  void DrawMouse(float font) {
    Toggle("Keyboard and mouse (player 1)", "hid.mnk_mode");
    Toggle("Mouse moves the camera", "hid.mnk_mouse");
    float speed = std::strtof(Read("hid.mnk_sensitivity").c_str(), nullptr);
    ImGui::SetNextItemWidth(font * 16);
    if (ImGui::SliderFloat("Mouse speed", &speed, 0.1f, 5.0f, "%.1f")) {
      Write("hid.mnk_sensitivity", std::to_string(speed));
    }
  }

    void DrawProfile(float font) {
    auto& profile = rex::xam::GetCurrentUserProfile();
    const std::string name = profile.GetName();

    ImGui::TextUnformatted("Current player name:");
    ImGui::SameLine(font * 13);
    ImGui::TextColored(kGreen, "%s", name.c_str());

    if (ImGui::Button("Change Player Name", ImVec2(font * 16, 0))) {
      rex::ui::PromptConfig config;
      config.title = "Change Player Name";
      config.body = "Enter your player name.";
      config.buttons = {"OK", "Cancel"};
      config.text_input = true;
      config.default_text = name;

      ui_.ShowPrompt(std::move(config), [](rex::ui::PromptResult result) {
        if (!result.canceled && result.button == 0 && !result.text.empty()) {
          rex::xam::GetCurrentUserProfile().SetName(std::move(result.text));
        }
      });
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("Achievements");

    if (g_achievements) {
      const auto achievements = g_achievements->ListAchievements();

      if (achievements.empty()) {
        ImGui::TextDisabled("No achievements available.");
      }

      for (const auto& achievement : achievements) {
        const bool unlocked = g_achievements->IsUnlocked(achievement.id);

        ImGui::PushID(static_cast<int>(achievement.id));
        ImGui::TextColored(
            unlocked ? kGreen : kOrange,
            "%s  -  %s",
            achievement.label.c_str(),
            unlocked ? "Unlocked" : "Locked");

        ImGui::TextWrapped("%s",
            (unlocked ? achievement.description
                      : achievement.unachieved_description).c_str());

        ImGui::TextDisabled("%u Gamerscore", achievement.gamerscore);
        ImGui::Separator();
        ImGui::PopID();
      }
    } else {
      ImGui::TextDisabled("Achievements are not loaded.");
    }
  }
void DrawBinds(float font) {
  if (Read("hid.mnk_mode") != "true") {
    ImGui::TextColored(kOrange, "Turn on keyboard and mouse to use these binds.");
  }
  ImGui::TextDisabled("Click Change, then press a key or button. Click Change again to cancel.");
  Capture();

  ImGui::TextDisabled("Action");
  ImGui::SameLine(font * 18);
  ImGui::TextDisabled("Keyboard");
  ImGui::SameLine(font * 35);
  ImGui::TextDisabled("Xbox");

  for (const Bind& bind : kBinds) {
    ImGui::PushID(bind.setting);

    ImGui::TextUnformatted(bind.action);

    ImGui::SameLine(font * 18);
    const std::string keys = Read(bind.setting);
    ImGui::TextColored(kGreen, "%s", keys.empty() ? "-" : keys.c_str());

    ImGui::SameLine(font * 26);
    const bool waiting = capturing_ == bind.setting;
    if (ImGui::Button(waiting ? "Press a key..." : "Change", ImVec2(font * 8, 0))) {
      capturing_ = waiting ? nullptr : bind.setting;
    }

    ImGui::SameLine(font * 35);
    ImGui::TextDisabled("%s", bind.xbox);

    ImGui::PopID();
  }
}

  void Capture() {
    if (!capturing_ || !g_input) return;
    static constexpr rex::VirtualKey kMouse[] = {
        rex::VirtualKey::kLButton, rex::VirtualKey::kRButton, rex::VirtualKey::kMButton,
        rex::VirtualKey::kXButton1, rex::VirtualKey::kXButton2};
    rex::VirtualKey pressed = rex::VirtualKey::kNone;
    for (int button = 0; button < 5; ++button) {
      if (ImGui::IsMouseClicked(button)) pressed = kMouse[button];
    }
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
      const ImGuiKey key = static_cast<ImGuiKey>(k);
      if (ImGui::IsKeyPressed(key, false) && ToVirtualKey(key) != rex::VirtualKey::kNone) {
        pressed = ToVirtualKey(key);
      }
    }
    if (pressed == rex::VirtualKey::kNone) return;
    // Preserve held modifiers when capturing a normal key. A modifier pressed
    // by itself is still captured as its own VirtualKey above.
    rex::KeyModifiers modifiers = rex::KeyModifiers::kNone;
    if (ImGui::GetIO().KeyShift) modifiers |= rex::KeyModifiers::kShift;
    if (ImGui::GetIO().KeyCtrl) modifiers |= rex::KeyModifiers::kCtrl;
    if (ImGui::GetIO().KeyAlt) modifiers |= rex::KeyModifiers::kAlt;

    const std::string text = g_input->FormatKeyChord({pressed, modifiers});
    if (!text.empty()) Write(capturing_, text);
    capturing_ = nullptr;
  }

  void DrawInfo(float font) {
    static const char* const kKeys[][2] = {
        {"F1", "Open and close this menu"},
        {"F2", "Main controller"},
        {"F3", "Controller 2"},
        {"F4", "Controller 3"},
        {"F5", "Controller 4"},
        {"F7", "Kick controllers 2-4"},
        {"F8", "Zoom to one screen, all controllers stay in"},
        {"F10", "Xbox replacement Guide"},
        {"", "No Guide profile? Change your name in profile tab"},
        {"", "and check out your achievements"},
    };
    for (const auto& key : kKeys) {
      ImGui::TextColored(kGreen, "%s", key[0]);
      ImGui::SameLine(font * 4);
      ImGui::TextUnformatted(key[1]);
    }
  }

  void ResetTab() {
    auto reset = [](const char* name) { (void)g_settings->Reset(name); };
    capturing_ = nullptr;
    if (tab_ == 0) {
      for (const char* name : {"ui.fullscreen", "gpu.vsync", "gpu.resolution_scale_x",
                               "gpu.resolution_scale_y", "gpu.frame_limit",
                               "gpu.vblank_rate"}) {
        reset(name);
      }
    } else if (tab_ == 1) {
      for (const char* name : {"hid.mnk_mode", "hid.mnk_mouse", "hid.mnk_sensitivity"}) {
        reset(name);
      }
    } else if (tab_ == 2) {
      for (const Bind& bind : kBinds) reset(bind.setting);
    }
  }

  rex::ui::IUISystem& ui_;
  int tab_ = 0;
  const char* capturing_ = nullptr;
  std::string status_;
};

std::unique_ptr<rex::ui::IDialog> CreateOptionsMenu(rex::ui::IUISystem& ui) {
  return std::make_unique<OptionsMenu>(ui);
}

// Present only while the online Guide is up, so the game ignores input meanwhile.
class GameInputHold : public rex::ui::DialogBase {
 public:
  bool WantsExclusiveInput() const override { return true; }
  bool Draw(ImGuiIO&) override { return true; }
};

// Adds and removes the hold as the Guide opens and closes.
class GuideWatcher : public rex::ui::DialogBase {
 public:
  explicit GuideWatcher(rex::ui::IUISystem& ui) : ui_(ui) {}

  bool Draw(ImGuiIO&) override {
    const bool open = rexglue_guide::IsOpen();
    if (open != held_) {
      held_ = open;
      if (open) {
        guard_ = ui_.AddDialog(hold_);
      } else {
        guard_ = {};
      }
    }
    return true;
  }

 private:
  rex::ui::IUISystem& ui_;
  GameInputHold hold_;
  bool held_ = false;
  decltype(std::declval<rex::ui::IUISystem&>().AddDialog(std::declval<rex::ui::IDialog&>())) guard_;
};

}  // namespace

class DundefApp : public rex::app::TitleApp {
 public:
  DundefApp() : TitleApp("dundef", GetRecompiledModule()) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    g_settings = &settings;
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    return rexglue_guide::Configure(settings);
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
   g_achievements = &title.GetAchievementManager();
   return TitleApp::OnTitleLaunch(title);
  }

  rex::Result<void> OnInit() override {
    g_input = &GetInput();
    static const rex::ui::OverlayConfig kOverlays[] = {
        {kMenuName, {rex::VirtualKey::kF1}, &CreateOptionsMenu},
    };
    if (auto base = TitleApp::OnInit(); !base) {
      return base;
    }
    rexglue_guide::ConfigureFonts(&GetUI().GetFonts());
    if (auto added = GetUI().AddOverlays(kOverlays); !added) {
      return added;
    }

    // Installed last so it draws on top of the options menu.
    rexglue_guide::Config guide;
    guide.title_name = "Dungeon Defenders";
    guide.build = "v1.0.8";
    guide.on_quit = [] { rex::app::RequestShutdown(0); };
    rexglue_guide::Install(GetUI(), std::move(guide));

    watcher_ = std::make_unique<GuideWatcher>(GetUI());
    watcher_guard_ = GetUI().AddDialog(*watcher_);
    return rex::Ok();
  }

  void OnTitleExit(rex::kernel::TitleExitReason reason) override {
    using Reason = rex::kernel::TitleExitReason;
    if (reason == Reason::kNormalExit || reason == Reason::kHardExit) {
      rex::app::RequestShutdown(0);
    } else {
      TitleApp::OnTitleExit(reason);
    }
  }

  void OnShutdown() override {
    watcher_guard_ = {};
    watcher_.reset();
    rexglue_guide::Shutdown();
    TitleApp::OnShutdown();
  }

 private:
  std::unique_ptr<GuideWatcher> watcher_;
  decltype(std::declval<rex::ui::IUISystem&>().AddDialog(std::declval<rex::ui::IDialog&>())) watcher_guard_;
};

REX_TITLE_APP(DundefApp)
