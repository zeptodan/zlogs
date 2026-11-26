#include<iostream>
#include<windows.h>
#include"main.hpp"
class Memory_map::Map_impl {
    private:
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
    return static_cast<const char*>(MapViewOfFile(file_map_handle, FILE_MAP_READ, 0, 0, 0));
    }
    ~Map_impl(){
        CloseHandle(file_map_handle);
        CloseHandle(file_handle);
    }
};
Memory_map::Memory_map() : impl(std::make_unique<Map_impl>()) {}
void Memory_map::map_file(){
    file_data = impl->win_map();
}
Memory_map::~Memory_map(){
    UnmapViewOfFile(file_data);
}