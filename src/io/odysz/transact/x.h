#pragma once

#include "../anson.h"

namespace anson {

/**
 * java type: io.odysz.transact.x.TransException, which is not an IJsonable.
 */
class TransException : public std::logic_error {
public:
    TransException(const string& m) : logic_error(m) {}

    template <typename... Args>
    TransException(std::format_string<Args...> fmt, Args&&... args)
        : logic_error(std::format(fmt, std::forward<Args>(args)...)) {}
};

class SsException : public IJsonable, public std::logic_error {
};

}
