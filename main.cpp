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
#include<optional>
#include<limits>
#include<cstring>
#include<windows.h>
constexpr std::wstring_view file_path(L"NASA_access_log_Jul95/modified_access_log_Jul95");
constexpr std::string_view out_path("NASA_access_log_Jul95/stats.txt");
constexpr int TOT_HTTP_CODES = 600;
enum class request_type {
    GET,
    POST,
    PUT,
    DEL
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
std::optional<data_row> load_row(const char* row){
    data_row data;
    char buffer[100];
    sscanf(row, "%99s", buffer);
    data.name = buffer;
    row += strcspn(row, "[") + 1;
    std::tm tm;
    char month[4];
    sscanf(row, "%d/%3s/%d:%d:%d:%d", &tm.tm_mday, month, &tm.tm_year, &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
    const char* months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    for (int i = 0; i < 12; i++){
        if(strcmp(month,months[i]) == 0){
            tm.tm_mon = i;
            break;
        }
    }
    data.timestamp = _mkgmtime(&tm);
    data.timestamp += 3600 * 4;
    row += strcspn(row, "\"") + 1;
    sscanf(row,"%99s", buffer);
    if (strcmp(buffer, "GET") == 0){
        data.type = request_type::GET;
    }
    else if (strcmp(buffer, "POST") == 0){
        data.type = request_type::POST;
    }
    else if (strcmp(buffer, "PUT") == 0){
        data.type = request_type::PUT;
    }
    else if (strcmp(buffer, "DELETE") == 0){
        data.type = request_type::DEL;
    }
    else{
        return std::nullopt;
    }
    sscanf(row, "%*s%99s", buffer);
    data.url = buffer;
    row += strcspn(row, "\"") + 2;
    sscanf(row, "%d%s%lld", &data.status_code, buffer, &data.latency);
    if (data.status_code >= 600 || data.status_code < 0){
        return std::nullopt;
    }
    if (buffer[0] == '-'){
        data.total_bytes = 0;
    }
    else{
        data.total_bytes = atoi(buffer);
    }
    return data;
}
std::optional<data_row> load_row(std::string& row){
    data_row data;
    std::istringstream stream(row);
    std::string discard;
    stream >> data.name >> discard >> discard;
    std::tm tm;
    stream >> std::get_time(&tm, "[%d/%b/%Y:%H:%M:%S ") >> discard >> std::ws;
    data.timestamp = _mkgmtime(&tm);
    data.timestamp += 3600 * 4;
    stream.ignore();
    std::string request_line;
    std::getline(stream, request_line, '\"');
    std::size_t start_index = 0;
    std::size_t end_index = request_line.find(" ");
    if (end_index == std::string::npos){
        return std::nullopt;
    }
    std::string http_type;
    http_type = request_line.substr(start_index, end_index);
    start_index = end_index + 1;
    end_index = request_line.find(" ", end_index + 1);
    if (end_index == std::string::npos){
        return std::nullopt;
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
        data.type = request_type::DEL;
    }
    else{
        return std::nullopt;
    }
    stream >> std::ws;
    stream >> data.status_code;
    if (data.status_code >= TOT_HTTP_CODES || data.status_code < 0){
        return std::nullopt;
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
    return data;
}
void process_data(data_row& row, Global_stats& stats){
        stats.tot_requests++;
        stats.tot_bytes += row.total_bytes;
        stats.tot_latency += row.latency;
        stats.max_latency = std::max(stats.max_latency, row.latency);
        stats.min_latency = std::min(stats.min_latency, row.latency);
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
void write_to_file(Global_stats& stats){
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
}
bool getline_from_map(std::string_view data_view, size_t& cur_pos, const char*& row){
    size_t pos = data_view.find("\n", cur_pos);
    if(pos == std::string_view::npos){
        return false;
    }
    row = data_view.data() + pos + 1;
    cur_pos = pos + 1;
    return true;
}
int main(){
    std::chrono::steady_clock bm_clock;
    uint64_t file_size = std::filesystem::file_size(file_path);
    if (file_size <= 0){
        std::cout << "file size error" << std::endl;
        return 1;
    }
    Global_stats stats;
    HANDLE file_handle = CreateFileW(file_path.data(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == INVALID_HANDLE_VALUE){
        std::cout << "Invalid handle value error:" << GetLastError() << std::endl;
        return 1;
    }
    //CreateFileMappingW
    HANDLE file_map_handle = CreateFileMappingW(file_handle, NULL, PAGE_READONLY, 0, 0, NULL);
    //MapViewOfFile
    if (file_map_handle == NULL){
        std::cout << "failed to create mapping error: " << GetLastError() << std::endl;
        return 1;
    }
    const char* file_data = static_cast<const char*>(MapViewOfFile(file_map_handle, FILE_MAP_READ, 0, 0, 0));
    std::string_view data_view(file_data, file_size);
    size_t pos = 0;
    const char* row = data_view.data();
    auto start = bm_clock.now();
    do{
        auto data = load_row(row);
        if (data.has_value()){
            process_data(data.value(), stats);
        }
    }while(getline_from_map(data_view, pos, row));
    std::sort(stats.latencies.begin(), stats.latencies.end());
    auto end = bm_clock.now();
    auto aggregate_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    start = bm_clock.now();
    write_to_file(stats);
    end = bm_clock.now();
    auto write_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "total lines: " << stats.tot_requests << std::endl;
    std::cout << "load ms: " << aggregate_ms.count() << std::endl;
    std::cout << "GB/s Throughput: " << file_size / (aggregate_ms.count() * 1e6) << std::endl;
    std::cout << "lines per second: " << (stats.tot_requests * 1e3) / double(aggregate_ms.count()) << std::endl;
    std::cout << "nanoseconds per line: " << (aggregate_ms.count() * 1e6) / stats.tot_requests << std::endl;
    std::cout << "write ms: " << write_ms.count() << std::endl;
    UnmapViewOfFile(file_data);
    CloseHandle(file_map_handle);
    CloseHandle(file_handle);
}