export module render:graphic;
export namespace render {
class Graphic {
    public:
        virtual ~Graphic() = default;
        virtual void Render() = 0;
};
}  // namespace render
