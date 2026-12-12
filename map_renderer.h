#pragma once

#include "transport_catalogue.h"
#include "svg.h"

#include <utility>

namespace catalogue {
namespace svg {

class SphereProjector;

struct RenderSettings {
    int bus_font_size = 10;
    int stop_font_size = 10;
    double width = 800;
    double height = 600;
    double padding = 50;
    double route_line_width = 10;
    double stop_radius = 5;
    double font_stroke_width = 1;
    Point bus_label_offset{5, 5};
    Point stop_label_offset{5, 5};
    const StrokeLineCap route_stroke_linecap = StrokeLineCap::ROUND;
    const StrokeLineJoin route_stroke_linejoin = StrokeLineJoin::ROUND;
    const Color route_fill_color = "none";
    const Color stop_fill_color = "white";
    const Color stop_font_fill_color = "black";
    Color font_stroke_color = "black";
    const std::string bus_stop_font_family = "Verdana";
    const std::string bus_font_weight = "bold";
    std::vector<Color> route_line_colors{"black"};
};

class MapRenderer {
public:
    MapRenderer(RenderSettings render_settings) :
        settings_(std::move(render_settings)) {
    }

    Document RenderMap(const TransportCatalogue &catalogue) const;

private:
    const RenderSettings settings_;

    std::vector<const Bus *> GetSortedBuses(const TransportCatalogue &catalogue) const;
    std::vector<const Stop *> GetSortedStops(const TransportCatalogue &catalogue) const;
    void AddBusesRotes(Document &map, const SphereProjector &projector, const std::vector<const Bus *> &buses) const;
    void AddBusesNames(Document &map, const SphereProjector &projector,  const std::vector<const Bus *> &buses) const;
    void AddStops(Document &map, const SphereProjector &projector, const std::vector<const Stop *> &stops) const;
};

}
}
