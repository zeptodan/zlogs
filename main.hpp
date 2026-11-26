#pragma once
#include<memory>
#include<string_view>
inline constexpr std::wstring_view file_path(L"NASA_access_log_Jul95/modified_access_log_Jul95");
inline constexpr std::string_view out_path("NASA_access_log_Jul95/stats.txt");
inline constexpr int TOT_HTTP_CODES = 600;
class Memory_map {
    private:
    class Map_impl;
    const char* file_data;
    std::unique_ptr<Map_impl> impl;
    public:
    Memory_map();
    ~Memory_map();
    void map_file();
    const char* get_file_data(){
        return file_data;
    }
};