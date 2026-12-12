#include "transport_catalogue.h"

#include <cassert>
#include <algorithm>
#include <iterator>

namespace catalogue {

void TransportCatalogue::AddStop(const std::string &name, geo::Coordinates coordinates) {
	assert(name.empty() == false);

	stops_.push_back({name, coordinates});
	stops_by_name_[stops_.back().name] = &stops_.back();
	stops_info_[stops_.back().name] = {};
}

void TransportCatalogue::AddStopsDistance(const std::string &stop1, const std::string &stop2, const double distance) {
	auto stop1_iter = stops_by_name_.find(stop1);
	if (stop1_iter == stops_by_name_.end()) {
		return;
	}

	auto stop2_iter = stops_by_name_.find(stop2);
	if (stop2_iter == stops_by_name_.end()) {
		return;
	}

	stops_distance_[{stop1_iter->second, stop2_iter->second}] = distance;
}

void TransportCatalogue::AddBus(const std::string &name, const std::vector<std::string_view> &stops, const bool roundtrip) {
	assert(stops.size() > 1);
	assert(name.empty() == false);

	Bus bus_stops {roundtrip, name, {}};
	BusInfo bus_info;

	for (const std::string_view &stop_name : stops) {
		auto stops_iter = stops_by_name_.find(stop_name);

		assert(stops_iter != stops_by_name_.end());

		if (std::find(bus_stops.route.begin(), bus_stops.route.end(), stops_iter->second) == bus_stops.route.end()) {
			++bus_info.unique_stops;
		}

		bus_stops.route.push_back(stops_iter->second);
	}

	if (roundtrip == false) {
		for (auto iter = std::prev(stops.end(), 2);; --iter) {
			bus_stops.route.push_back((stops_by_name_.find(*iter))->second);

			if (iter == stops.begin()) {
				break;
			}
		}
	}

	double distance = 0;
	for (size_t i = 0; i < bus_stops.route.size() - 1; ++i) {
		auto stops_distance_iter = stops_distance_.find({bus_stops.route.at(i), bus_stops.route.at(i + 1)});
		if (stops_distance_iter == stops_distance_.end()) {
			stops_distance_iter = stops_distance_.find({bus_stops.route.at(i+ 1), bus_stops.route.at(i)});
		}

		assert(stops_distance_iter != stops_distance_.end());

		bus_info.route_length += stops_distance_iter->second;
		distance += ComputeDistance((*bus_stops.route.at(i)).coordinates, (*bus_stops.route.at(i + 1)).coordinates);
	}

	bus_info.curvature = static_cast<double>(bus_info.route_length) / distance;
	bus_info.stops = bus_stops.route.size();
	buses_.push_back(std::move(bus_stops));
	buses_info_[buses_.back().name] = std::move(bus_info);

	for (const std::string_view &stop_name : stops) {
		stops_info_.at(stop_name).buses.insert(&buses_.back());
	}
}

const BusInfo * TransportCatalogue::GetBusInfo(const std::string_view name) const {
	auto iter = buses_info_.find(name);
	return iter == buses_info_.end() ? nullptr : &(iter->second);
}

const StopInfo * TransportCatalogue::GetStopInfo(const std::string_view name) const {
	auto iter = stops_info_.find(name);
	return iter == stops_info_.end() ? nullptr : &(iter->second);
}

double TransportCatalogue::GetStopsDistance(const Stop *from, const Stop *to) const {
	auto iter = stops_distance_.find({from, to});

	if (iter != stops_distance_.end()) {
		return stops_distance_.at({from, to});
	} else {
		return stops_distance_.at({to, from});
	}
}

}
