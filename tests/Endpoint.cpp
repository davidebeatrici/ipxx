// Part of ipxx. See LICENSE.

#include "Doctest.hpp"
#include "Stringify.hpp"

#include <cstddef>
#include <functional>
#include <unordered_set>

using ipxx::Address;
using ipxx::Endpoint;

TEST_CASE("null and factories") {
	CHECK(Endpoint().isNull());
	CHECK(Endpoint().port == 0);
	CHECK(Endpoint().text() == ":0");

	CHECK(Endpoint::anyV4().address.isV4());
	CHECK(Endpoint::anyV4().address.isWildcard());
	CHECK(Endpoint::anyV6().address.isV6());
}

TEST_CASE("construction and text") {
	const Endpoint v4(Address("192.0.2.10"), 64738);
	CHECK_FALSE(v4.isNull());
	CHECK(v4.port == 64738);
	CHECK(v4.text() == "192.0.2.10:64738");

	const Endpoint mapped(Address("::ffff:192.0.2.10"), 64738);
	CHECK(mapped.text() == "192.0.2.10:64738");
	CHECK(mapped == v4);

	const Endpoint v6(Address("2001:db8::1"), 443);
	CHECK(v6.text() == "[2001:db8::1]:443");

	const Endpoint scoped(Address("fe80::1%3"), 1);
	CHECK(scoped.text() == "[fe80::1%3]:1");

	CHECK(Endpoint(Address("192.0.2.10")).port == 0);
	CHECK(Endpoint(std::uint16_t{ 80 }).isNull());
	CHECK(Endpoint(std::uint16_t{ 80 }).port == 80);
}

TEST_CASE("sockaddr round-trip") {
	const Endpoint v4(Address("192.0.2.10"), 64738);
	const Endpoint mapped(Address("::ffff:192.0.2.10"), 64738);
	const Endpoint v6(Address("2001:db8::1"), 443);

	sockaddr_in in{};
	CHECK(v4.toSockAddr(in));
	CHECK(in.sin_family == AF_INET);
	CHECK(ntohs(in.sin_port) == 64738);
	CHECK(Endpoint(in) == v4);

	sockaddr_in6 in6{};
	CHECK(v6.toSockAddr(in6));
	CHECK(in6.sin6_family == AF_INET6);
	CHECK(ntohs(in6.sin6_port) == 443);
	CHECK(Endpoint(in6) == v6);

	CHECK(mapped.toSockAddr(in6));
	CHECK(Endpoint(in6).address.isV4());
	CHECK(Endpoint(in6).text() == "192.0.2.10:64738");
	CHECK_FALSE(v6.toSockAddr(in));

	sockaddr_storage storage{};
	CHECK(v4.toSockAddr(storage));
	CHECK(storage.ss_family == AF_INET);
	CHECK(Endpoint(storage) == v4);
	CHECK(v6.toSockAddr(storage));
	CHECK(storage.ss_family == AF_INET6);
	CHECK(Endpoint(storage) == v6);
	CHECK_FALSE(Endpoint().toSockAddr(storage));
}

TEST_CASE("ordering") {
	const Endpoint v4(Address("192.0.2.10"), 64738);
	CHECK(v4 < Endpoint(Address("192.0.2.10"), 64739));
	CHECK(Endpoint(Address("192.0.2.10"), 1) < Endpoint(Address("192.0.2.11"), 1));

	const Endpoint a1(Address("127.0.0.1"), 443);
	const Endpoint a2(Address("127.0.0.1"), 443);
	const Endpoint b(Address("127.0.0.1"), 64738);
	const Endpoint c(Address("10.0.0.1"), 80);
	CHECK(a1 == a2);
	CHECK(a1 != b);
	CHECK(a1 != c);
	CHECK(b != c);

	// Null first, then by address, then by port.
	const Endpoint ordered[] = {
		Endpoint(),
		Endpoint(std::uint16_t{ 1 }),
		Endpoint(std::uint16_t{ 999 }),
		Endpoint(Address("0.0.0.1"), 0),
		Endpoint(Address("0.0.0.2"), 0),
		Endpoint(Address("0.0.0.2"), 1),
		Endpoint(Address("80.0.0.1"), 0),
		Endpoint(Address("80.0.0.1"), 100),
		Endpoint(Address("80.0.0.1"), 64738),
		Endpoint(Address("80.0.0.2"), 64738),
		Endpoint(Address("255.255.255.255"), 0),
		Endpoint(Address("255.255.255.255"), 65535),
	};
	for (std::size_t i = 1; i < std::size(ordered); ++i) {
		CHECK(ordered[i - 1] < ordered[i]);
	}
}

TEST_CASE("hash") {
	const Endpoint a1(Address("127.0.0.1"), 443);
	const Endpoint a2(Address("127.0.0.1"), 443);
	const Endpoint b(Address("127.0.0.1"), 64738);
	const Endpoint c(Address("10.0.0.1"), 80);
	CHECK(std::hash< Endpoint >{}(a1) == std::hash< Endpoint >{}(a2));
	CHECK(std::hash< Endpoint >{}(a1) != std::hash< Endpoint >{}(b));
	CHECK(std::hash< Endpoint >{}(a1) != std::hash< Endpoint >{}(c));
	CHECK(std::hash< Endpoint >{}(b) != std::hash< Endpoint >{}(c));

	const Endpoint v4(Address("192.0.2.10"), 64738);
	const Endpoint mapped(Address("::ffff:192.0.2.10"), 64738);
	std::unordered_set< Endpoint > set;
	set.insert(v4);
	CHECK(set.contains(mapped));
}
