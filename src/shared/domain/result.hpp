#pragma once

#include <expected>
#include <string>

namespace musicdna {

struct Error {
    std::string code;
    std::string message;
};

template <typename T>
using Result = std::expected<T, Error>;

}  // namespace musicdna
