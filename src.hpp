#ifndef SRC_HPP
#define SRC_HPP

#include <string>
#include <vector>
#include <set>

class Location {
public:
    virtual std::string show() const = 0;
    virtual int getId() const = 0;
};

class Register : public Location {
private:
    int id_;
public:
    Register(int regId) : id_(regId) {}
    virtual std::string show() const { return std::string("reg") + std::to_string(id_); }
    virtual int getId() const { return id_; }
};

class StackSlot : public Location {
public:
    StackSlot() {}
    virtual std::string show() const { return std::string("stack"); }
    virtual int getId() const { return -1; }
};

struct LiveInterval {
    int startpoint;
    int endpoint;
    Location* location = nullptr;
};

class LinearScanRegisterAllocator {
private:
    struct ActiveNode { int endpoint; int index; };
    struct ActiveCmp { bool operator()(const ActiveNode& a, const ActiveNode& b) const { return a.endpoint < b.endpoint; } };

    int reg_num_;
    std::vector<int> never_used_stack_;
    std::vector<int> freed_stack_;
    std::set<ActiveNode, ActiveCmp> active_;

    bool has_free_reg() const { return !freed_stack_.empty() || !never_used_stack_.empty(); }
    int acquire_free_reg() {
        if (!freed_stack_.empty()) { int id = freed_stack_.back(); freed_stack_.pop_back(); return id; }
        int id = never_used_stack_.back(); never_used_stack_.pop_back(); return id;
    }

    void expireOldIntervals(std::vector<LiveInterval>& intervalList, LiveInterval& i) {
        while (!active_.empty()) {
            auto it = active_.begin();
            if (it->endpoint < i.startpoint) {
                int idx = it->index;
                if (intervalList[idx].location) {
                    int rid = intervalList[idx].location->getId();
                    if (rid >= 0) { freed_stack_.push_back(rid); }
                }
                active_.erase(it);
            } else { break; }
        }
    }

    void spillAtInterval(std::vector<LiveInterval>& intervalList, int current_index) {
        LiveInterval& i = intervalList[current_index];
        if (!active_.empty()) {
            auto it_last = active_.end(); --it_last;
            const ActiveNode& last = *it_last;
            if (last.endpoint > i.endpoint) {
                int victim_idx = last.index;
                int rid = -1;
                if (intervalList[victim_idx].location) { rid = intervalList[victim_idx].location->getId(); }
                intervalList[victim_idx].location = new StackSlot();
                active_.erase(it_last);
                if (rid >= 0) { i.location = new Register(rid); active_.insert(ActiveNode{i.endpoint, current_index}); }
                else { i.location = new StackSlot(); }
                return;
            }
        }
        i.location = new StackSlot();
    }

public:
    LinearScanRegisterAllocator(int regNum) : reg_num_(regNum) {
        for (int id = reg_num_ - 1; id >= 0; --id) never_used_stack_.push_back(id);
    }

    void linearScanRegisterAllocate(std::vector<LiveInterval>& intervalList) {
        active_.clear();
        for (int idx = 0; idx < (int)intervalList.size(); ++idx) {
            LiveInterval& cur = intervalList[idx];
            expireOldIntervals(intervalList, cur);
            if (has_free_reg()) {
                int rid = acquire_free_reg();
                cur.location = new Register(rid);
                active_.insert(ActiveNode{cur.endpoint, idx});
            } else {
                spillAtInterval(intervalList, idx);
            }
        }
    }
};

#endif // SRC_HPP
