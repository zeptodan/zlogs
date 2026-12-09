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
double DDsketch::get_percentile(float percentile){
    int tot_values = 0;
    for (const int value: buckets){
        tot_values += value;
    }
    int required = tot_values * percentile;
    int sub_total = 0;
    int i = 0;
    for (; i < buckets.size(); i++){
        sub_total += buckets[i];
        if (sub_total >= required){
            break;
        }
    }
    return (2 * std::pow(gamma, i)) /  (gamma + 1);
}