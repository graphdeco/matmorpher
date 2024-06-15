#pragma once

#include <memory>
#include <iostream>

#ifndef ERROR
#define ERROR(msg) \
    std::cerr << msg << std::endl << std::flush; \
    throw std::runtime_error(msg);
#endif

#ifndef ASSERT
#define ASSERT(cond,msg) \
    if(!cond) { \
        std::cerr << msg << std::endl << std::flush; \
        throw std::runtime_error(msg); \
    }
#endif

template<typename T>
using SPtr = std::shared_ptr<T>;

template<typename T>
using UPtr = std::unique_ptr<T>;