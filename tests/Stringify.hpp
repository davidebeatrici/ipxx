// Part of ipxx. See LICENSE.

#ifndef IPXX_TESTS_STRINGIFY_HPP
#define IPXX_TESTS_STRINGIFY_HPP

#include "Doctest.hpp"

#include "ipxx/Address.hpp"
#include "ipxx/Endpoint.hpp"
#include "ipxx/Subnet.hpp"

// Found by argument-dependent lookup. A null value has no text, so name it.
namespace ipxx {
inline doctest::String toString(const Address &address) {
	if (address.isNull()) {
		return "<null>";
	}
	return address.text().c_str();
}

inline doctest::String toString(Address::MulticastScope scope) {
	switch (scope) {
	case Address::MulticastScope::None:
		return "None";
	case Address::MulticastScope::Interface:
		return "Interface";
	case Address::MulticastScope::Link:
		return "Link";
	case Address::MulticastScope::Realm:
		return "Realm";
	case Address::MulticastScope::Admin:
		return "Admin";
	case Address::MulticastScope::Site:
		return "Site";
	case Address::MulticastScope::Organization:
		return "Organization";
	case Address::MulticastScope::Global:
		return "Global";
	case Address::MulticastScope::Unassigned:
		return "Unassigned";
	}
	return "unknown";
}

inline doctest::String toString(const Endpoint &endpoint) {
	return endpoint.text().c_str();
}

inline doctest::String toString(const Subnet &subnet) {
	if (subnet.isNull()) {
		return "<null>";
	}
	return subnet.text().c_str();
}
} // namespace ipxx

#endif
