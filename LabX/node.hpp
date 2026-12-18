#pragma once

#include <cstdint>

namespace lf {

template<typename T>
struct Node {
    typedef Node<T>* NodePtr;

    T data;
    NodePtr next;
    std::uint64_t version;
};

}
