#include<iostream>
#include<fstream>
#include<unordered_map>
#include<vector>
#include<array>
#include<string>
#include<sstream>
#include<ctime>
#include<iomanip>
#include<cstdint>
constexpr std::string_view file_path("NASA_access_log_Jul95/modified_access_log_Jul95");
constexpr int TOT_HTTP_CODES = 600;
enum class request_type {
    GET,
    POST,
    PUT,
    DELETE,
};
struct data_row {
    std::string name;
    std::time_t timestamp;
    request_type type;
    std::string url;
    int status_code;
    int total_bytes;
    int latency;
};
struct ip_endpoints {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
};
struct Global_stats {
    uint64_t tot_requests = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
    uint64_t max_latency = 0;
    uint64_t min_latency = UINT64_MAX;
    std::array<uint64_t, TOT_HTTP_CODES> reqs_per_http_code{};
    std::unordered_map<std::string, ip_endpoints> endpoint_stats{};
};
using Logs = std::vector<data_row>;
void load_from_row(Logs& logs, std::string& row){
    std::istringstream stream(row);
    data_row data;
    stream >> data.name;
    std::string discard;
    stream >> discard >> discard;
    std::tm tm;
    stream >> std::get_time(&tm, "[%d/%b/%Y:%H:%M:%S ");
    data.timestamp = _mkgmtime(&tm);
    data.timestamp += 3600 * 4;
    stream >> discard;
    stream.ignore();
    std::string http_type;
    stream >> http_type;
    if (http_type.compare("GET")){
        data.type = request_type::GET;
    }
    else if (http_type.compare("POST")){
        data.type = request_type::POST;
    }
    else if (http_type.compare("PUT")){
        data.type = request_type::PUT;
    }
    else if (http_type.compare("DELETE")){
        data.type = request_type::DELETE;
    }
    std::string path;
    stream >> data.url;
    stream >> discard;
    stream >> data.status_code;
    stream >> data.total_bytes;
    stream >> data.latency;
    logs.push_back(data);
}
int main(){
    std::ifstream file(file_path.data());
    Logs logs;
    std::string row;
    while(std::getline(file, row)){
        load_from_row(logs, row);
    }
    Global_stats stats;
    for(data_row& row: logs){
        stats.tot_requests++;
        stats.tot_bytes += row.total_bytes;
        stats.tot_latency += row.latency;
        stats.max_latency = std::max(stats.max_latency, static_cast<uint64_t>(row.latency));
        stats.min_latency = std::min(stats.min_latency, static_cast<uint64_t>(row.latency));
        stats.reqs_per_http_code[row.status_code]++;
        stats.endpoint_stats[row.name].tot_reqs++;
        stats.endpoint_stats[row.name].tot_bytes += row.total_bytes;
        stats.endpoint_stats[row.name].tot_latency += row.latency;
    }
}