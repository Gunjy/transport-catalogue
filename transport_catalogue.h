#pragma once

#include "domain.h"

#include <string_view>
#include <unordered_map>

namespace catalogue {

class TransportCatalogue {
public:
	void AddStop(const std::string &name, geo::Coordinates coordinates);
	void AddStopsDistance(const std::string &stop1, const std::string &stop2, const double distance);
	void AddBus(const std::string &name, const std::vector<std::string_view> &stops, const bool roundtrip);
	const BusInfo * GetBusInfo(const std::string_view name) const;
	const StopInfo * GetStopInfo(const std::string_view name) const;
	double GetStopsDistance(const Stop *from, const Stop *to) const;

	const std::deque<Stop> & GetStops() const {
		return stops_;
	}

	const std::deque<Bus> & GetBuses() const {
		return buses_;
	}

private:
	std::deque<Stop> stops_;
	std::deque<Bus> buses_;
	std::unordered_map<std::string_view, Stop *> stops_by_name_;
	std::unordered_map<std::string_view, BusInfo> buses_info_;
	std::unordered_map<std::string_view, StopInfo> stops_info_;
	std::unordered_map<std::pair<const Stop *, const Stop *>, double, StopsPairHash> stops_distance_;
};

}
