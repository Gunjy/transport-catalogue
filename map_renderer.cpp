#include "map_renderer.h"
#include "geo.h"

#include <algorithm>
#include <cstdlib>
#include <cmath>

namespace catalogue {
namespace svg {

inline const double EPSILON = 1e-6;
bool IsZero(double value) {
    return std::abs(value) < EPSILON;
}

class SphereProjector {
public:
    template <typename PointInputIt>
    SphereProjector(PointInputIt points_begin, PointInputIt points_end, double max_width, double max_height, double padding):
        padding_(padding) {
        if (points_begin == points_end) {
            return;
        }

        const auto [left_it, right_it] = std::minmax_element(points_begin, points_end,
            [](auto lhs, auto rhs) { return lhs.lng < rhs.lng; }
        );
        min_lon_ = left_it->lng;
        const double max_lon = right_it->lng;

        const auto [bottom_it, top_it] = std::minmax_element(points_begin, points_end,
            [](auto lhs, auto rhs) { return lhs.lat < rhs.lat; }
        );
        const double min_lat = bottom_it->lat;
        max_lat_ = top_it->lat;

        std::optional<double> width_zoom;
        if (!IsZero(max_lon - min_lon_)) {
            width_zoom = (max_width - 2 * padding) / (max_lon - min_lon_);
        }

        std::optional<double> height_zoom;
        if (!IsZero(max_lat_ - min_lat)) {
            height_zoom = (max_height - 2 * padding) / (max_lat_ - min_lat);
        }

        if (width_zoom && height_zoom) {
            zoom_coeff_ = std::min(*width_zoom, *height_zoom);
        } else if (width_zoom) {
            zoom_coeff_ = *width_zoom;
        } else if (height_zoom) {
            zoom_coeff_ = *height_zoom;
        }
    }

