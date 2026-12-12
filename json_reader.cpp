#include "json_reader.h"

namespace catalogue {
namespace json {

JsonReader::JsonReader(std::istream &input, TransportCatalogue &catalogue) :
	root_(std::make_unique<Node>(LoadNode(input))),
    catalogue_(catalogue) {
}

void JsonReader::AddStops(const Array &base_requests) const {
    for (const Node &request : base_requests) {
        const Dict &dict = request.AsMap();

        if (dict.at("type").AsString() == "Stop") {
            catalogue_.AddStop(dict.at("name").AsString(), {dict.at("latitude").AsDouble(), dict.at("longitude").AsDouble()});
        }
    }
}

void JsonReader::AddStopsDistances(const Array &base_requests) const {
    for (const Node &request : base_requests) {
        const Dict &dict = request.AsMap();

        if (dict.at("type").AsString() == "Stop") {
            const std::string &name = dict.at("name").AsString();
            
            for (const std::pair<const std::string, Node> &stop : dict.at("road_distances").AsMap()) {
                catalogue_.AddStopsDistance(name, stop.first, stop.second.AsDouble());
            }
        }
    }
}

void JsonReader::AddBuses(const Array &base_requests) const {
    for (const Node &request : base_requests) {
        const Dict &dict = request.AsMap();

        if (dict.at("type").AsString() == "Bus") {
            std::vector<std::string_view> stops;

            for (const Node &stop : dict.at("stops").AsArray()) {
                stops.push_back(stop.AsString());
            }

            catalogue_.AddBus(dict.at("name").AsString(), stops, dict.at("is_roundtrip").AsBool());
        }
    }
}

void JsonReader::Read() {
    const Array &base_requests = root_->AsMap().at("base_requests").AsArray();

    AddStops(base_requests);
    AddStopsDistances(base_requests);
    AddBuses(base_requests);
}

void JsonReader::PrintBus(const Dict &request, Builder &print_node) const {
    const BusInfo *const bus_info = catalogue_.GetBusInfo(request.at("name").AsString());

    if (bus_info) {
        print_node.StartDict().
            Key("request_id").Value(request.at("id").GetValue()).
            Key("stop_count").Value(static_cast<int>(bus_info->stops)).
            Key("unique_stop_count").Value(static_cast<int>(bus_info->unique_stops)).
            Key("route_length").Value(bus_info->route_length).
            Key("curvature").Value(bus_info->curvature).
            EndDict();
    } else {
        print_node.StartDict().
            Key("request_id").Value(request.at("id").GetValue()).
            Key("error_message").Value("not found").
            EndDict();
    }
}

void JsonReader::PrintStop(const Dict &request, Builder &print_node) const {
    const StopInfo *const stop_info = catalogue_.GetStopInfo(request.at("name").AsString());

    if (stop_info) {
        print_node.StartDict().
            Key("request_id").Value(request.at("id").GetValue()).
            Key("buses").StartArray();

        for (const Bus *const bus : stop_info->buses) {
            print_node.Value((*bus).name);
        }

        print_node.EndArray().EndDict();
    } else {
        print_node.StartDict().Key("request_id").Value(request.at("id").GetValue()).
            Key("error_message").Value("not found").
            EndDict();
    }
}

void JsonReader::PrintRoute(const Dict &request, Builder &print_node, const graph::TransportRouter *router) const {
    const graph::RouteData route = router->Route(request.at("from").AsString(), request.at("to").AsString());

    if (route.found) {
        print_node.StartDict().
            Key("request_id").Value(request.at("id").GetValue()).
            Key("total_time").Value(route.total_time).
            Key("items").StartArray();

        for (const graph::RouteRun &run : route.runs) {
            print_node.StartDict().
                Key("type").Value("Wait").
                Key("time").Value(route.bus_wait_time).
                Key("stop_name").Value(std::string{run.from_stop_name}).
                EndDict();

            print_node.StartDict().
                Key("type").Value("Bus").
                Key("bus").Value(std::string{run.bus_name}).
                Key("span_count").Value(run.spans).
                Key("time").Value(run.time).
                EndDict();
        }

        print_node.EndArray().EndDict();
    } else {
        print_node.StartDict().Key("request_id").Value(request.at("id").GetValue()).
            Key("error_message").Value("not found").
            EndDict();
    }
}

void JsonReader::Print(std::ostream &output, std::string *map, const graph::TransportRouter *router) const {
    Builder print_node;

    print_node.StartArray();
    for (const Node &request_node : root_->AsMap().at("stat_requests").AsArray()) {
        const Dict &request = request_node.AsMap();

        if (request.at("type").AsString() == "Bus") {
            PrintBus(request, print_node);
        } else if (request.at("type").AsString() == "Stop") {
            PrintStop(request, print_node);
        } else if (request.at("type").AsString() == "Route") {
            PrintRoute(request, print_node, router);
        } else if (request.at("type").AsString() == "Map") {
            print_node.StartDict().
                Key("request_id").Value(request.at("id").GetValue()).
                Key("map").Value(*map).
                EndDict();
        }
    }

    output << print_node.EndArray().Build();
}

bool JsonReader::HasRequestMap() const {
    for (const Node &node : root_->AsMap().at("stat_requests").AsArray()) {
        if (node.AsMap().at("type").AsString() == "Map") {
            return true;
        }
    }

    return false;
}

svg::Color GetColor(const json::Node &node) {
    if (node.IsString()) {
        return node.AsString();
    } else {
        const json::Array &arr = node.AsArray();

        if (arr.size() == 3) {
            return svg::Rgb{static_cast<uint8_t>(arr.at(0).AsInt()),
                static_cast<uint8_t>(arr.at(1).AsInt()),
                static_cast<uint8_t>(arr.at(2).AsInt())};
        } else {
            return svg::Rgba{static_cast<uint8_t>(arr.at(0).AsInt()),
                static_cast<uint8_t>(arr.at(1).AsInt()),
                static_cast<uint8_t>(arr.at(2).AsInt()),
                arr.at(3).AsDouble()};
        }
    }

}

svg::RenderSettings JsonReader::GetRenderSettings() const {
    svg::RenderSettings settings;
    auto iter = root_->AsMap().find("render_settings");

    if (iter != root_->AsMap().end()) {
        const json::Dict &settings_dict = iter->second.AsMap();

        settings.width = settings_dict.at("width").AsDouble();
        settings.height = settings_dict.at("height").AsDouble();
        settings.padding = settings_dict.at("padding").AsDouble();
        settings.route_line_width = settings_dict.at("line_width").AsDouble();
        settings.stop_radius = settings_dict.at("stop_radius").AsDouble();
        settings.bus_font_size = settings_dict.at("bus_label_font_size").AsInt();
        settings.bus_label_offset.x = settings_dict.at("bus_label_offset").AsArray().front().AsDouble();
        settings.bus_label_offset.y = settings_dict.at("bus_label_offset").AsArray().back().AsDouble();
        settings.stop_font_size = settings_dict.at("stop_label_font_size").AsInt();
        settings.stop_label_offset.x = settings_dict.at("stop_label_offset").AsArray().front().AsDouble();
        settings.stop_label_offset.y = settings_dict.at("stop_label_offset").AsArray().back().AsDouble();
        settings.font_stroke_color = GetColor(settings_dict.at("underlayer_color"));
        settings.font_stroke_width = settings_dict.at("underlayer_width").AsDouble();

        settings.route_line_colors.clear();
        for (const json::Node &node : settings_dict.at("color_palette").AsArray()) {
            settings.route_line_colors.push_back(GetColor(node));
        }
    }

    return settings;
}

bool JsonReader::HasRequestRoute() const {
    for (const Node &node : root_->AsMap().at("stat_requests").AsArray()) {
        if (node.AsMap().at("type").AsString() == "Route") {
            return true;
        }
    }

    return false;
}

graph::RoutingSettings JsonReader::GetRoutingSettings() const {
    graph::RoutingSettings settings;
    auto iter = root_->AsMap().find("routing_settings");

    if (iter != root_->AsMap().end()) {
        settings.bus_wait_time = iter->second.AsMap().at("bus_wait_time").AsInt();
        settings.bus_velocity = ((iter->second.AsMap().at("bus_velocity").AsInt()) * 1000.0) / 60.0;
    }

    return settings;
}

}
}
