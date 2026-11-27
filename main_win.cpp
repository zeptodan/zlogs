#include<iostream>
#include<windows.h>
#include"main.hpp"
class Memory_map::Map_impl {
    private:
    const char* file_data;
    HANDLE file_handle;
    HANDLE file_map_handle;
    public:
    const char* win_map(){
    file_handle = CreateFileW(file_path.data(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == INVALID_HANDLE_VALUE){
        std::cout << "Invalid handle value error:" << GetLastError() << std::endl;
        return nullptr;
    }
    //CreateFileMappingW
    file_map_handle = CreateFileMappingW(file_handle, NULL, PAGE_READONLY, 0, 0, NULL);
    //MapViewOfFile
    if (file_map_handle == NULL){
        std::cout << "failed to create mapping error: " << GetLastError() << std::endl;
        return nullptr;
    }
    file_data = static_cast<const char*>(MapViewOfFile(file_map_handle, FILE_MAP_READ, 0, 0, 0));
    return file_data;
    }
    
    ~Map_impl(){
        UnmapViewOfFile(file_data);
        CloseHandle(file_map_handle);
        CloseHandle(file_handle);
    }
};
Memory_map::Memory_map() : len(std::filesystem::file_size(file_path)), impl(std::make_unique<Map_impl>()) {}
void Memory_map::map_file(){
    const char* file_data = impl->win_map();
    data_view = std::string_view(file_data, len);
}
Memory_map::~Memory_map() = default;
time_t make_time(std::tm& tm){
    return _mkgmtime(&tm);
}