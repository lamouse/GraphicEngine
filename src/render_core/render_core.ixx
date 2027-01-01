export module render:core;
import :render_base;
import core.frontend;
import std;
export namespace render {
auto createRender(core::frontend::BaseWindow* window) -> std::unique_ptr<RenderBase>;
}
