#include<string>
#include<random>
#include<fstream>
constexpr std::string_view read_file_path("NASA_access_log_Jul95/access_log_Jul95");
constexpr std::string_view write_file_path("NASA_access_log_Jul95/modified_access_log_Jul95");
constexpr float mu = 3.912;
constexpr float std_dev = 0.8;
int main(){
    std::ifstream read_file(read_file_path.data());
    std::ofstream write_file(write_file_path.data());
    std::string line;
    std::random_device dev;
    std::mt19937 gen(dev());
    std::lognormal_distribution<double> dist(mu,std_dev);
    while(std::getline(read_file, line)){
        line += " " + std::to_string(static_cast<int>(std::round(1000 * dist(gen)))) + "\n";
        write_file << line;
    }
    return 0;
}