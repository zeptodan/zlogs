#include<iostream>
#include<algorithm>
#include<fstream>
#include<unordered_map>
#include<vector>
#include<cmath>
#include<array>
#include<string>
#include<sstream>
#include<ctime>
#include<iomanip>
#include<cstdint>
#include<chrono>
#include<filesystem>
constexpr std::string_view file_path("NASA_access_log_Jul95/modified_access_log_Jul95");
constexpr std::string_view out_path("NASA_access_log_Jul95/stats.txt");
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
    uint64_t total_bytes;
    uint64_t latency;
};
struct ip_endpoints_stats {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
};
struct time_stats {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
};
struct http_stats {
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
    std::array<http_stats, TOT_HTTP_CODES> reqs_per_http_code{};
    std::unordered_map<std::string, ip_endpoints_stats> endpoint_stats{};
    std::unordered_map<uint64_t, time_stats> minute_stats;
    std::vector<uint64_t> latencies;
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
    stream >> discard >> std::ws;
    stream.ignore();
    std::string request_line;
    std::getline(stream, request_line, '\"');
    std::size_t start_index = 0;
    std::size_t end_index = request_line.find(" ");
    if (end_index == std::string::npos){
        return;
    }
    std::string http_type;
    http_type = request_line.substr(start_index, end_index);
    start_index = end_index + 1;
    end_index = request_line.find(" ", end_index + 1);
    if (end_index == std::string::npos){
        return;
    }
    data.url = request_line.substr(start_index, end_index);
    // TODO: check http version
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
    else{
        return;
    }
    stream >> std::ws;
    stream >> data.status_code;
    if (data.status_code >= TOT_HTTP_CODES || data.status_code < 0){
        return;
    }
    stream >> std::ws;
    if (stream.peek() == '-'){
        stream >> discard;
        data.total_bytes = 0;
    }
    else{
        stream >> data.total_bytes;
    }
    stream >> data.latency;
    logs.push_back(data);
}
int main(){
    std::ifstream file(file_path.data());
    Logs logs;
    std::string row;
    std::chrono::steady_clock bm_clock;
    uint64_t file_size = std::filesystem::file_size(file_path);
    uint64_t tot_lines = 0;
    auto start = bm_clock.now();
    while(std::getline(file, row)){
        load_from_row(logs, row);
        tot_lines++;
    }
    auto end = bm_clock.now();
    auto load_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    Global_stats stats;
    start = bm_clock.now();
    for(data_row& row: logs){
        stats.tot_requests++;
        stats.tot_bytes += row.total_bytes;
        stats.tot_latency += row.latency;
        stats.max_latency = std::max(stats.max_latency, static_cast<uint64_t>(row.latency));
        stats.min_latency = std::min(stats.min_latency, static_cast<uint64_t>(row.latency));
        stats.reqs_per_http_code[row.status_code].tot_reqs++;
        stats.reqs_per_http_code[row.status_code].tot_bytes += row.total_bytes;
        stats.reqs_per_http_code[row.status_code].tot_latency += row.latency;
        stats.endpoint_stats[row.name].tot_reqs++;
        stats.endpoint_stats[row.name].tot_bytes += row.total_bytes;
        stats.endpoint_stats[row.name].tot_latency += row.latency;
        uint64_t minute_bucket = row.timestamp / 60;
        stats.minute_stats[minute_bucket].tot_reqs++;
        stats.minute_stats[minute_bucket].tot_bytes += row.total_bytes;
        stats.minute_stats[minute_bucket].tot_latency += row.latency;
        stats.latencies.push_back(row.latency);
    }
    std::sort(stats.latencies.begin(), stats.latencies.end());
    end = bm_clock.now();
    auto stats_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    start = bm_clock.now();
    std::ofstream out_stream(out_path.data());
    out_stream << "logs aggregation results" << std::endl;
    out_stream << "total requests " << stats.tot_requests << std::endl;
    out_stream << "total bytes " << stats.tot_bytes << std::endl;
    out_stream << "average latency " << double(stats.tot_latency) / stats.tot_requests << std::endl;
    out_stream << "max latency " << stats.max_latency << std::endl;
    out_stream << "min latency " << stats.min_latency << std::endl;
    for(int i = 0, size = stats.reqs_per_http_code.size(); i < size; i++){
        if (stats.reqs_per_http_code[i].tot_reqs == 0){
            continue;
        }
        out_stream << "reqs for HTTP code " << i << ":" << stats.reqs_per_http_code[i].tot_reqs << std::endl;
    }
    for(const auto& [key, value]: stats.endpoint_stats){
        out_stream  << "reqs for endpoint " << key << ": total requests " << value.tot_reqs << " total bytes " << value.tot_bytes << " average latency " << double(value.tot_latency) / value.tot_reqs << std::endl;
    }
    for(const auto& [key, value]: stats.minute_stats){
        out_stream << "reqs for minute " << key << ": total requests " << value.tot_reqs << " total bytes " << value.tot_bytes << " average latency " << double(value.tot_latency) / value.tot_reqs << std::endl;
    }
    out_stream << "p50 latency " << stats.latencies[std::round(stats.latencies.size() * 0.5)] << std::endl;
    out_stream << "p95 latency " << stats.latencies[std::round(stats.latencies.size() * 0.95)] << std::endl;
    out_stream << "p99 latency " << stats.latencies[std::round(stats.latencies.size() * 0.99)] << std::endl;
    end = bm_clock.now();
    auto write_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "total lines: " << tot_lines << std::endl;
    std::cout << "load ms: " << load_ms.count() << std::endl;
    std::cout << "GB/s Throughput: " << file_size / (load_ms.count() * 1e9) << std::endl;
    std::cout << "lines per second: " << tot_lines / double(load_ms.count()) << std::endl;
    std::cout << "nanoseconds per line: " << (load_ms.count() * 1e9) / tot_lines << std::endl;
    std::cout << "stats ms: " << stats_ms.count() << std::endl;
    std::cout << "GB/s Throughput: " << file_size / (stats_ms.count() * 1e9) << std::endl;
    std::cout << "lines per second: " << tot_lines / double(stats_ms.count()) << std::endl;
    std::cout << "nanoseconds per line: " << (stats_ms.count() * 1e9) / tot_lines << std::endl;
    std::cout << "write ms: " << write_ms.count() << std::endl;
}