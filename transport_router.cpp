#include "transport_router.h"

#include <utility>

namespace catalogue {
namespace graph {

void TransportRouter::FillRunsRoundtrip(const TransportCatalogue &catalogue, const Bus &bus) {
	double total_time = settings_.bus_wait_time;
	RouteRun run{ .bus_name = bus.name, .from_stop_name = bus.route.front()->name };
	VertexId from_stop_id = id_by_stop_.at(run.from_stop_name);

	for (size_t j = 1; j < bus.route.size() - 1; ++j) {
		const double next_run_time = catalogue.GetStopsDistance(bus.route.at(j - 1), bus.route.at(j)) / settings_.bus_velocity;
		total_time += next_run_time;
		graph_->AddEdge({from_stop_id, id_by_stop_.at(bus.route.at(j)->name), total_time});

		++run.spans;
		run.time += next_run_time;
		route_runs_.push_back(run);
	}

	for (size_t i = 1; i < bus.route.size() - 1; ++i) {
		total_time = settings_.bus_wait_time;
		run.spans = 0;
		run.time = 0;
		run.from_stop_name = bus.route.at(i)->name;
		from_stop_id = id_by_stop_.at(run.from_stop_name);

		for (size_t j = i; j < bus.route.size() - 1; ++j) {
			const double next_run_time = catalogue.GetStopsDistance(bus.route.at(j), bus.route.at(j + 1)) / settings_.bus_velocity;
			total_time += next_run_time;
			graph_->AddEdge({from_stop_id, id_by_stop_.at(bus.route.at(j + 1)->name), total_time});

			++run.spans;
			run.time += next_run_time;
			route_runs_.push_back(run);
		}
	}
}

void TransportRouter::FillRuns(const TransportCatalogue &catalogue, const Bus &bus) {
	for (size_t i = 0; i < bus.route.size() / 2 + 1; ++i) {
		double total_time = settings_.bus_wait_time;
		RouteRun run{ .bus_name = bus.name, .from_stop_name = bus.route.at(i)->name };
		VertexId from_stop_id = id_by_stop_.at(run.from_stop_name);

		for (size_t j = i; j < bus.route.size() / 2; ++j) {
			const double next_run_time = catalogue.GetStopsDistance(bus.route.at(j), bus.route.at(j + 1)) / settings_.bus_velocity;
			total_time += next_run_time;
			graph_->AddEdge({from_stop_id, id_by_stop_.at(bus.route.at(j + 1)->name), total_time});

			++run.spans;
			run.time += next_run_time;
			route_runs_.push_back(run);
		}

		total_time = settings_.bus_wait_time;
		run.spans = 0;
		run.time = 0;
		for (size_t j = i + 1; j-- > 1;) {
			const double next_run_time = catalogue.GetStopsDistance(bus.route.at(j), bus.route.at(j - 1)) / settings_.bus_velocity;
			total_time += next_run_time;
			graph_->AddEdge({from_stop_id, id_by_stop_.at(bus.route.at(j - 1)->name), total_time});

			++run.spans;
			run.time += next_run_time;
			route_runs_.push_back(run);
		}
	}
}

TransportRouter::TransportRouter(const TransportCatalogue &catalogue, RoutingSettings settings) :
	settings_(std::move(settings)) {

	VertexId vertex_id = 0;
	for (const Stop &stop : catalogue.GetStops()) {
		id_by_stop_[stop.name] = vertex_id++;
	}

	graph_ = std::make_unique<DirectedWeightedGraph<double>>(catalogue.GetStops().size());

	for (const Bus &bus : catalogue.GetBuses()) {
		if (bus.roundtrip) {
			FillRunsRoundtrip(catalogue, bus);
		} else {
			FillRuns(catalogue, bus);
		}
	}

	route_ = std::make_unique<Router<double>>(*graph_);
}

RouteData TransportRouter::Route(const std::string_view from, const std::string_view to) const {
	std::optional<Router<double>::RouteInfo> route_info = route_->BuildRoute(id_by_stop_.at(from), id_by_stop_.at(to));

	if (route_info.has_value() == false) {
		return {};
	}

	std::vector<RouteRun> route_runs;
	route_runs.reserve(route_info.value().edges.size());

	for (const EdgeId id : route_info.value().edges) {
		route_runs.push_back(route_runs_.at(id));
	}

	return {true, settings_.bus_wait_time, route_info.value().weight, std::move(route_runs)};
}

}
}
