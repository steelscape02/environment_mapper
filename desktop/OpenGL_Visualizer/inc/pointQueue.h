#pragma once
#include <glm/glm.hpp>
#include <mutex>
#include <vector>

class PointQueue {
public:
    void push(const glm::vec3& p) {
        std::lock_guard<std::mutex> lk(m_);
        incoming_.push_back(p);
    }
    void drain(std::vector<glm::vec3>& out) {
        std::lock_guard<std::mutex> lk(m_);
        out.insert(out.end(), incoming_.begin(), incoming_.end());
        incoming_.clear();
    }
private:
    std::mutex m_;
    std::vector<glm::vec3> incoming_;
};