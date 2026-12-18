#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
#include "node.hpp"

namespace lf {

// Лекция 8, слайды 19–22, 43 и 45. Один писатель, несколько читателей.
template<typename T>
class LockFreeVersionedStack {
public:
    typedef Node<T>* NodePtr;
    typedef std::atomic<NodePtr> AtomicNodePtr;
    typedef std::atomic_uint AtomicVersion;

    LockFreeVersionedStack(std::size_t readers_num) {
        stop_flag_.store(false);
        subscribers_ = new AtomicVersion[readers_num];
        subs_num_ = readers_num;
        for (std::size_t i = 0; i < readers_num; ++i) {
            subscribers_[i].store(0);
        }
    }

    ~LockFreeVersionedStack() {
        while (pop()) {}
        for (auto& node : trash_) {
            delete node;
        }
        delete[] subscribers_;
    }

    bool subscribe(const unsigned int& id, NodePtr& stack_ptr) {
        auto& sub = subscribers_[id];
        // Ждём, пока номер версии изменится.
        while (sub.load(std::memory_order_relaxed) == stack_.version.load(std::memory_order_relaxed)) {
            if (stop_flag_) return false;
        }

        auto readed_version = sub.load();
        while (!sub.compare_exchange_strong(readed_version, stack_.version)) {
            if (stop_flag_) return false;
        }

        // Сначала регистрируем версию, затем получаем вершину.
        stack_ptr = stack_.head.load();
        return true;
    }

    void unsubscribe(const unsigned int& id) {
        subscribers_[id].store(0);
    }

    void push(T value) {
        NodePtr new_node = new Node<T>;
        new_node->data = std::move(value);
        new_node->next = stack_.head.load();
        new_node->version = stack_.version.load() + 1;

        stack_.head.store(new_node);
        ++stack_.version;
    }

    bool pop() {
        NodePtr old_node = stack_.head.load();
        if (old_node == nullptr) return false;

        NodePtr new_first_node = old_node->next;
        if (new_first_node != nullptr) {
            new_first_node->version = stack_.version.load() + 1;
        }

        stack_.head.store(new_first_node);
        ++stack_.version;
        update_trash(old_node);
        return true;
    }

    void stop() {
        stop_flag_.store(true);
    }

    bool is_stopped() {
        return stop_flag_.load();
    }

    unsigned int last_version() {
        return stack_.version.load();
    }

private:
    // Только писатель освобождает снятые со стека узлы.
    void update_trash(NodePtr old_node) {
        trash_.push_back(old_node);

        std::uint64_t min_version = std::numeric_limits<std::uint64_t>::max();
        for (std::size_t i = 0; i < subs_num_; ++i) {
            auto version = subscribers_[i].load();
            if (version == 0) continue;
            min_version = std::min<std::uint64_t>(min_version, version);
        }

        for (std::size_t i = 0; i < trash_.size();) {
            if (trash_[i]->version < min_version) {
                delete trash_[i];
                trash_.erase(trash_.begin() + i);
            } else {
                ++i;
            }
        }
    }

    struct VersionedHead {
        AtomicVersion version;
        AtomicNodePtr head;
    };

    VersionedHead stack_{};
    AtomicVersion* subscribers_;
    std::size_t subs_num_;
    std::vector<NodePtr> trash_;
    std::atomic_bool stop_flag_;
};

}
