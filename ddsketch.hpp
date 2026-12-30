#include<vector>
class DDsketch{
    public:
    float alpha;
    float gamma;
    std::vector<int> buckets;
    DDsketch(float alpha = 0.01);
    void insert(int value);
    double get_percentile(float percentile);
    DDsketch& operator+=(const DDsketch& sketch);
    private:
};