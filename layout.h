#include <imports.h>
#include <imguiconfig.h>
#include "ESP.h"
#include "particles.h"
#include <string>
#include <chrono>
#include "Toggle.h"


// --- [ PRESERVED VARIABLES ] ---
// Inhe mat hatana, ye aapki logic se connect hain
#ifndef OBFUSCATE
#define OBFUSCATE(str) str
#endif

#include <map>
#include <chrono>

// --- INITIALIZATIONS ---
static std::map<ImGuiID, float> s_anim_pos;
static bool g_isMenuVisible = false; // CHANGED: Start with menu hidden
static bool checked = false;
static bool init = true;

struct FourFingerState {
    int lastCount = 0;
    double lastFlipTime = 0.0;
};
static FourFingerState g_fourFingerState;

// --- GESTURE LOGIC ---
static inline int getTouchCount() {
    using Fn = int (*)();
    static Fn fn = nullptr;
    if (!fn) {
        fn = (Fn)Il2CppGetMethodOffset(OBFUSCATE("UnityEngine.dll"), OBFUSCATE("UnityEngine"), OBFUSCATE("Input"), OBFUSCATE("get_touchCount"), 0);
    }
    return fn ? fn() : 0;
}

static inline void UpdateFourFingerGesture() {
    const int touchCount = getTouchCount();
    if (touchCount >= 4 && g_fourFingerState.lastCount < 4) {
        double currentTime = ImGui::GetTime();
        if (currentTime - g_fourFingerState.lastFlipTime > 0.3) {
            g_isMenuVisible = !g_isMenuVisible;
            g_fourFingerState.lastFlipTime = currentTime;
        }
    }
    g_fourFingerState.lastCount = touchCount;
}

// ================= FLOATING OPEN MENU BUTTON =================
void FloatingMenuButton()
{
    ImGui::SetNextWindowPos(ImVec2(20, 80), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::Begin("##FLOAT_MENU", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings);

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.00f, 0.90f, 0.90f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.85f, 0.85f, 0.90f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.25f, 0.60f, 0.95f, 1.00f));

    if (ImGui::Button("OPEN MENU", ImVec2(150, 40)))
        g_isMenuVisible = !g_isMenuVisible;

    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    ImGui::End();
}


// --- CUSTOM COMPONENTS (SIZE OPTIMIZED) ---
bool MyCustomCheckbox(const char* label, bool* state) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    ImVec2 label_size = ImGui::CalcTextSize(label);
    
    // Compact size - toggle_height kam kar diya
    const float toggle_height = label_size.y * 1.0f; // Pehle: 1.3f
    const float toggle_width = toggle_height * 1.8f; // Pehle: 2.1f (aur compact)
    const float radius = toggle_height * 0.5f;

    // Bounding box - toggle_width kam hone se ab text aur toggle ke beech ka space bhi adjust ho gaya
    ImRect bb(window->DC.CursorPos, ImVec2(window->DC.CursorPos.x + ImGui::GetContentRegionAvail().x, window->DC.CursorPos.y + toggle_height));
    ImGui::ItemSize(bb, g.Style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    if (pressed) *state = !*state;

    float t_state = *state ? 1.0f : 0.0f;
    if (s_anim_pos.find(id) == s_anim_pos.end()) s_anim_pos[id] = t_state;
    s_anim_pos[id] = ImLerp(s_anim_pos[id], t_state, g.IO.DeltaTime * 10.0f);
    float current_pos = s_anim_pos[id];

    ImU32 frame_col = ImGui::ColorConvertFloat4ToU32(ImLerp(ImVec4(0.15f, 0.15f, 0.15f, 1.0f), ImVec4(0.00f, 0.90f, 0.90f, 1.0f), current_pos));
    
    // Text position - toggle chhota hai to padding adjust karo
    float text_padding = 5.0f; // Compact padding
    window->DrawList->AddText(ImVec2(bb.Min.x, bb.Min.y + (toggle_height - label_size.y) * 0.5f), IM_COL32(240, 240, 240, 255), label);
    
    ImVec2 t_min(bb.Max.x - toggle_width, bb.Min.y);
    ImVec2 t_max(bb.Max.x, bb.Min.y + toggle_height);
    window->DrawList->AddRectFilled(t_min, t_max, frame_col, radius);
    
    ImU32 knob_col = *state ? IM_COL32(255, 255, 255, 255) : IM_COL32(180, 180, 180, 255);
    window->DrawList->AddCircleFilled(ImVec2(t_min.x + radius + current_pos * (toggle_width - 2.0f * radius), t_min.y + radius), radius - 2.0f, knob_col);

    return pressed;
}

