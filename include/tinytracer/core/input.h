#pragma once

#include <GLFW/glfw3.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace tinytracer::core {

class InputManager {
public:
  static constexpr std::size_t kKeyCount =
      static_cast<std::size_t>(GLFW_KEY_LAST) + 1;
  static constexpr std::size_t kMouseButtonCount =
      static_cast<std::size_t>(GLFW_MOUSE_BUTTON_LAST) + 1;

  enum class State : std::uint8_t { Up, Down, Pressed, Released };

  explicit InputManager(GLFWwindow *window);
  ~InputManager();

  InputManager(const InputManager &) = delete;
  InputManager &operator=(const InputManager &) = delete;

  void beginFrame();

  [[nodiscard]] State keyState(int key) const noexcept;
  [[nodiscard]] State mouseButtonState(int button) const noexcept;

  [[nodiscard]] bool isKeyDown(int key) const noexcept;
  [[nodiscard]] bool isKeyPressed(int key) const noexcept;
  [[nodiscard]] bool isKeyReleased(int key) const noexcept;

  [[nodiscard]] bool isMouseButtonDown(int button) const noexcept;
  [[nodiscard]] bool isMouseButtonPressed(int button) const noexcept;
  [[nodiscard]] bool isMouseButtonReleased(int button) const noexcept;

  [[nodiscard]] bool isModifierDown(int modifier) const noexcept;

  [[nodiscard]] double mouseX() const noexcept { return mouseX_; }
  [[nodiscard]] double mouseY() const noexcept { return mouseY_; }
  [[nodiscard]] double scrollX() const noexcept { return scrollX_; }
  [[nodiscard]] double scrollY() const noexcept { return scrollY_; }

  void setEnabled(bool enabled);
  [[nodiscard]] bool isEnabled() const noexcept { return enabled_; };

private:
  static void keyCallback(GLFWwindow *window, int key, int code, int action,
                          int mods);
  static void mouseButtonCallback(GLFWwindow *window, int button, int action,
                                  int mods);
  static void cursorPositionCallback(GLFWwindow *window, double x, double y);
  static void scrollCallback(GLFWwindow *window, double xOffset,
                             double yOffset);

  void onKey(int key, int action);
  void onMouseButton(int button, int action);
  void onCursorPosition(double x, double y);
  void onScroll(double xOffset, double yOffset);

  GLFWwindow *window_ = nullptr;

  std::vector<State> keys_{kKeyCount, State::Up};
  std::vector<State> mouseButtons_{kMouseButtonCount, State::Up};

  double mouseX_ = 0.0;
  double mouseY_ = 0.0;
  double scrollX_ = 0.0;
  double scrollY_ = 0.0;

  bool enabled_ = true;
};

enum class InputDevice : std::uint8_t { Keyboard, MouseButton };
enum class InputTrigger : std::uint8_t { Press, Release, Hold };

struct InputBinding {
  InputDevice device = InputDevice::Keyboard;
  int code = GLFW_KEY_UNKNOWN;
  int modifiers =
      0; // GLFW_MOD_SHIFT | GLFW_MOD_CONTROL | GLFW_MOD_ALT | GLFW_MOD_SUPER
  InputTrigger trigger = InputTrigger::Press;
};

class InputContextManager {
public:
  void activate(const std::string &context, int priority = 0);
  void deactivate(const std::string &context);
  void clear();
  [[nodiscard]] bool isActive(const std::string &context) const;
  [[nodiscard]] int priorityOf(const std::string &context) const;

private:
  std::unordered_map<std::string, int> activeContexts_;
};

class BindingManager {
public:
  BindingManager(const InputManager &input,
                 const InputContextManager &contexts);
  void bind(const std::string &action, const std::string &context,
            const InputBinding &binding);
  void clearBindings(const std::string &action);

  // * Call after glfwPollEvents() *
  void update();
  [[nodiscard]] bool isTriggered(const std::string &action) const;
  [[nodiscard]] bool isDown(const std::string &action) const;

private:
  struct Action {
    std::string context;
    std::vector<InputBinding> bindings;
    bool triggered = false;
    bool down = false;
  };
  [[nodiscard]] bool modifiersMatch(int required) const noexcept;
  [[nodiscard]] bool bindingTriggered(const InputBinding &) const;
  [[nodiscard]] bool bindingDown(const InputBinding &) const;

  const InputManager &input_;
  const InputContextManager &contexts_;
  std::unordered_map<std::string, Action> actions_;
};

} // namespace tinytracer::core