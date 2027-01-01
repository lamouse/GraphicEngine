module;
#include <cassert>
module render;
namespace render {
RenderBase::RenderBase(core::frontend::BaseWindow* window) : m_window(window) {
    assert(m_window != nullptr);
    m_shader_notify = std::make_unique<ShaderNotify>();
    RefreshBaseSettings();
}

void RenderBase::RefreshBaseSettings() { UpdateCurrentFramebufferLayout(); }

void RenderBase::UpdateCurrentFramebufferLayout() {
    auto layout = m_window->getFramebufferLayout();
    m_window->UpdateCurrentFramebufferLayout(layout.width, layout.height);
}

}  // namespace render
