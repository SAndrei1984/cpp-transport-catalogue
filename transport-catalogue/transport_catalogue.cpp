#include "transport_catalogue.h"
#include <optional>

using namespace std;

namespace tansport_catalogue {

void TransportCatalogue::AddStop(const Stop& stop){
    stops_.push_back(stop);
    pointers_to_all_stops_[stops_.back().stop_name] = &stops_.back();
    stop_info_[stops_.back().stop_name] = {};
}

void TransportCatalogue::AddRoute(Route& route) {
    routes_.push_back(std::move(route));
    pointers_to_all_routes_[routes_.back().route_name] = &routes_.back();

    auto route_ptr = pointers_to_all_routes_[routes_.back().route_name];
    auto unique_stops = std::set<std::string_view>((*route_ptr).stop_names.begin(), (*route_ptr).stop_names.end());

    for(const auto& stop: unique_stops) {
        if(pointers_to_all_stops_.contains(stop)) {
           stop_info_[stop].insert(routes_.back().route_name);
        }
    }
}

const Stop* TransportCatalogue::GetStop(std::string_view stop_name) const {
    auto stop = pointers_to_all_stops_.find(stop_name);
    if(stop != pointers_to_all_stops_.end()) {
        return stop->second;
    }
    return nullptr;
}

const Route* TransportCatalogue::GetRoute(std::string_view route_name) const {
    auto route = pointers_to_all_routes_.find(route_name);
    if(route != pointers_to_all_routes_.end()) {
        return route->second;
    }
    return nullptr;
}

RouteInfo TransportCatalogue::GetRouteInfo(std::string_view route_name) const{
    const Route* route = GetRoute(route_name);
    if(route != nullptr) {
        return (*pointers_to_all_routes_.at(route_name)).route_info;
    }
    return RouteInfo();
}

const StopInfo& TransportCatalogue::GetStopInfo(std::string_view stop_name) const {
    const Stop* stop = GetStop(stop_name);
    if (stop == nullptr) {
        static const StopInfo stop_info;
        return stop_info;
    }
    return stop_info_.at(stop_name);
}

void TransportCatalogue::AddStopDistance(std::string_view from_stop, std::string_view to_stop, int distance) {
        auto from = GetStop(from_stop);
        auto to = GetStop(to_stop);
        if(from && to) {
            stop_distances_[{from, to}] = distance;
        } 
    }

std::optional<int> TransportCatalogue::GetStopDistance(std::string_view from_stop, std::string_view to_stop) {
    auto from = GetStop(from_stop);
    auto to = GetStop(to_stop);
    if (!from || !to) {
        return std::nullopt;
    }
    auto it = stop_distances_.find({from, to});
    if(it == stop_distances_.end()) {
        return std::nullopt;
    }
    return it->second;
}

}
