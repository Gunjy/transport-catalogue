#pragma once

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <format>

namespace catalogue {
namespace svg {

struct Rgb {
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
};

struct Rgba {
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
    double opacity = 1;
};

using Color = std::variant<std::monostate, std::string, Rgb, Rgba>;

inline const Color NoneColor{"none"};

struct ColorPrint {
    std::ostream &output;

    void operator()(std::monostate) {
        output << "none";
    }
    
    void operator()(const std::string &color) {
        output << color;
    }

    void operator()(const Rgb color) {
        output << std::format("rgb({:d},{:d},{:d})", color.red, color.green, color.blue);
    }

    void operator()(const Rgba color) {
        output << std::format("rgba({:d},{:d},{:d},", color.red, color.green, color.blue);
        output << color.opacity << ")";
    }
};

inline std::ostream & operator<<(std::ostream &output, const Color &color) {
    std::visit(ColorPrint{output}, color);
    return output;
}

enum class StrokeLineCap {
    BUTT,
    ROUND,
    SQUARE
};

inline std::ostream & operator<<(std::ostream &out, const StrokeLineCap line_cap) {
    switch (line_cap) {
    case StrokeLineCap::BUTT:
        out << "butt";
        break;
    case StrokeLineCap::ROUND:
        out << "round";
        break;
    case StrokeLineCap::SQUARE:
        out << "square";
        break;
    }

    return out;
}

enum class StrokeLineJoin {
    ARCS,
    BEVEL,
    MITER,
    MITER_CLIP,
    ROUND
};

inline std::ostream & operator<<(std::ostream &out, const StrokeLineJoin line_join) {
    switch (line_join) {
    case StrokeLineJoin::ARCS:
        out << "arcs";
        break;
    case StrokeLineJoin::BEVEL:
        out << "bevel";
        break;
    case StrokeLineJoin::MITER:
        out << "miter";
        break;
    case StrokeLineJoin::MITER_CLIP:
        out << "miter-clip";
        break;
    case StrokeLineJoin::ROUND:
        out << "round";
        break;
    }

    return out;
}

template <typename T>
class PathProps {
public:
    T & SetFillColor(Color color) {
        fill_color_ = std::move(color);

        return static_cast<T &>(*this);
    }

    T & SetStrokeColor(Color color) {
        stroke_color_ = std::move(color);

        return static_cast<T &>(*this);
    }

    T & SetStrokeWidth(double width) {
        stroke_width_ = width;

        return static_cast<T &>(*this);
    }

    T & SetStrokeLineCap(StrokeLineCap line_cap) {
        stroke_linecap_ = line_cap;

        return static_cast<T &>(*this);
    }

    T & SetStrokeLineJoin(StrokeLineJoin line_join) {
        stroke_linejoin_ = line_join;

        return static_cast<T &>(*this);
    }

protected:
    ~PathProps() = default;

    void RenderAttrs(std::ostream &out) const {
        if (fill_color_.has_value()) {
            out << " fill=\"" << fill_color_.value() << "\"";
        }

        if (stroke_color_.has_value()) {
            out << " stroke=\"" << stroke_color_.value() << "\"";
        }

        if (stroke_width_.has_value()) {
            out << " stroke-width=\"" << stroke_width_.value() << "\"";
        }

        if (stroke_linecap_.has_value()) {
            out << " stroke-linecap=\"" << stroke_linecap_.value() << "\"";
        }

        if (stroke_linejoin_.has_value()) {
            out << " stroke-linejoin=\"" << stroke_linejoin_.value() << "\"";
        }
    }

private:
    std::optional<Color> fill_color_;
    std::optional<Color> stroke_color_;
    std::optional<double> stroke_width_;
    std::optional<StrokeLineCap> stroke_linecap_;
    std::optional<StrokeLineJoin> stroke_linejoin_;
};

struct Point {
    Point() = default;

    Point(double x, double y) :
        x(x),
        y(y) {
    }

    double x = 0;
    double y = 0;
};

struct RenderContext {
    RenderContext(std::ostream &out) :
        out(out) {
    }

    RenderContext(std::ostream &out, int indent_step, int indent = 0) :
        indent(indent),
        indent_step(indent_step),
        out(out) {
    }

    RenderContext Indented() const {
        return {out, indent_step, indent + indent_step};
    }

    void RenderIndent() const {
        for (int i = 0; i < indent; ++i) {
            out.put(' ');
        }
    }

    int indent = 0;
    int indent_step = 0;
    std::ostream &out;
};

class Object {
public:
    void Render(const RenderContext &context) const;
    virtual ~Object() = default;

private:
    virtual void RenderObject(const RenderContext &context) const = 0;
};

class Circle : public Object, public PathProps<Circle> {
public:
    Circle & SetCenter(Point center);
    Circle & SetRadius(double radius);

private:
    Point center_;
    double radius_ = 1;

    void RenderObject(const RenderContext &context) const override;
};

class Polyline : public Object, public PathProps<Polyline> {
public:
    Polyline & AddPoint(Point point);

private:
    std::vector<Point> points_;

    void RenderObject(const RenderContext &context) const override;
};

class Text : public Object, public PathProps<Text> {
public:
    Text & SetPosition(Point pos);
    Text & SetOffset(Point offset);
    Text & SetFontSize(uint32_t size);
    Text & SetFontFamily(std::string font_family);
    Text & SetFontWeight(std::string font_weight);
    Text & SetData(std::string data);

private:
    uint32_t font_size_ = 1;
    Point position_;
    Point offset_;
    std::optional<std::string> font_family_;
    std::optional<std::string> font_weight_;
    std::string text_;

    void RenderObject(const RenderContext &context) const override;
};

class ObjectContainer {
public:
    template <typename T>
    void Add(T object) {
        AddPtr(std::make_unique<T>(std::move(object)));
    }

    virtual void AddPtr(std::unique_ptr<Object> &&obj) = 0;
    virtual ~ObjectContainer() = default;
};

class Document : public ObjectContainer {
public:
    void AddPtr(std::unique_ptr<Object> &&obj) override;
    void Render(std::ostream &out) const;

private:
    std::vector<std::unique_ptr<Object>> objects_;
};

class Drawable {
public:
    virtual void Draw(ObjectContainer &container) const = 0;
    virtual ~Drawable() = default;
};

}
}
