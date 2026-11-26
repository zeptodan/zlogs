#pragma once
#include<memory>
#include<string_view>
#include<ctime>
#include<filesystem>
#include<cstddef>
inline constexpr std::wstring_view file_path(L"NASA_access_log_Jul95/modified_access_log_Jul95");
inline constexpr std::string_view out_path("NASA_access_log_Jul95/stats.txt");
inline constexpr int TOT_HTTP_CODES = 600;
class Memory_map {
    private:
    class Map_impl;
    std::string_view data_view;
    size_t len;
    std::unique_ptr<Map_impl> impl;
    public:
    Memory_map();
    ~Memory_map();
    void map_file();
    inline std::string_view get_data_view(){
        return data_view;
    }
};
time_t make_time(std::tm&);