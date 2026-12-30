#include<iostream>
#include<cmath>
#include<stdexcept>
#include"ddsketch.hpp"
DDsketch::DDsketch(float alpha){
    this->alpha = alpha;
    gamma = (1.0 + alpha) / (1.0 - alpha);
}
void DDsketch::insert(int value){
    size_t bucket = std::ceil(std::log(value) / std::log(gamma));
    if (bucket >= buckets.size()) {
        buckets.resize(bucket + 1, 0);
    }
    buckets[bucket]++;
}
double DDsketch::get_percentile(float percentile){
    int tot_values = 0;
    for (const int value: buckets){
        tot_values += value;
    }
    if (tot_values == 0)
        throw std::runtime_error("No values inserted");
    int required = std::ceil(tot_values * percentile);
    int sub_total = 0;
    size_t i = 0;
    for (; i < buckets.size(); i++){
        sub_total += buckets[i];
        if (sub_total >= required){
            break;
        }
    }
    return (2.0 * std::pow(gamma, i)) /  (gamma + 1.0);
}
DDsketch& DDsketch::operator+=(const DDsketch& sketch){
    if (buckets.size() < sketch.buckets.size()){
        buckets.resize(sketch.buckets.size());
    }
    for (size_t i = 0; i < sketch.buckets.size(); i++){
        buckets[i] += sketch.buckets[i];
    }
    return *this;
}