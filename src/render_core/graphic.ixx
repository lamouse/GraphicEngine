export module render_core:graphic;
export namespace render {
class Graphic {
    public:
        virtual ~Graphic() = default;
        virtual void Render() = 0;
};
}  // namespace render
