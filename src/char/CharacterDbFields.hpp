#pragma once
#include <boost/mysql/field_view.hpp>
#include <boost/numeric/conversion/cast.hpp>

namespace character_db {
template <class T>
void read(boost::mysql::field_view value, T& out) {
	out = value.is_uint64() ? boost::numeric_cast<T>(value.as_uint64()) : boost::numeric_cast<T>(value.as_int64());
}
} // namespace character_db
