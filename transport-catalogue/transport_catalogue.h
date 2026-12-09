#pragma once

#include <unordered_map>
#include <string_view>
#include <string>
#include <deque>
#include <vector>
#include <optional>
#include <set>
#include <cstdint>

#include "geo.h"

namespace tansport_catalogue {

struct Stop {
    std::string stop_name;
    Coordinates coordinates;
};

struct RouteInfo {
    size_t number_of_stops;
    size_t number_unique_stops;
    uint64_t route_length;
    double curvature;
};

struct Route {
	std::string route_name;
	std::vector<std::string_view> stop_names;
	RouteInfo route_info;	
};

using StopInfo = std::set<std::string_view>;

class TransportCatalogue {
public:
    void AddStop(Stop& stop);
    void AddRoute(Route& route);
    const Stop* GetStop(std::string_view stop_name) const;
    const Route* GetRoute(std::string_view route_name) const;
    RouteInfo GetRouteInfo(std::string_view route_name) const;
    const StopInfo& GetStopInfo(std::string_view stop_name) const;
	void AddStopDistance(std::string_view from_stop, std::string_view to_stop,  uint64_t distance);
    std::optional<uint64_t> GetStopDistance(std::string_view from_stop, std::string_view to_stop);

private:
    struct Hasher {
        size_t operator()(const std::pair<const Stop*, const Stop*>& stop_pair) const {
            size_t h1 = hasher_(stop_pair.first);
            size_t h2 = hasher_(stop_pair.second);
            return h1 ^ (h2 << 1);
        }
    private:
        std::hash<const void*> hasher_;
    };

    std::deque<Stop> stops_;
    std::unordered_map<std::string_view, const Stop*> pointers_to_all_stops_;
    std::deque<Route> routes_;
    std::unordered_map<std::string_view, const Route*> pointers_to_all_routes_;
    std::unordered_map<std::string_view, StopInfo> stop_info_;
    std::unordered_map<std::pair<const Stop*, const Stop*>, uint64_t, Hasher> stop_distances_;
};

}
