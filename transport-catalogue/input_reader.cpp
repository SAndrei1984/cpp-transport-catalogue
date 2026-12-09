#include "input_reader.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <set>
#include <iostream>

using namespace std::literals;

Coordinates ParseCoordinates(std::string_view str) {
    static const double nan = std::nan("");
    auto not_space = str.find_first_not_of(' ');
    auto comma = str.find(',');

    if (comma == str.npos) {
        return {nan, nan};
    }
    auto not_space2 = str.find_first_not_of(' ', comma + 1);
    double lat = std::stod(std::string(str.substr(not_space, comma - not_space)));
    double lng = std::stod(std::string(str.substr(not_space2)));
    return {lat, lng};
}

std::string_view Trim(std::string_view string) {
    const auto start = string.find_first_not_of(' ');
    if (start == string.npos) {
        return {};
    }
    return string.substr(start, string.find_last_not_of(' ') + 1 - start);
}

std::vector<std::string_view> Split(std::string_view string, char delim) {
    std::vector<std::string_view> result;
    size_t pos = 0;
    while ((pos = string.find_first_not_of(' ', pos)) < string.length()) {
        auto delim_pos = string.find(delim, pos);
        if (delim_pos == string.npos) {
            delim_pos = string.size();
        }
        if (auto substr = Trim(string.substr(pos, delim_pos - pos)); !substr.empty()) {
            result.push_back(substr);
        }
        pos = delim_pos + 1;
    }
    return result;
}

std::unordered_map<std::string, uint64_t> SplitStopDistanses(std::string_view stops_and_distances) {
    auto end_of_coordinates = stops_and_distances.find(',', stops_and_distances.find(',') + 1);

    std::unordered_map<std::string, uint64_t> split_stop_names_and_distances;
    if(end_of_coordinates == stops_and_distances.npos) {
        return split_stop_names_and_distances;
    }
    auto vec_distance_and_stop_name = Split(stops_and_distances.substr(end_of_coordinates + 1), ',');
    for(auto stop : vec_distance_and_stop_name) {
        auto m_pos = stop.find('m');
        auto distance_sv = stop.substr(0, m_pos);
        auto first_letter_of_stop_name = stop.find_first_not_of(' ', stop.find(' ', stop.find(' ') + 1));
        auto last_letter_of_stop_name = stop.find_last_not_of(' ');
        auto stop_name_sv = stop.substr(first_letter_of_stop_name, last_letter_of_stop_name - first_letter_of_stop_name + 1);
        split_stop_names_and_distances[std::string(stop_name_sv)] = std::stoull(std::string(distance_sv));
    }
    return split_stop_names_and_distances;
}

std::vector<std::string_view> ParseRoute(std::string_view route) {
    if (route.find('>') != route.npos) {
        return Split(route, '>');
    }
    auto stops = Split(route, '-');
    std::vector<std::string_view> results(stops.begin(), stops.end());
    results.insert(results.end(), std::next(stops.rbegin()), stops.rend());
    return results;
}


CommandDescription ParseCommandDescription(std::string_view line) {
    auto colon_pos = line.find(':');
    if (colon_pos == line.npos) {
        return {};
    }
    auto space_pos = line.find(' ');
    if (space_pos >= colon_pos) {
        return {};
    }
    auto not_space = line.find_first_not_of(' ', space_pos);
    if (not_space >= colon_pos) {
        return {};
    }
    return {std::string(line.substr(0, space_pos)),
            std::string(Trim(line.substr(not_space, colon_pos - not_space))),
            std::string(line.substr(colon_pos + 1))};
}

void InputReader::ParseLine(std::string_view line) {
    auto command_description = ParseCommandDescription(line);
    if (command_description) {
        commands_.push_back(std::move(command_description));
    }
}

void AddStopDistances(const std::vector<CommandDescription>& commands, tansport_catalogue::TransportCatalogue& catalogue) {
    for(auto& command : commands) {
        if(command.command == "Stop") {
            auto next_stop_name_vs_distances = SplitStopDistanses(command.description);
            auto current_stop = command.id;
            for(auto& [stop_name, distance] : next_stop_name_vs_distances) {
                auto next_stop = stop_name;
                catalogue.AddStopDistance(current_stop, next_stop, distance);
                if(catalogue.GetStopDistance(next_stop, current_stop) == std::nullopt) {
                    catalogue.AddStopDistance(next_stop, current_stop, distance);
                }
            }
        }
    }
}

double GetRouteDistance(tansport_catalogue::TransportCatalogue& catalogue, std::vector<std::string_view> route) {
    double dist = 0;
    auto previous_stop_coord = catalogue.GetStop(route[0])->coordinates;
    for(int i = 1; i < route.size(); ++i) {
        auto curr_stop_coord = catalogue.GetStop(route[i])->coordinates;
        dist += ComputeDistance(previous_stop_coord, curr_stop_coord);
        previous_stop_coord.lat = curr_stop_coord.lat;
        previous_stop_coord.lng = curr_stop_coord.lng;
    }
    return dist;
}

uint64_t GetRouteLength(tansport_catalogue::TransportCatalogue& catalogue, std::vector<std::string_view>& route) {
    uint64_t length = 0;
    auto prev_stop = route[0];
    for(size_t index = 1; index < route.size(); ++index) {
        auto next_stop = route[index];
        length += catalogue.GetStopDistance(prev_stop, next_stop).value();
        prev_stop = next_stop;
    }
    return length;
}

void InputReader::ApplyCommands([[maybe_unused]] tansport_catalogue::TransportCatalogue& catalogue) const {
    for(const auto& item : commands_){
        if(item.command == "Bus"s) {
            continue;
        }
        tansport_catalogue::Stop stop;
        stop.stop_name = item.id;
        auto coordinates_string = Trim(item.description);
        stop.coordinates = ParseCoordinates(coordinates_string);
        catalogue.AddStop(stop);
    }
        
    AddStopDistances(commands_, catalogue);

    for(const auto& item : commands_){
        if(item.command == "Stop"s) {
            continue;
        }
        tansport_catalogue::Route route;
        route.route_name = item.id;
        auto route_string = Trim(item.description);
        route.stop_names = ParseRoute(route_string);
        route.route_info.number_of_stops = route.stop_names.size();
        route.route_info.number_unique_stops = std::set<std::string_view>(route.stop_names.begin(), route.stop_names.end()).size();
        auto direct_distance = GetRouteDistance(catalogue, route.stop_names);
        auto route_length = GetRouteLength(catalogue, route.stop_names);
        route.route_info.curvature = route_length / direct_distance;
        route.route_info.route_length = route_length;
        catalogue.AddRoute(route);
    }
}

