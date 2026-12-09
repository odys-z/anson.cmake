#pragma once

#include "../anserializer.h"
#include "../transact/x.h"

namespace anson {

class SemanticException : public TransException, public IJsonable {
public:
    inline static const string _type_ = "io.odysz.semantics.x.SemanticException";

    int excode{};

    /** For deserializing. */
    SemanticException() : TransException(""), IJsonable(_type_) {}

    SemanticException(const string& m) : TransException(m), IJsonable(_type_) {}

    template <typename... Args>
    SemanticException(std::format_string<Args...> fmt, Args&&... args)
        : TransException(std::format(fmt, std::forward<Args>(args)...)), IJsonable(_type_) {}

    using IJsonable::toBlock;

    const IJsonable* toBlock(ostream& os, const JsonOpt& opts) const override {
        Anson::toEnvelope(*this, os, opts);
        return this;
    }

    const IJsonable* toJson(string& buf) const override {
        anerror("Don't call this in cpp");
        return this;
    }
};

}
