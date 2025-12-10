#ifndef DBC_JSON_HPP
#define DBC_JSON_HPP

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/core/stream.h"
#include "dbc/cpp/container.hpp"

namespace dbc {
    enum class JsonType {
        NULL,
        OBJECT,
        ARRAY,
        STRING,
        NUMBER,
        BOOLEAN,
    };

    class JsonValue {
        JsonType type;
        DBCAllocator* allocator;
    public:
        JsonValue* spawn(JsonType type);
        void deinit();

        NO_COPY(JsonValue);

        JsonValue(JsonValue&& other) noexcept;
        JsonValue& operator=(JsonValue&& other) noexcept;

        union {
            str* string;
            double floating;
            bool boolean;
            int64_t integer;
            Dyn<JsonValue> array;
            Hashmap<str, JsonValue> object;
        } as;

        bool operator==(const JsonValue& other) const;
        bool operator!=(const JsonValue& other) const;

        JsonType type() const;
        size_t count() const;

        template<typename T>
        JsonValue& operator[](T&& key) {
            if (type == JsonType::OBJECT) {
                return as.object[meta::forward<T>(key)];
            }
            else if (type == JsonType::ARRAY) {
                return as.array[meta::forward<T>(key)];
            }
            else {
                return *this;
            }
        }

        template<typename T>
        const JsonValue& operator[](T&& key) const {
            if (type == JsonType::OBJECT) {
                return as.object[meta::forward<T>(key)];
            }
            else if (type == JsonType::ARRAY) {
                return as.array[meta::forward<T>(key)];
            }
            else {
                return *this;
            }
        }
    };

    Optional<JsonValue*> jsonCreate(JsonType type, DBCAllocator* allocator = nullptr);
    Optional<JsonValue*> jsonParse(DBCOptStream& stream, DBCAllocator* nullable allocator = nullptr);
    void jsonSerialize(const JsonValue& value, DBCOptStream& stream);
}

#endif // DBC_JSON_HPP