#pragma once

#include <boost/uuid/uuid_io.hpp>

#include <string_view>

namespace Coo::Common {

inline bool validRequestId(std::string_view id) noexcept
{
    boost::uuids::uuid uuid;
    const auto* end = id.data() + id.size();
    const auto parsed = boost::uuids::from_chars(id.data(), end, uuid);
    return parsed && parsed.ptr == end &&
           uuid.variant() == boost::uuids::uuid::variant_rfc_4122 &&
           uuid.version() == boost::uuids::uuid::version_random_number_based;
}

} // конец Coo::Common
