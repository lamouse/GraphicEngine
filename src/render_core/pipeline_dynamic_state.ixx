export module render:pipeline_dynamic_state;
import :pipeline_state;
import common.utils;
import common.types;
import std;
export namespace render {
namespace PipelineState {
enum Flags : u8 {
    ColorBlend = 0,
    StencilTest = 1,
    DepthClamp = 2,
    DepthWrite = 3,
    DepthBias = 4,
    DepthTest = 5,
    DepthBoundsTest = 6,
    RasterizerDiscard = 7,
    PrimitiveRestart = 8,
    StencilTwoSide = 9,
};
}
struct DynamicPipelineState {
        std::bitset<common::enum_count_v<PipelineState::Flags>> m_pipelineStateFlags{};
        StencilProperties stencilFrontProperties{};
        StencilProperties stencilBackProperties{};
        ComparisonOp depthComparison{ComparisonOp::LessEqual};
        BlendColor blendColor;
        CullMode cullMode{CullMode::None};
        StencilOp frontStencilOp = DEFAULT_STENCIL_OP;
        StencilOp backStencilOp = DEFAULT_STENCIL_OP;

        ViewPort viewport;
        Scissors scissors;

        auto getState(PipelineState::Flags flag) const noexcept -> bool {
            return m_pipelineStateFlags[flag];
        }

        auto setState(PipelineState::Flags flag, const bool val) noexcept -> DynamicPipelineState& {
            m_pipelineStateFlags[flag] = val;
            return *this;
        }

        auto operator[](PipelineState::Flags flag) { return m_pipelineStateFlags[flag]; }

        auto operator[](PipelineState::Flags flag) const -> bool {
            return m_pipelineStateFlags[flag];
        }

        DynamicPipelineState();
        DynamicPipelineState(const std::initializer_list<PipelineState::Flags>& list);
};
}  // namespace render