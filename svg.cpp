#include "svg.h"

#include  <utility>

namespace catalogue {
namespace svg {

void Object::Render(const RenderContext &context) const {
    context.RenderIndent();
    RenderObject(context);
    context.out << std::endl;
}

Circle & Circle::SetCenter(Point center) {
    center_ = center;

    return *this;
}

Circle & Circle::SetRadius(double radius) {
    radius_ = radius;

    return *this;
}

void Circle::RenderObject(const RenderContext &context) const {
    context.out << "<circle cx=\"" << center_.x << "\" ";
    context.out << "cy=\"" << center_.y << "\" ";
    context.out << "r=\"" << radius_ << "\"";
    RenderAttrs(context.out);
    context.out << " />";
}

Polyline & Polyline::AddPoint(Point point) {
    points_.push_back(point);

    return *this;
}

void Polyline::RenderObject(const RenderContext &context) const {
    context.out << "<polyline points=\"";

    if (points_.empty() == false) {
        for (size_t i = 0; i < points_.size() - 1; ++i) {
            context.out << points_.at(i).x << "," << points_.at(i).y << " ";
        }
        context.out << points_.back().x << "," << points_.back().y;
    }

    context.out << "\"";
    RenderAttrs(context.out);
    context.out << " />";
}

Text & Text::SetPosition(Point pos) {
    position_ = pos;

    return *this;
}

Text & Text::SetOffset(Point offset) {
    offset_ = offset;

    return *this;
}

Text & Text::SetFontSize(uint32_t size) {
    font_size_ = size;

    return *this;
}

Text & Text::SetFontFamily(std::string font_family) {
    font_family_ = std::move(font_family);

    return *this;
}

Text & Text::SetFontWeight(std::string font_weight) {
    font_weight_ = std::move(font_weight);

    return *this;
}

Text & Text::SetData(std::string text) {
    text_ = std::move(text);

    return *this;
}

void Text::RenderObject(const RenderContext &context) const {
    context.out << "<text x=\"" << position_.x << "\" ";
    context.out << "y=\"" << position_.y << "\" ";
    context.out << "dx=\"" << offset_.x << "\" ";
    context.out << "dy=\"" << offset_.y << "\" ";
    context.out << "font-size=\"" << font_size_ << "\"";

    if (font_family_.has_value()) {
        context.out << " font-family=\"" << font_family_.value() << "\"";
    }

    if (font_weight_.has_value()) {
        context.out << " font-weight=\"" << font_weight_.value() << "\"";
    }

    RenderAttrs(context.out);

    std::string correct_text;

    for (const char c : text_) {
        if (c == '"') {
            correct_text.append("&quot;");
        } else if (c == '\'') {
            correct_text.append("&apos;");
        } else if (c == '<') {
            correct_text.append("&lt;");
        } else if (c == '>') {
            correct_text.append("&gt;");
        } else if (c == '&') {
            correct_text.append("&amp;");
        } else {
            correct_text.push_back(c);
        }
    }

    context.out << ">" << correct_text << "</text>";
}

void Document::AddPtr(std::unique_ptr<Object> &&object) {
    objects_.push_back(std::move(object));
}

void Document::Render(std::ostream &out) const {
    RenderContext context(out, 2, 2);

    out << "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>" << std::endl;
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">" << std::endl;

    for (const std::unique_ptr<Object> &object : objects_) {
        object->Render(context);
    }

    out << "</svg>";
}

}
}
