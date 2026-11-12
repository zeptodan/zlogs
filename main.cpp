#include<iostream>
#include<fstream>
#include<vector>
#include<string>
#include<sstream>
#include<ctime>
#include<iomanip>
constexpr std::string_view file_path("NASA_access_log_Jul95/modified_access_log_Jul95");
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
    std::cout << logs[0].name << "\n" << logs[0].latency;
}