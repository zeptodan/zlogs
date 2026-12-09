#include<cmath>
#include"ddsketch.hpp"
DDsketch::DDsketch(float alpha){
    this->alpha = alpha;
    gamma = (1 + alpha) / (1 - alpha);
}
void DDsketch::insert(int value){
    int bucket = std::log(value) / std::log(gamma);
    if(buckets.size() < bucket){
        for(int i = buckets.size(); i < bucket; i++){
            buckets.push_back(0);
        }
    }
    buckets[bucket]++;
}