// --- PREMIUM COLOR THEME ---
void ApplyPremiumTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0f;
    style.FrameRounding = 6.0f;
    style.ChildRounding = 8.0f;
    style.ItemSpacing = ImVec2(10, 10);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.05f, 0.06f, 0.97f); 
    colors[ImGuiCol_Border]   = ImVec4(0.00f, 1.00f, 1.00f, 0.50f); 
    colors[ImGuiCol_ChildBg]  = ImVec4(0.08f, 0.08f, 0.10f, 0.40f);
    colors[ImGuiCol_Text]     = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_Button]   = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
}



// --- MAIN MENU ---
void menu() {
    UpdateFourFingerGesture();
    
    // Always show floating button even when menu is hidden
    FloatingMenuButton();
    
    if (!g_isMenuVisible) return;
    if (!checked) { checked = true; }

    ApplyPremiumTheme();

    ImGui::SetNextWindowSize(ImVec2(620, 480), ImGuiCond_Once);
    ImGui::Begin("RG MODS || V19 || SAFE", &g_isMenuVisible, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);

    // Sidebar (Button Size Reduced to 40px)
    ImGui::BeginChild("Sidebar", ImVec2(160, 0), true);
    static int MainTab = 0;
    const char* tabs[] = {"ESP & CHAMS", "AIM", "SPEED", "OTHER"};
    
    for (int i = 0; i < 4; i++) {
        bool selected = (MainTab == i);
        if (selected) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 1, 1, 1));
        
        // Height changed from 50 to 40
        if (ImGui::Selectable(tabs[i], selected, 0, ImVec2(0, 40))) { MainTab = i; }
        
        if (selected) ImGui::PopStyleColor();
        ImGui::Separator();
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Content Area
    ImGui::BeginChild("Content", ImVec2(0, 0), true);
    
    if (MainTab == 0) {
        ImGui::TextColored(ImVec4(0,1,1,1), "ESP & CHAMS");
        ImGui::Separator();
        MyCustomCheckbox("ENABLE FUNCTION", &EnableEsp);
        MyCustomCheckbox("ESP Box", &EspBox2);
        MyCustomCheckbox("ESP LINE", &EspLine0); // Logic will use top-center
        MyCustomCheckbox("ESP Health", &EspHealth);
		MyCustomCheckbox("Chams ", &chams);
        MyCustomCheckbox("Glow Mode", &glow);
        MyCustomCheckbox("Rainbow", &rainbow);
        ImGui::SliderFloat("Red", &r, 0, 255);
        ImGui::SliderFloat("Green", &g, 0, 255);
        ImGui::SliderFloat("Blue", &b, 0, 255);
    }
    else if (MainTab == 1) {
        ImGui::TextColored(ImVec4(0,1,1,1), "AIM SETTINGS");
        ImGui::Separator();
        MyCustomCheckbox("AIMBOT PRO", &AimbotPlus);
     //   MyCustomCheckbox("Visibility Check", &AimVisible);
        ImGui::SliderFloat("FOV", &Fov_Aim, 0, 800);
        ImGui::SliderFloat("Headshot %", &headshotPercentage, 0, 100, "%.0f%%");
    }
    else if (MainTab == 2) {
		UpdateSpeedhack();
        ImGui::TextColored(ImVec4(0,1,1,1), "SPEED TIMER");
        ImGui::Separator();
        MyCustomCheckbox("SPEED TIMER", &SpeedHack);
    }
    else if (MainTab == 3) {
        ImGui::TextColored(ImVec4(0,1,1,1), "SYSTEM STATUS");
        ImGui::Separator();
        if(ImGui::Button("RESET GUEST", ImVec2(-1, 35))) { ResetGuest = true; }
        ImGui::Text("Render Speed: %.1f FPS", ImGui::GetIO().Framerate);

    }

    ImGui::EndChild();
    ImGui::End();
}

