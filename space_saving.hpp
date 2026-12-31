#include<unordered_map>
#include<list>
#include<string>
#include<iterator>
#include<cstdint>
template<uint32_t total_items = 10>
class Space_saving {
    private:
    struct Entry {
        std::string name;
        uint64_t error = 0;
        Entry(std::string& name, uint64_t error = 0) : name(name), error(error) {}
    };
    struct Bucket {
        uint64_t count = 0;
        std::list<Entry> entry_list;
    };
    using Bucketlist = std::list<Bucket>;
    using Entrylist = std::list<Entry>;
    struct Position {
        typename Bucketlist::iterator bucket;
        typename Entrylist::iterator entry;
    };
    Bucketlist buckets;
    std::unordered_map<std::string, Position> positions;
    uint32_t tot_size;
    public:
    Space_saving(){
        this->tot_size = total_items * 10;
    }
    void insert(const std::string& name){
        auto position_iter = positions.find(name);
        if(position_iter != positions.end()){
            //update
            Position& pos = position_iter->second;
            auto current = pos.bucket;
            auto next = std::next(current);
            if (next == buckets.end() || current->count + 1 != next->count){
                next = buckets.emplace(next);
                next->count = current->count + 1;
            }
            next->entry_list.splice(next->entry_list.begin(), current->entry_list, pos.entry);
            pos.bucket = next;
            if (current->entry_list.empty()){
                buckets.erase(current);
            }
        }
        else if (positions.size() < tot_size){
            //insert
            if (buckets.empty() || buckets.front().count != 1){
                buckets.emplace_front();
                buckets.front().count = 1;
            }
            auto bucket = buckets.begin();
            bucket->entry_list.emplace_front(name);
            positions.emplace(name, Position{bucket, bucket->entry_list.begin()});
        }
        else{
            //insert after removing
            auto current = buckets.begin();
            auto next = std::next(current);
            auto entry_to_erase = current->entry_list.begin();
            positions.erase(entry_to_erase->name);
            entry_to_erase->name = name;
            entry_to_erase->error = current->count;
            if (next == buckets.end() || current->count + 1 != next->count){
                next = buckets.emplace(next);
                next->count = current->count + 1;
            }
            next->entry_list.splice(next->entry_list.begin(), current->entry_list, entry_to_erase);
            positions.emplace(name, Position{next, entry_to_erase});
            if (current->entry_list.empty()){
                buckets.erase(current);
            }
        }
    }
    const Bucketlist& getlist() const {
        return buckets;
    }
    Space_saving& operator+=(const Space_saving& ss){

    }
};