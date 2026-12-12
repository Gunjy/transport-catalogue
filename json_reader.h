#pragma once

#include "json_builder.h"
#include "map_renderer.h"
#include "transport_router.h"

#include <memory>

namespace catalogue {
namespace json {

class JsonReader {
public:
	JsonReader(std::istream &input, TransportCatalogue &catalogue);
	void Read();
	void Print(std::ostream &output, std::string *map = nullptr, const graph::TransportRouter *router = nullptr) const;
	bool HasRequestMap() const;
	svg::RenderSettings GetRenderSettings() const;
	bool HasRequestRoute() const;
	graph::RoutingSettings GetRoutingSettings() const;

private:
	std::unique_ptr<Node> root_;
	TransportCatalogue &catalogue_;

	void AddStops(const Array &base_requests) const;
	void AddStopsDistances(const Array &base_requests) const;
	void AddBuses(const Array &base_requests) const;
	void PrintBus(const Dict &request, Builder &print_node) const;
	void PrintStop(const Dict &request, Builder &print_node) const;
	void PrintRoute(const Dict &request, Builder &print_node, const graph::TransportRouter *router) const;
};

}
}
