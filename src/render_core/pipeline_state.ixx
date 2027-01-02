/**
 * @brief pipeline动态设置
 *
 */
export module render:pipeline_state;
import common.types;
export namespace render {

enum class ComparisonOp : u32 {
    Never = 1,
    Less = 2,
    Equal = 3,
    LessEqual = 4,
    Greater = 5,
    NotEqual = 6,
    GreaterEqual = 7,
    Always = 8,
};
struct StencilOp {
        enum class Op : u32 {
            Keep = 0,
            Zero = 1,
            Replace = 2,
            IncrementAndClamp = 3,
            DecrementAndClamp = 4,
            Invert = 5,
            IncrementAndWrap = 6,
            DecrementAndWrap = 7,
        };

        Op fail;
        Op pass;
        Op depthFail;
        ComparisonOp compare;
        auto operator<=>(const StencilOp& rhs) const noexcept = default;
};
enum class CullMode : u32 {
    None = 0,
    Front = 1,
    Back = 2,
    FrontAndBack = 3,
};

struct BlendColor {
        float r{};
        float g{};
        float b{};
        float a{};
        auto operator<=>(const BlendColor& rhs) const noexcept = default;
};

struct StencilProperties {
        u32 ref = 0;
        u32 write_mask = 255;
        u32 compare_mask = 255;
        auto operator<=>(const StencilProperties& rhs) const noexcept = default;
};

struct ViewPort {
        f32 x{};
        f32 y{};
        f32 width{};
        f32 height{};
        f32 minDepth{};
        f32 maxDepth{1};

        auto operator<=>(const ViewPort& rhs) const noexcept = default;
};
struct Scissors {
        u32 x = 0;
        u32 y = 0;
        u32 width = 0;
        u32 height = 0;
        auto operator<=>(const Scissors& rhs) const noexcept = default;
};

constexpr auto DEFAULT_STENCIL_OP = StencilOp{.fail = StencilOp::Op::Keep,
                                              .pass = StencilOp::Op::Keep,
                                              .depthFail = StencilOp::Op::Keep,
                                              .compare = ComparisonOp::Always};
}  // namespace render