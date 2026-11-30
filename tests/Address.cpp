// Part of ipxx. See LICENSE.

#include "Doctest.hpp"
#include "Stringify.hpp"

#include <unordered_set>

using ipxx::Address;

TEST_CASE("null and factories") {
	CHECK(Address().isNull());
	CHECK(Address().isWildcard());
	CHECK_FALSE(Address().isV4());
	CHECK_FALSE(Address().isV6());

	CHECK(Address::anyV4().isV4());
	CHECK(Address::anyV4().isWildcard());
	CHECK(Address::anyV4().text() == "0.0.0.0");
	CHECK(Address::anyV6().isV6());
	CHECK(Address::anyV6().isWildcard());
	CHECK(Address::anyV6().text() == "::");

	CHECK(Address::localhostV4().text() == "127.0.0.1");
	CHECK(Address::localhostV4().isLoopback());
	CHECK(Address::localhostV6().text() == "::1");
	CHECK(Address::localhostV6().isLoopback());
}

TEST_CASE("mapped address") {
	const Address mapped("::ffff:192.0.2.10");
	CHECK(mapped.isV4());
	CHECK_FALSE(mapped.isV6());
	CHECK(mapped.text() == "192.0.2.10");
	CHECK(mapped == Address("192.0.2.10"));
	CHECK(mapped.text(true) == "192.0.2.10");
}

TEST_CASE("v6 text") {
	const Address v6("2001:db8::1");
	CHECK(v6.isV6());
	CHECK(v6.text() == "2001:db8::1");
	CHECK(v6.text(true) == "[2001:db8::1]");
}

TEST_CASE("two zero runs round-trip") {
	// Only the longest run may collapse, and the result must parse back.
	for (const char *text : { "2001:db8:0:0:1:0:0:2", "fe80:0:0:1:0:0:0:1", "2001:0:1:0:0:0:0:1" }) {
		const Address original(text);
		const Address parsed(original.text());
		CHECK_FALSE(original.isNull());
		CHECK(parsed.isV6());
		CHECK(parsed == original);
	}
}

TEST_CASE("scope and parse failure") {
	const Address scoped("fe80::1%12");
	CHECK(scoped.scope() == 12);
	CHECK(scoped.text() == "fe80::1%12");
	CHECK(Address("[fe80::1%12]").scope() == 12);
	CHECK(Address("not-an-address").isNull());
}

TEST_CASE("raw bytes and sockaddr") {
	const std::uint8_t rawV4[] = { 192, 0, 2, 10 };
	CHECK(Address(std::span< const std::uint8_t >(rawV4)) == Address("192.0.2.10"));

	sockaddr_in in{};
	CHECK(Address("192.0.2.10").toSockAddr(in));
	CHECK(in.sin_family == AF_INET);
	CHECK(Address(in) == Address("192.0.2.10"));

	const Address mapped("::ffff:192.0.2.10");
	sockaddr_in6 in6{};
	CHECK(Address("2001:db8::1").toSockAddr(in6));
	CHECK(in6.sin6_family == AF_INET6);
	CHECK(Address(in6) == Address("2001:db8::1"));
	CHECK(mapped.toSockAddr(in6));
	CHECK(Address(in6).isV4());
	CHECK(Address(in6).text() == "192.0.2.10");

	sockaddr_storage storage{};
	CHECK(Address("192.0.2.10").toSockAddr(storage));
	CHECK(storage.ss_family == AF_INET);
	CHECK_FALSE(Address("2001:db8::1").toSockAddr(in));
}

TEST_CASE("prefix match") {
	CHECK(Address("192.0.2.10").match(Address("192.0.2.0"), 120));
	CHECK_FALSE(Address("192.0.3.1").match(Address("192.0.2.0"), 120));
	CHECK_FALSE(Address().match(Address("192.0.2.10"), 128));

	// A v4 /20 is 116 bits here: the last compared byte is only partly masked.
	const Address net("10.16.0.0");
	CHECK(net.match(Address("10.16.15.255"), 116));
	CHECK_FALSE(net.match(Address("10.16.16.0"), 116));
	CHECK(net.match(Address("::ffff:10.16.15.255"), 116));
	CHECK(net.match(Address("10.16.99.99"), 112));
	CHECK_FALSE(net.match(Address("10.17.0.0"), 112));
}

TEST_CASE("classification") {
	CHECK(Address("::ffff:127.0.0.1").isLoopback());
	CHECK(Address("10.1.2.3").isPrivate());
	CHECK(Address("172.16.0.1").isPrivate());
	CHECK(Address("172.31.255.255").isPrivate());
	CHECK_FALSE(Address("172.32.0.1").isPrivate());
	CHECK(Address("192.168.1.1").isPrivate());
	CHECK(Address("fc00::1").isPrivate());
	CHECK(Address("fd12::1").isPrivate());
	CHECK(Address("100.64.0.1").isShared());
	CHECK(Address("100.127.255.255").isShared());
	CHECK_FALSE(Address("100.128.0.1").isShared());
	CHECK(Address("169.254.1.1").isLinkLocal());
	CHECK(Address("fe80::1").isLinkLocal());
	CHECK(Address("255.255.255.255").isBroadcast());
	CHECK_FALSE(Address("192.168.1.255").isBroadcast());
	CHECK(Address("192.0.2.10").isDocumentation());
	CHECK(Address("198.51.100.1").isDocumentation());
	CHECK(Address("203.0.113.1").isDocumentation());
	CHECK(Address("2001:db8::1").isDocumentation());
}

TEST_CASE("multicast scope") {
	CHECK(Address("224.0.0.1").isMulticast());
	CHECK(Address("224.0.0.1").multicastScope() == Address::MulticastScope::Link);
	CHECK(Address("224.0.1.1").multicastScope() == Address::MulticastScope::Global);
	CHECK(Address("239.1.2.3").multicastScope() == Address::MulticastScope::Admin);
	CHECK(Address("::ffff:224.0.0.1").multicastScope() == Address::MulticastScope::Link);
	CHECK(Address("ff01::1").multicastScope() == Address::MulticastScope::Interface);
	CHECK(Address("ff02::1").multicastScope() == Address::MulticastScope::Link);
	CHECK_FALSE(Address("ff02::1").isLinkLocal());
	CHECK(Address("ff03::1").multicastScope() == Address::MulticastScope::Realm);
	CHECK(Address("ff04::1").multicastScope() == Address::MulticastScope::Admin);
	CHECK(Address("ff05::1").multicastScope() == Address::MulticastScope::Site);
	CHECK(Address("ff08::1").multicastScope() == Address::MulticastScope::Organization);
	CHECK(Address("ff0e::1").multicastScope() == Address::MulticastScope::Global);
	CHECK(Address("ff06::1").multicastScope() == Address::MulticastScope::Unassigned);
	CHECK(Address("8.8.8.8").multicastScope() == Address::MulticastScope::None);
}

TEST_CASE("global") {
	CHECK(Address("8.8.8.8").isGlobal());
	CHECK(Address("::ffff:8.8.8.8").isGlobal());
	CHECK(Address("2001:4860:4860::8888").isGlobal());
	CHECK_FALSE(Address::anyV4().isGlobal());
	CHECK_FALSE(Address::localhostV4().isGlobal());
	CHECK_FALSE(Address("192.0.2.1").isGlobal());
}

TEST_CASE("ordering and hash") {
	CHECK(Address("192.0.2.1") < Address("192.0.2.2"));
	std::unordered_set< Address > set;
	set.insert(Address("192.0.2.10"));
	CHECK(set.contains(Address("::ffff:192.0.2.10")));
}
