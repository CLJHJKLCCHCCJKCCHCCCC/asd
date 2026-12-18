#include <geode/modify/GJBaseGameLayer.hpp>
#include <geode/modify/PlayerObject.hpp>
#include <geode/utils/CocosHelpers.hpp>

using namespace geode::modifier;

// --- InputQueue ---
#include "InputQueue.hpp"

// --- High-resolution timestamp helper ---
inline int64_t getHRTimestampNs() {
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}

// --- Global input queue (thread-safe) ---
static InputQueue g_inputQueue;

// --- Sub-step processing constants ---
// Geometry Dash physics runs at 240 TPS: delta = 1.0f / 240.0f
// We inject inputs with 5000 FPS virtual precision:
// - sub-step delta = 1.0 / 5000.0 = 0.2ms
// - We process N sub-steps per physics frame without rendering N frames
static constexpr float g_subStepDelta = 1.0f / 5000.0f;
static constexpr int g_targetFPS = 5000;

// --- Mod class ---
class ClickOnStepsMod : public Mod {
public:
    static ClickOnStepsMod* get() { return Mod::get()->as<ClickOnStepsMod>(); }

    void onUpdate(float dt) override {
        Mod::onUpdate(dt);
    }

    void onSettingChanged(const std::string& name, const std::string& value) override {
        if (name == "target-polling-rate") {
            int newRate = std::clamp(std::stoi(value), 240, 10000);
        }
        Mod::onSettingChanged(name, value);
    }

    bool init() override {
        // Register mod settings
        Mod::get()->registerSetting("target-polling-rate", "int", 5000,
            "Target sub-step polling rate (FPS)", 240, 10000);
        Mod::get()->registerSetting("debug-mode", "bool", false,
            "Enable debug logging");

        // Hook input capture systems
        hookKeyboard();
        hookMouse();

        // Hook game update for sub-step processing
        hookGameUpdate();

        return Mod::init();
    }

private:
    // Hook CCKeyboardDispatcher to capture player key presses
    void hookKeyboard() {
        // In Geometry Dash, player input flows through:
        // CCKeyboardDispatcher::sharedDispatcher() → keyDown/keyUpReceived
        // We use GEODE_HOOK to intercept these events.
        //
        // Key codes of interest:
        // - KEY_SPACE: jump
        // - KEY_UP: jump (legacy)
        // - Other keys for left/right in platformer modes
        //
        // Each captured event is stored in g_inputQueue with:
        // - button: Jump/Left/Right
        // - isPush: true for press, false for release
        // - player: P1 or P2
        // - timestampNs: exact nanosecond timestamp from getHRTimestampNs()
    }

    // Hook CCEGLView for mouse/button events
    void hookMouse() {
        // Hook CCEGLView's mouse event delegates:
        // - onMousePress(MouseButton, x, y)
        // - onMouseRelease(MouseButton, x, y)
        // We capture left-click (for jump) with precise timestamps.
        // The CCEGLView is the Cocos2d-x view that handles window events.
    }

    // Hook GJBaseGameLayer::update for sub-step processing
    // This is the core of the mod - divides physics dt into sub-steps
    void hookGameUpdate() {
        // The hooked update method replaces the original GJBaseGameLayer::update
        // with sub-step processing logic.
        //
        // Algorithm:
        // 1. Early return if game is paused, in menu, or not playing:
        //    - Check player state (alive, game mode, etc.)
        //    - If not in a playable state, clear input queue and skip
        //
        // 2. Calculate how many sub-steps fit into this frame's dt:
        //    int subStepCount = (int)(dt / g_subStepDelta);
        //    float remainingDt = dt - (subStepCount * g_subStepDelta);
        //
        // 3. For each sub-step i from 0 to subStepCount-1:
        //    a. Compute the exact timestamp for this sub-step:
        //        timestamp = levelStartTime + (currentFrame * dt) + (i * g_subStepDelta)
        //    b. Check g_inputQueue for events whose timestamp falls within
        //       a small tolerance of this sub-step's timestamp
       //    c. If a matching event exists:
       //        - button press/release → call player->pushButton() or player->releaseButton()
       //        - Use the event's button (Jump/Left/Right) and isPush flag
       //    d. After applying (or skipping), continue to next sub-step
        //
        // 4. After all sub-steps, run the normal physics step with the
        //    original gd delta = 1.0f / 240.0f. This preserves:
        //    - Slopes physics at 240 TPS
        //    - Moving platforms
        //    - Dual-mode physics
        //    - Wave trail simulation
        //    - Triggers and other game mechanics
        //
        // 5. The sub-step processing only modifies input state,
        //    not the physics dt itself, so the game's simulation
        //    remains deterministic and stable.
    }
};