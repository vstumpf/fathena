#pragma once
#include <string>

#include <common/cbasetypes.hpp>

struct IpBanPatterns {
	explicit IpBanPatterns(uint32 ip) {
		auto prefix = std::to_string(ip >> 24);
		first = prefix + ".*.*.*";
		prefix += "." + std::to_string((ip >> 16) & 255);
		second = prefix + ".*.*";
		prefix += "." + std::to_string((ip >> 8) & 255);
		third = prefix + ".*";
		exact = prefix + "." + std::to_string(ip & 255);
	}
	std::string first, second, third, exact;
};
