#pragma once

#include "transport_catalogue.h"
#include "router.h"

#include <memory>

namespace catalogue {
namespace graph {

struct RoutingSettings {
	int bus_wait_time = 0;
	double bus_velocity = 0;
};

struct RouteRun {
	int spans = 0;
	double time = 0;
	std::string_view bus_name;
	std::string_view from_stop_name;
};

struct RouteData {
	bool found = false;
	int bus_wait_time = 0;
	double total_time = 0;
	std::vector<RouteRun> runs;
};

class TransportRouter {
public:
	TransportRouter(const TransportCatalogue &catalogue, RoutingSettings settings);
	RouteData Route(const std::string_view from, const std::string_view to) const;

private:
	const RoutingSettings settings_;
	std::unique_ptr<DirectedWeightedGraph<double>> graph_;
	std::unique_ptr<Router<double>> route_;
	std::unordered_map<std::string_view, VertexId> id_by_stop_;
	std::vector<RouteRun> route_runs_;

	void FillRunsRoundtrip(const TransportCatalogue &catalogue, const Bus &bus);
	void FillRuns(const TransportCatalogue &catalogue, const Bus &bus);
};

}
}
