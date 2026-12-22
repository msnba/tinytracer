#include "tinytracer/core/input.h"

namespace tinytracer::core {

InputManager::InputManager(GLFWwindow *window) : window_(window) {
  if (!window_)
    return;

  glfwSetWindowUserPointer(window_, this);

  glfwSetKeyCallback(window_, &InputManager::keyCallback);
  glfwSetMouseButtonCallback(window_, &InputManager::mouseButtonCallback);
  glfwSetCursorPosCallback(window_, &InputManager::cursorPositionCallback);
  glfwSetScrollCallback(window_, &InputManager::scrollCallback);

  glfwGetCursorPos(window_, &mouseX_, &mouseY_);
}

InputManager::~InputManager() {
  if (window_ && glfwGetWindowUserPointer(window_) == this) {
    glfwSetKeyCallback(window_, nullptr);
    glfwSetMouseButtonCallback(window_, nullptr);
    glfwSetCursorPosCallback(window_, nullptr);
    glfwSetScrollCallback(window_, nullptr);
    glfwSetWindowUserPointer(window_, nullptr);
  }
}

void InputManager::beginFrame() {
  for (auto &s : keys_) {
    if (s == State::Pressed)
      s = State::Down;
    else if (s == State::Released)
      s = State::Up;
  }
  for (auto &s : mouseButtons_) {
    if (s == State::Pressed)
      s = State::Down;
    else if (s == State::Released)
      s = State::Up;
  }
  scrollX_ = scrollY_ = 0.0;
}

InputManager::State InputManager::keyState(int key) const noexcept {
  return key >= 0 && static_cast<std::size_t>(key) < keys_.size()
             ? keys_[static_cast<std::size_t>(key)]
             : State::Up;
}
InputManager::State InputManager::mouseButtonState(int b) const noexcept {
  return b >= 0 && static_cast<std::size_t>(b) < mouseButtons_.size()
             ? mouseButtons_[static_cast<std::size_t>(b)]
             : State::Up;
}

bool InputManager::isKeyDown(int k) const noexcept {
  auto s = keyState(k);
  return s == State::Down || s == State::Pressed;
}
bool InputManager::isKeyPressed(int k) const noexcept {
  return keyState(k) == State::Pressed;
}
bool InputManager::isKeyReleased(int k) const noexcept {
  return keyState(k) == State::Released;
}

bool InputManager::isMouseButtonDown(int b) const noexcept {
  auto s = mouseButtonState(b);
  return s == State::Down || s == State::Pressed;
}
bool InputManager::isMouseButtonPressed(int b) const noexcept {
  return mouseButtonState(b) == State::Pressed;
}
bool InputManager::isMouseButtonReleased(int b) const noexcept {
  return mouseButtonState(b) == State::Released;
}

bool InputManager::isModifierDown(int m) const noexcept {
  if ((m & GLFW_MOD_SHIFT) &&
      !(isKeyDown(GLFW_KEY_LEFT_SHIFT) || isKeyDown(GLFW_KEY_RIGHT_SHIFT)))
    return false;
  if ((m & GLFW_MOD_CONTROL) &&
      !(isKeyDown(GLFW_KEY_LEFT_CONTROL) || isKeyDown(GLFW_KEY_RIGHT_CONTROL)))
    return false;
  if ((m & GLFW_MOD_ALT) &&
      !(isKeyDown(GLFW_KEY_LEFT_ALT) || isKeyDown(GLFW_KEY_RIGHT_ALT)))
    return false;
  if ((m & GLFW_MOD_SUPER) &&
      !(isKeyDown(GLFW_KEY_LEFT_SUPER) || isKeyDown(GLFW_KEY_RIGHT_SUPER)))
    return false;
  return true;
}

void InputManager::setEnabled(bool e) {
  enabled_ = e;
  if (!e) {
    std::fill(keys_.begin(), keys_.end(), State::Up);
    std::fill(mouseButtons_.begin(), mouseButtons_.end(), State::Up);
    scrollX_ = scrollY_ = 0.0;
  }
}

void InputManager::keyCallback(GLFWwindow *w, int k, int, int a, int) {
  auto *self = static_cast<InputManager *>(glfwGetWindowUserPointer(w));
  if (self)
    self->onKey(k, a);
}
void InputManager::mouseButtonCallback(GLFWwindow *w, int b, int a, int) {
  auto *self = static_cast<InputManager *>(glfwGetWindowUserPointer(w));
  if (self)
    self->onMouseButton(b, a);
}
void InputManager::cursorPositionCallback(GLFWwindow *w, double x, double y) {
  auto *self = static_cast<InputManager *>(glfwGetWindowUserPointer(w));
  if (self)
    self->onCursorPosition(x, y);
}
void InputManager::scrollCallback(GLFWwindow *w, double x, double y) {
  auto *self = static_cast<InputManager *>(glfwGetWindowUserPointer(w));
  if (self)
    self->onScroll(x, y);
}

void InputManager::onKey(int k, int a) {
  if (!enabled_ || k < 0 || static_cast<std::size_t>(k) >= keys_.size())
    return;
  auto &s = keys_[static_cast<std::size_t>(k)];
  if (a == GLFW_PRESS && (s == State::Up || s == State::Released))
    s = State::Pressed;
  else if (a == GLFW_RELEASE && (s == State::Down || s == State::Pressed))
    s = State::Released;
}
void InputManager::onMouseButton(int b, int a) {
  if (!enabled_ || b < 0 || static_cast<std::size_t>(b) >= mouseButtons_.size())
    return;
  auto &s = mouseButtons_[static_cast<std::size_t>(b)];
  if (a == GLFW_PRESS && (s == State::Up || s == State::Released))
    s = State::Pressed;
  else if (a == GLFW_RELEASE && (s == State::Down || s == State::Pressed))
    s = State::Released;
}
void InputManager::onCursorPosition(double x, double y) {
  if (enabled_) {
    mouseX_ = x;
    mouseY_ = y;
  }
}
void InputManager::onScroll(double x, double y) {
  if (enabled_) {
    scrollX_ += x;
    scrollY_ += y;
  }
}

void InputContextManager::activate(const std::string &c, int p) {
  if (!c.empty())
    activeContexts_[c] = p;
}
void InputContextManager::deactivate(const std::string &c) {
  activeContexts_.erase(c);
}
void InputContextManager::clear() { activeContexts_.clear(); }
bool InputContextManager::isActive(const std::string &c) const {
  return activeContexts_.find(c) != activeContexts_.end();
}
int InputContextManager::priorityOf(const std::string &c) const {
  auto it = activeContexts_.find(c);
  return it == activeContexts_.end() ? -1 : it->second;
}

BindingManager::BindingManager(const InputManager &i,
                               const InputContextManager &c)
    : input_(i), contexts_(c) {}
void BindingManager::bind(const std::string &name, const std::string &context,
                          const InputBinding &binding) {
  if (name.empty() || context.empty())
    return;
  auto &a = actions_[name];
  a.context = context;
  a.bindings.push_back(binding);
}
void BindingManager::clearBindings(const std::string &name) {
  actions_.erase(name);
}

void BindingManager::update() {
  for (auto &[name, a] : actions_) {
    (void)name;
    a.triggered = a.down = false;
    if (!contexts_.isActive(a.context))
      continue;
    for (const auto &b : a.bindings) {
      a.triggered = a.triggered || bindingTriggered(b);
      a.down = a.down || bindingDown(b);
    }
  }
}
bool BindingManager::isTriggered(const std::string &name) const {
  auto it = actions_.find(name);
  return it != actions_.end() && it->second.triggered;
}
bool BindingManager::isDown(const std::string &name) const {
  auto it = actions_.find(name);
  return it != actions_.end() && it->second.down;
}

bool BindingManager::modifiersMatch(int required) const noexcept {
  return input_.isModifierDown(required);
}
bool BindingManager::bindingTriggered(const InputBinding &b) const {
  if (!modifiersMatch(b.modifiers))
    return false;
  if (b.device == InputDevice::Keyboard) {
    if (b.trigger == InputTrigger::Press)
      return input_.isKeyPressed(b.code);
    if (b.trigger == InputTrigger::Release)
      return input_.isKeyReleased(b.code);
    return input_.isKeyDown(b.code);
  }
  if (b.trigger == InputTrigger::Press)
    return input_.isMouseButtonPressed(b.code);
  if (b.trigger == InputTrigger::Release)
    return input_.isMouseButtonReleased(b.code);
  return input_.isMouseButtonDown(b.code);
}
bool BindingManager::bindingDown(const InputBinding &b) const {
  if (!modifiersMatch(b.modifiers))
    return false;
  return b.device == InputDevice::Keyboard ? input_.isKeyDown(b.code)
                                           : input_.isMouseButtonDown(b.code);
}

} // namespace tinytracer::core
