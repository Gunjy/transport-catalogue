#include <iostream>
#include <sstream>

#include "json_reader.h"
#include "map_renderer.h"

int main() {
    using namespace catalogue;

    TransportCatalogue catalogue;
    json::JsonReader reader(std::cin, catalogue);
    reader.Read();

    const bool route_type = reader.HasRequestRoute();
    const bool map_type = reader.HasRequestMap();

    if (route_type && map_type) {
        std::ostringstream map_output;
        svg::MapRenderer(reader.GetRenderSettings()).RenderMap(catalogue).Render(map_output);
        std::string map = map_output.str();
        const graph::TransportRouter router(catalogue, reader.GetRoutingSettings());
        reader.Print(std::cout, &map, &router);
    } else if (route_type) {
        const graph::TransportRouter router(catalogue, reader.GetRoutingSettings());
        reader.Print(std::cout, nullptr, &router);
    } else if (map_type) {
        std::ostringstream map_output;
        svg::MapRenderer(reader.GetRenderSettings()).RenderMap(catalogue).Render(map_output);
        std::string map = map_output.str();
        reader.Print(std::cout, &map);
    } else {
        reader.Print(std::cout);
    }
}
