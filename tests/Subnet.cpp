// Part of ipxx. See LICENSE.

#include "Doctest.hpp"
#include "Stringify.hpp"

#include <unordered_set>

using ipxx::Address;
using ipxx::Subnet;

TEST_CASE("null") {
	CHECK(Subnet().isNull());
	CHECK(Subnet().prefix() == 0);
	CHECK_FALSE(Subnet().contains(Address("192.0.2.1")));
	CHECK(Subnet().text().empty());
}

TEST_CASE("v4") {
	const Subnet v4(Address("192.0.2.0"), 24);
	CHECK_FALSE(v4.isNull());
	CHECK(v4.prefix() == 24);
	CHECK(v4.address() == Address("192.0.2.0"));
	CHECK(v4.text() == "192.0.2.0/24");
	CHECK(v4.contains(Address("192.0.2.10")));
	CHECK(v4.contains(Address("::ffff:192.0.2.10")));
	CHECK_FALSE(v4.contains(Address("192.0.3.1")));
	CHECK_FALSE(v4.contains(Address("2001:db8::1")));

	const Subnet host(Address("192.0.2.10"), 32);
	CHECK(host.contains(Address("192.0.2.10")));
	CHECK_FALSE(host.contains(Address("192.0.2.11")));
}

TEST_CASE("v6") {
	const Subnet v6(Address("2001:db8::"), 32);
	CHECK(v6.prefix() == 32);
	CHECK(v6.text() == "[2001:db8::]/32");
	CHECK(v6.contains(Address("2001:db8::1")));
	CHECK_FALSE(v6.contains(Address("2001:db9::1")));

	const Subnet v6Host(Address("2001:db8::1"), 128);
	CHECK(v6Host.contains(Address("2001:db8::1")));
	CHECK_FALSE(v6Host.contains(Address("2001:db8::2")));
}

TEST_CASE("host") {
	Subnet v4;
	CHECK(v4.setHost(Address("192.0.2.10")));
	CHECK(v4.prefix() == 32);
	CHECK(v4.address() == Address("192.0.2.10"));
	CHECK(v4.contains(Address("192.0.2.10")));
	CHECK_FALSE(v4.contains(Address("192.0.2.11")));
	CHECK(v4.text() == "192.0.2.10/32");

	Subnet v6;
	CHECK(v6.setHost(Address("2001:db8::1")));
	CHECK(v6.prefix() == 128);
	CHECK(v6.contains(Address("2001:db8::1")));
	CHECK(v6.text() == "[2001:db8::1]/128");

	// Mapped address is a v4 host.
	Subnet mapped;
	CHECK(mapped.setHost(Address("::ffff:192.0.2.10")));
	CHECK(mapped.prefix() == 32);
	CHECK(mapped.address().isV4());

	// These cannot be hosts.
	CHECK_FALSE(Subnet().setHost(Address()));
	CHECK_FALSE(Subnet().setHost(Address::anyV4()));
	CHECK_FALSE(Subnet().setHost(Address::anyV6()));
	CHECK_FALSE(Subnet().setHost(Address("224.0.0.1")));
	CHECK_FALSE(Subnet().setHost(Address("ff02::1")));
	CHECK_FALSE(Subnet().setHost(Address("255.255.255.255")));

	// A failed setHost leaves the previous value.
	Subnet kept(Address("10.0.0.0"), 8);
	CHECK_FALSE(kept.setHost(Address("224.0.0.1")));
	CHECK(kept.prefix() == 8);
	CHECK(kept.address() == Address("10.0.0.0"));
}

TEST_CASE("illegal construction") {
	CHECK(Subnet(Address("192.0.2.0"), 33).isNull());
	CHECK(Subnet(Address("2001:db8::"), 129).isNull());
	CHECK(Subnet(Address(), 24).isNull());
}

TEST_CASE("text parsing") {
	const Subnet v4(Address("192.0.2.0"), 24);
	const Subnet v6(Address("2001:db8::"), 32);
	const Subnet v6Host(Address("2001:db8::1"), 128);
	CHECK(Subnet("192.0.2.0/24") == v4);
	CHECK(Subnet("2001:db8::/32") == v6);
	CHECK(Subnet("[2001:db8::1]/128") == v6Host);
	CHECK(Subnet("192.0.2.0").isNull());
	CHECK(Subnet("192.0.2.0/").isNull());
	CHECK(Subnet("192.0.2.0/24/").isNull());
	CHECK(Subnet("/24").isNull());
}

TEST_CASE("switching family") {
	Subnet switched(Address("192.0.2.0"), 24);
	CHECK(switched.setAddress(Address("2001:db8::")));
	CHECK(switched.prefix() == 24);
	CHECK(switched.address() == Address("2001:db8::"));
	CHECK(switched.contains(Address("2001:db8::1")));
	CHECK_FALSE(switched.contains(Address("192.0.2.1")));

	Subnet tooWide(Address("2001:db8::"), 64);
	CHECK_FALSE(tooWide.setAddress(Address("192.0.2.0")));
	CHECK(tooWide.prefix() == 64);
	CHECK(tooWide.address() == Address("2001:db8::"));
}

TEST_CASE("pending prefix") {
	Subnet pending;
	CHECK_FALSE(pending.setPrefix(24));
	CHECK(pending.isNull());
	CHECK(pending.setAddress(Address("10.0.0.0")));
	CHECK(pending.isNull());
	CHECK(pending.setPrefix(24));
	CHECK(pending.prefix() == 24);
	CHECK(pending.contains(Address("::ffff:10.0.0.1")));
}

TEST_CASE("editing") {
	Subnet edited(Address("192.0.2.0"), 24);
	CHECK(edited.setPrefix(16));
	CHECK(edited.prefix() == 16);
	CHECK(edited.contains(Address("192.0.3.1")));
	CHECK_FALSE(edited.setPrefix(33));
	CHECK(edited.prefix() == 16);
	CHECK_FALSE(edited.setAddress(Address()));
	CHECK(edited.prefix() == 16);
}

TEST_CASE("zero prefix") {
	CHECK(Subnet(Address("192.0.2.0"), 0).contains(Address("198.51.100.1")));
	CHECK_FALSE(Subnet(Address("192.0.2.0"), 0).contains(Address("2001:db8::1")));
	CHECK(Subnet(Address("2001:db8::"), 0).contains(Address("ff02::1")));
}

TEST_CASE("ordering and hash") {
	const Subnet v4(Address("192.0.2.0"), 24);
	CHECK(v4 < Subnet(Address("192.0.2.0"), 25));
	std::unordered_set< Subnet > set;
	set.insert(v4);
	CHECK(set.contains(Subnet("192.0.2.0/24")));
}
