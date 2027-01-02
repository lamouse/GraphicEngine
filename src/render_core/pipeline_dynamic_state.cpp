module;
module render;
import :pipeline_dynamic_state;
namespace render {
    DynamicPipelineState::DynamicPipelineState() {
    constexpr auto invalidation_flags = std::meta::reflect_constant_array(
        common::enum_to_array<PipelineState::Flags>());
    template for (constexpr auto flag : [:invalidation_flags:]) {
        m_pipelineStateFlags[flag] = false;
    }
}

DynamicPipelineState::DynamicPipelineState(
    const std::initializer_list<PipelineState::Flags>& list) {
    for (const auto& p : list) {
        (*this)[p] = true;
    }
}
}