    svg::Point operator()(geo::Coordinates coords) const {
        return {(coords.lng - min_lon_) * zoom_coeff_ + padding_, (max_lat_ - coords.lat) * zoom_coeff_ + padding_};
    }

private:
    double padding_;
    double min_lon_ = 0;
    double max_lat_ = 0;
    double zoom_coeff_ = 0;
};

SphereProjector GetSphereProjector(const std::vector<const Stop *> &stops, const RenderSettings &settings) {
    std::vector<geo::Coordinates> all_points;
    for (const Stop *const stop : stops) {
        all_points.push_back(stop->coordinates);
    }

    return {all_points.begin(), all_points.end(), settings.width, settings.height, settings.padding};
}

std::vector<const Bus *> MapRenderer::GetSortedBuses(const TransportCatalogue &catalogue) const {
    std::vector<const Bus *> sorted_buses(catalogue.GetBuses().size());

    std::transform(catalogue.GetBuses().begin(), catalogue.GetBuses().end(), sorted_buses.begin(),
        [](const Bus &bus) { return &bus; }
    );

    std::sort(sorted_buses.begin(), sorted_buses.end(),
        [](const Bus *left, const Bus *right) { return left->name < right->name; }
    );

    return sorted_buses;
}

std::vector<const Stop *> MapRenderer::GetSortedStops(const TransportCatalogue &catalogue) const {
    std::vector<const Stop *> sorted_stops;

    sorted_stops.reserve(catalogue.GetStops().size());

    for (const Stop &stop : catalogue.GetStops()) {
        if (catalogue.GetStopInfo(stop.name)->buses.empty() == false) {
            sorted_stops.push_back(&stop);
        }
    }

    std::sort(sorted_stops.begin(), sorted_stops.end(),
        [](const Stop *left, const Stop *right) { return left->name < right->name; }
    );

    return sorted_stops;
}

void MapRenderer::AddBusesRotes(Document &map, const SphereProjector &projector, const std::vector<const Bus *> &buses) const {
    size_t i = 0;

    for (const Bus *const bus : buses) {
        if (bus->route.empty()) {
            continue;
        }

        Polyline route;

        route.SetFillColor(settings_.route_fill_color).
            SetStrokeWidth(settings_.route_line_width).
            SetStrokeLineCap(settings_.route_stroke_linecap).
            SetStrokeLineJoin(settings_.route_stroke_linejoin).
            SetStrokeColor(settings_.route_line_colors.at(i));

        for (const Stop *const stop : bus->route) {
            route.AddPoint(projector(stop->coordinates));
        }

        map.Add(std::move(route));

        if (i == settings_.route_line_colors.size() - 1) {
            i = 0;
        } else {
            ++i;
        }
    }
}

void MapRenderer::AddBusesNames(Document &map, const SphereProjector &projector,  const std::vector<const Bus *> &buses) const {
    size_t i = 0;

    for (const Bus *const bus : buses) {
        if (bus->route.empty()) {
            continue;
        }

        Text bus_name;

        bus_name.SetData(bus->name).
            SetPosition(projector(bus->route.front()->coordinates)).
            SetOffset(settings_.bus_label_offset).
            SetFontSize(settings_.bus_font_size).
            SetFontFamily(settings_.bus_stop_font_family).
            SetFontWeight(settings_.bus_font_weight);

        Text bus_name_base(bus_name);

        bus_name.SetFillColor(settings_.route_line_colors.at(i));

        bus_name_base.SetFillColor(settings_.font_stroke_color).
            SetStrokeColor(settings_.font_stroke_color).
            SetStrokeWidth(settings_.font_stroke_width).
            SetStrokeLineCap(settings_.route_stroke_linecap).
            SetStrokeLineJoin(settings_.route_stroke_linejoin);

        if ((bus->roundtrip == false) && (bus->route.at(bus->route.size() / 2) != bus->route.front())) {
            Text bus_name_end(bus_name);
            Text bus_name_base_end(bus_name_base);

            bus_name_end.SetPosition(projector(bus->route.at(bus->route.size() / 2)->coordinates));
            bus_name_base_end.SetPosition(projector(bus->route.at(bus->route.size() / 2)->coordinates));

            map.Add(std::move(bus_name_base));
            map.Add(std::move(bus_name));
            map.Add(std::move(bus_name_base_end));
            map.Add(std::move(bus_name_end));
        } else {
            map.Add(std::move(bus_name_base));
            map.Add(std::move(bus_name));
        }

        if (i == settings_.route_line_colors.size() - 1) {
            i = 0;
        } else {
            ++i;
        }
    }
}

void MapRenderer::AddStops(Document &map, const SphereProjector &projector, const std::vector<const Stop *> &stops) const {
    for (const Stop *const stop : stops) {
        map.Add(Circle().
            SetCenter(projector(stop->coordinates)).
            SetRadius(settings_.stop_radius).
            SetFillColor(settings_.stop_fill_color)
        );
    }

    for (const Stop *const stop : stops) {
        Text stop_name;

        stop_name.SetData(stop->name).
            SetPosition(projector(stop->coordinates)).
            SetOffset(settings_.stop_label_offset).
            SetFontSize(settings_.stop_font_size).
            SetFontFamily(settings_.bus_stop_font_family);

        Text stop_name_base(stop_name);

        stop_name.SetFillColor(settings_.stop_font_fill_color);

        stop_name_base.SetFillColor(settings_.font_stroke_color).
            SetStrokeColor(settings_.font_stroke_color).
            SetStrokeWidth(settings_.font_stroke_width).
            SetStrokeLineCap(settings_.route_stroke_linecap).
            SetStrokeLineJoin(settings_.route_stroke_linejoin);

        map.Add(std::move(stop_name_base));
        map.Add(std::move(stop_name));
    }
}

Document MapRenderer::RenderMap(const TransportCatalogue &catalogue) const {
    Document map;

    const std::vector<const Bus *> buses = GetSortedBuses(catalogue);
    const std::vector<const Stop *> stops = GetSortedStops(catalogue);
    const SphereProjector projector = GetSphereProjector(stops, settings_);

    AddBusesRotes(map, projector, buses);
    AddBusesNames(map, projector, buses);
    AddStops(map, projector, stops);

    return map;
}

}
}
