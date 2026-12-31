#pragma once
#include <algorithm>
#include <cstring>

#include <boost/mysql/field_view.hpp>
#include <boost/numeric/conversion/cast.hpp>

namespace character_db {
template <size_t N>
void read(boost::mysql::field_view value, char (&out)[N]) {
	auto text = value.as_string();
	std::memcpy(out, text.data(), (std::min)(N, text.size()));
}
template <class T>
void read(boost::mysql::field_view value, T& out) {
	out = value.is_uint64() ? boost::numeric_cast<T>(value.as_uint64()) : boost::numeric_cast<T>(value.as_int64());
}
} // namespace character_db
