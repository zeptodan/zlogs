#include<array>
#include<cstdint>
#include<cmath>
template<unsigned p = 14>
class Hyperloglog {
    private:
    static constexpr int size = 1 << p;
    std::array<int, size> buckets;
    public:
    void insert(uint64_t hash){
        uint64_t index = hash >> (64 - p);
        uint64_t remaining = (hash << p) | (1ULL << (p - 1));
        uint8_t rank = __builtin_clzll(remaining) + 1;
        buckets[index] = std::max(buckets[index], rank);
    }
    Hyperloglog& operator+=(const Hyperloglog& hll){
        for (int i = 0; i < hll.buckets.size(); i++){
            buckets[i] = std::max(buckets[i], hll.buckets[i]);
        }
    }
    double estimate(){
        double sum = 0;
        int empty = 0;
        for (int rank : buckets){
            sum += std::pow(2, -rank);
            if (rank == 0){
                empty++;
            }
        }
        constexpr double alpha = 0.7213 / (1 + (1.079 / m))
        double est = alpha * size * size / sum;
        if (est <= 2.5 * size && empty > 0){
            est = m * std::log(m / empty);
        }
        return est;
    }
};