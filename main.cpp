#include<iostream>
#include<algorithm>
#include<fstream>
#include<unordered_map>
#include<vector>
#include<cmath>
#include<array>
#include<string>
#include<sstream>
#include<iomanip>
#include<cstdint>
#include<chrono>
#include<optional>
#include<cstring>
#include<charconv>
#include<thread>
#include<functional>
#include"main.hpp"
#include"ddsketch.hpp"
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
    ip_endpoints_stats& operator+=(const ip_endpoints_stats& stats){
        tot_reqs += stats.tot_reqs;
        tot_bytes += stats.tot_bytes;
        tot_latency += stats.tot_latency;
        return *this;
    }
};
struct time_stats {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
    time_stats& operator+=(const time_stats& stats){
        tot_reqs += stats.tot_reqs;
        tot_bytes += stats.tot_bytes;
        tot_latency += stats.tot_latency;
        return *this;
    }
};
struct http_stats {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
    http_stats& operator+=(const http_stats& stats){
        tot_reqs += stats.tot_reqs;
        tot_bytes += stats.tot_bytes;
        tot_latency += stats.tot_latency;
        return *this;
    }
};
struct url_stats {
    uint64_t tot_reqs = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_errors = 0;
    url_stats& operator+=(const url_stats& stats){
        tot_reqs += stats.tot_reqs;
        tot_bytes += stats.tot_bytes;
        tot_errors += stats.tot_errors;
        return *this;
    }
    // ddsketch for latency? and bytes?
    //hyperloglog for unique ips?
};
struct Http_error_stats {
    uint64_t tot_client_reqs = 0;
    uint64_t tot_server_reqs = 0;
    DDsketch client_ddsketch{};
    DDsketch server_ddsketch{};
    Http_error_stats& operator+=(const Http_error_stats& stats){
        tot_client_reqs += stats.tot_client_reqs;
        tot_server_reqs += stats.tot_server_reqs;
        client_ddsketch += stats.client_ddsketch;
        server_ddsketch += stats.server_ddsketch;
        return *this;
    }
    //hyperloglog for both
    //space saving for both
};
struct Global_stats {
    uint64_t tot_requests = 0;
    uint64_t tot_bytes = 0;
    uint64_t tot_latency = 0;
    uint64_t max_latency = 0;
    uint64_t min_latency = UINT64_MAX;
    DDsketch sketch{};
    std::array<http_stats, TOT_HTTP_CODES> http_stats{};
    Http_error_stats http_error_stats{};
    std::unordered_map<std::string, ip_endpoints_stats> endpoint_stats{};
    std::unordered_map<std::string, url_stats> url_endpoint_stats{};
    std::unordered_map<uint64_t, time_stats> minute_stats;
    //hyperloglog
    //space saving
    //min count
    Global_stats& operator+=(const Global_stats& stats){
        tot_requests += stats.tot_requests;
        tot_bytes += stats.tot_bytes;
        tot_latency += stats.tot_latency;
        max_latency = std::max(max_latency, stats.max_latency);
        min_latency = std::min(min_latency, stats.min_latency);
        sketch += stats.sketch;
        http_error_stats += stats.http_error_stats;
        for(int i = 0; i < TOT_HTTP_CODES; i++){
            http_stats[i] += stats.http_stats[i];
        }
        for (const auto& [key, value] : stats.url_endpoint_stats){
            url_endpoint_stats[key] += value;
        }
        for (const auto& [key, value] : stats.endpoint_stats){
            endpoint_stats[key] += value;
        }
        for (const auto& [key, value] : stats.minute_stats){
            minute_stats[key] += value;
        }
        return *this;
    }
};
namespace Year_cache {
    thread_local std::vector<int> leap_years;
}
inline int is_leap(int year){
    size_t index = year - 1970;
    for(size_t i = Year_cache::leap_years.size(); i <= index; i++){
        int prev = i > 0 ? Year_cache::leap_years[i - 1] : 0;
        Year_cache::leap_years.push_back(((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) + prev);
    }
    return Year_cache::leap_years[index];
}
time_t make_time(std::tm& tm){
    int year = tm.tm_year + 1900;
    int64_t days = 0;
    days += 365 * (year - 1970) + is_leap(year);
    constexpr int month_days[] = {
        31,  // January
        59,  // February
        90,  // March
        120, // April
        151, // May
        181, // June
        212, // July
        243, // August
        273, // September
        304, // October
        334, // November
        365  // December
    };
    if (tm.tm_mon > 0){
        days += month_days[tm.tm_mon - 1];
    }
    if (tm.tm_mon > 1 && year > 1970){
        days += is_leap(year) - is_leap(year - 1);
    }
    days += tm.tm_mday - 1;
    return days * 86400 + tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec;
}
std::optional<data_row> load_row(const char* row){
    data_row data;
    char buffer[100];
    sscanf(row, "%99s", buffer);
    data.name = buffer;
    row += strcspn(row, "[") + 1;
    std::tm tm{};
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
    tm.tm_year -= 1900;
    tm.tm_isdst = -1;
    data.timestamp = make_time(tm);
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
std::optional<data_row> load_row(std::string_view row){
    data_row data{};
    std::string discard;
    size_t index = row.find(' ');
    data.name = row.substr(0, index);
    index = row.find('[');
    row.remove_prefix(index + 1);
    std::tm tm{};
    std::from_chars(row.data(), row.data() + 2, tm.tm_mday);
    std::string_view month = row.substr(3,3);
    std::from_chars(row.data() + 7, row.data() + 11, tm.tm_year);
    std::from_chars(row.data() + 12, row.data() + 14, tm.tm_hour);
    std::from_chars(row.data() + 15, row.data() + 17, tm.tm_min);
    std::from_chars(row.data() + 18, row.data() + 20, tm.tm_sec);
    const std::string_view months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    for (int i = 0; i < 12; i++){
        if(month == months[i]){
            tm.tm_mon = i;
            break;
        }
    }
    tm.tm_year -= 1900;
    tm.tm_isdst = -1;
    data.timestamp = make_time(tm);
    data.timestamp += 3600 * 4;
    index = row.find('\"');
    row.remove_prefix(index + 1);
    index = row.find(' ');
    std::string_view buffer = row.substr(0, index);
    if (buffer == "GET"){
        data.type = request_type::GET;
    }
    else if (buffer == "POST"){
        data.type = request_type::POST;
    }
    else if (buffer == "PUT"){
        data.type = request_type::PUT;
    }
    else if (buffer == "DELETE"){
        data.type = request_type::DEL;
    }
    else{
        return std::nullopt;
    }
    row.remove_prefix(index + 1);
    index = row.find(' ');
    data.url = row.substr(0, index);
    row.remove_prefix(index + 1);
    index = row.find('\"');
    index = std::max(index, 8ULL);
    std::string_view http = row.substr(index - 8, 8);
    if (http != "HTTP/1.0"){
        return std::nullopt;
    }
    row.remove_prefix(index + 2);
    index = row.find(' ');
    std::from_chars(row.data(), row.data() + index, data.status_code);
    row.remove_prefix(index + 1);
    index = row.find(' ');
    std::from_chars(row.data(), row.data() + index, data.total_bytes);
    row.remove_prefix(index + 1);
    index = row.find('\n');
    std::from_chars(row.data(), row.data() + index, data.latency);
    return data;
}
void process_data(data_row& row, Global_stats& stats){
        stats.tot_requests++;
        stats.tot_bytes += row.total_bytes;
        stats.tot_latency += row.latency;
        stats.max_latency = std::max(stats.max_latency, row.latency);
        stats.min_latency = std::min(stats.min_latency, row.latency);
        stats.http_stats[row.status_code].tot_reqs++;
        stats.http_stats[row.status_code].tot_bytes += row.total_bytes;
        stats.http_stats[row.status_code].tot_latency += row.latency;
        stats.endpoint_stats[row.name].tot_reqs++;
        stats.endpoint_stats[row.name].tot_bytes += row.total_bytes;
        stats.endpoint_stats[row.name].tot_latency += row.latency;
        uint64_t minute_bucket = row.timestamp / 60;
        stats.minute_stats[minute_bucket].tot_reqs++;
        stats.minute_stats[minute_bucket].tot_bytes += row.total_bytes;
        stats.minute_stats[minute_bucket].tot_latency += row.latency;
        stats.url_endpoint_stats[row.url].tot_reqs++;
        stats.url_endpoint_stats[row.url].tot_bytes += row.total_bytes;
        if (row.status_code >= 400) 
            stats.url_endpoint_stats[row.url].tot_errors++;
        if (row.status_code >= 500){
            stats.http_error_stats.tot_server_reqs++;
            stats.http_error_stats.server_ddsketch.insert(row.latency);
        }
        else if (row.status_code >= 400){
            stats.http_error_stats.tot_client_reqs++;
            stats.http_error_stats.client_ddsketch.insert(row.latency);
        }
        stats.sketch.insert(row.latency);
}
void write_to_file(Global_stats& stats){
    std::ofstream out_stream(out_path.data());
    out_stream << "logs aggregation results" << std::endl;
    out_stream << "total requests " << stats.tot_requests << std::endl;
    out_stream << "total bytes " << stats.tot_bytes << std::endl;
    out_stream << "average latency " << double(stats.tot_latency) / stats.tot_requests << std::endl;
    out_stream << "max latency " << stats.max_latency << std::endl;
    out_stream << "min latency " << stats.min_latency << std::endl;
    out_stream << "reqs for HTTP codes" << std::endl;
    for(int i = 0, size = stats.http_stats.size(); i < size; i++){
        if (stats.http_stats[i].tot_reqs == 0){
            continue;
        }
        out_stream << i << "," << stats.http_stats[i].tot_reqs << std::endl;
    }
    out_stream << "reqs for endpoints" << std::endl;
    out_stream << "endpoint, total requests, total bytes, average latency" << std::endl;
    for(const auto& [key, value]: stats.endpoint_stats){
        out_stream << key << "," << value.tot_reqs << "," << value.tot_bytes << "," << double(value.tot_latency) / value.tot_reqs << std::endl;
    }
    out_stream << "reqs for minutes" << std::endl;
    out_stream << "minute, total requests, total bytes, average latency" << std::endl;
    for(const auto& [key, value]: stats.minute_stats){
        out_stream << key << "," << value.tot_reqs << "," << value.tot_bytes << "," << double(value.tot_latency) / value.tot_reqs << std::endl;
    }
    out_stream << "reqs for urls" << std::endl;
    out_stream << "url endpoint, total requests, total bytes, total errors" << std::endl;
    for(const auto& [key, value]: stats.url_endpoint_stats){
        out_stream << key << "," << value.tot_reqs << "," << value.tot_bytes << "," << value.tot_errors << std::endl;
    }
    out_stream << "reqs for errors" << std::endl;
    out_stream << "total 4xx errors: " << stats.http_error_stats.tot_client_reqs << std::endl;
    out_stream << "total 5xx errors: " << stats.http_error_stats.tot_server_reqs << std::endl;
    out_stream << "p50 for 4xx errors: " << stats.http_error_stats.client_ddsketch.get_percentile(0.5) << std::endl;
    out_stream << "p50 for 5xx errors: " << stats.http_error_stats.server_ddsketch.get_percentile(0.5) << std::endl;
    out_stream << "p50 latency " << stats.sketch.get_percentile(0.5) << std::endl;
    out_stream << "p95 latency " << stats.sketch.get_percentile(0.95) << std::endl;
    out_stream << "p99 latency " << stats.sketch.get_percentile(0.99) << std::endl;
}
bool getline_from_map(std::string_view data_view, size_t& cur_pos, const char*& row){
    row = data_view.data() + cur_pos;
    size_t pos = data_view.find('\n', cur_pos);
    if(pos == std::string_view::npos){
        return false;
    }
    cur_pos = pos + 1;
    return true;
}
void threaded_load(std::string_view data_view,size_t start, size_t end,Global_stats& stats){
    const char* row = nullptr;
    std::string_view row_view;
    if (start != 0){
        start = data_view.find('\n',start) + 1;
    }
    while(start <= end && getline_from_map(data_view, start, row)){
        row_view = std::string_view(row,start);
        auto data = load_row(row_view);
        if (data.has_value()){
            process_data(data.value(), stats);
        }
    }
}
int main(int argc, char* argv[]){
    std::chrono::steady_clock bm_clock;
    size_t file_size = std::filesystem::file_size(file_path);
    if (file_size <= 0){
        std::cout << "file size error" << std::endl;
        return 1;
    }
    Global_stats stats;
    Memory_map mem_map;
    mem_map.map_file();
    std::string_view data_view = mem_map.get_data_view();
    int tot_threads = std::thread::hardware_concurrency();
    if (tot_threads == 0){
        tot_threads = 2;
    }
    if (argc != 2 || strcmp(argv[1], "threaded") != 0){
        tot_threads = 1;
    }
    std::vector<std::thread> threads;
    std::vector<Global_stats> thread_stats;
    threads.reserve(tot_threads - 1);
    thread_stats.reserve(tot_threads - 1);
    std::thread thread;
    size_t thread_size = file_size / tot_threads;
    for (int i = 0; i < tot_threads - 1; i++){
        size_t start = thread_size * i;
        size_t end = thread_size * (i + 1);
        thread_stats.push_back({});
        thread = std::thread(threaded_load, data_view, start, end, std::ref(thread_stats[i]));
        threads.push_back(std::move(thread));
    }
    size_t start_pos = thread_size * (tot_threads - 1);
    size_t end_pos = file_size;
    auto start = bm_clock.now();
    threaded_load(data_view, start_pos, end_pos, std::ref(stats));
    for (unsigned int i = 0; i < threads.size(); i++){
        threads[i].join();
        stats += thread_stats[i];
    }
    auto end = bm_clock.now();
    auto aggregate_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    write_to_file(stats);
    std::cout << "total threads: " << tot_threads << std::endl;
    std::cout << "total lines: " << stats.tot_requests << std::endl;
    std::cout << "load ms: " << aggregate_ms.count() << std::endl;
    std::cout << "GB/s Throughput: " << file_size / (aggregate_ms.count() * 1e6) << std::endl;
    std::cout << "lines per second: " << (stats.tot_requests * 1e3) / double(aggregate_ms.count()) << std::endl;
    std::cout << "nanoseconds per line: " << (aggregate_ms.count() * 1e6) / stats.tot_requests << std::endl;
}