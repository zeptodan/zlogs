#include<iostream>
#include<sys/mman.h>
#include<fcntl.h>
#include<unistd.h>
#include<string>
#include"main.hpp"
class Memory_map::Map_impl {
    private:
    void* file_data;
    int fd;
    public:
    const char* linux_map(size_t len){
        std::string tmp = std::filesystem::path(file_path).string();
        fd = open(tmp.data(), O_RDONLY);
        if (fd == -1){
            throw std::runtime_error("failed to open file");
        }
        file_data = mmap(0,len, PROT_READ, MAP_PRIVATE, fd, 0);
        return static_cast<const char*>(file_data);
    }
    void linux_unmap(size_t len){
        munmap(file_data, len);
    }
    ~Map_impl(){
        close(fd);
    }
};
Memory_map::Memory_map() : len(std::filesystem::file_size(file_path)), impl(std::make_unique<Map_impl>()) {}
void Memory_map::map_file(){
    data_view = std::string_view(impl->linux_map(len),len);
}
Memory_map::~Memory_map(){
    impl->linux_unmap(len);
}
time_t make_time(std::tm& tm){
    return mktime(&tm);
}