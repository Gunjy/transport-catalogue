#pragma once

#include "geo.h"

#include <string>
#include <vector>
#include <set>
#include <deque>

namespace catalogue {

struct Stop {
	std::string name;
	geo::Coordinates coordinates;
};

struct Bus {
	bool roundtrip = false;
	std::string name;
	std::vector<const Stop *> route;
};

struct BusInfo {
	size_t stops = 0;
	size_t unique_stops = 0;
	double route_length = 0;
	double curvature = 0;
};

struct BusesCompare {
	bool operator()(const Bus *const left, const Bus *const right) const {
		return left->name < right->name;
	}
};

struct StopInfo {
	std::set<const Bus *, BusesCompare> buses;
};

struct StopsPairHash {
	size_t operator()(const std::pair<const Stop *, const Stop *> &key) const {
		return hash_func_(key.first) + hash_func_(key.second) * 37;
	}

private:
	std::hash<const void *> hash_func_;
};

}
