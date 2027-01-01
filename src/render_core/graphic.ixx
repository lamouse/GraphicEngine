export module render:graphic;
export namespace render {
class Graphic {
    public:
        Graphic(const Graphic&) = delete;
        Graphic(Graphic&&) noexcept = delete;
        auto operator=(const Graphic&) -> Graphic& = delete;
        auto operator=(Graphic&&) noexcept -> Graphic& = delete;
        virtual ~Graphic() = default;
        virtual void Render() = 0;
};
}  // namespace render
