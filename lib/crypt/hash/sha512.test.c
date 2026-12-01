#import crypt/hash/sha512
#import test

int main() {
	uint8_t out[64] = {};
	sha512.hash((uint8_t *) "", 0, out);
	check(out, "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e");
	sha512.hash((uint8_t *) "abc", 3, out);
	check(out, "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");

	//
	// 123 test
	//
	uint8_t data[256];
	for (size_t i = 0; i < sizeof(data); i++) { data[i] = i; }
	check123(data, 111, "a1a111449b198d9b1f538bad7f3fc1022b3a5b1a5e90a0bc860de8512746cbc31599e6c834de3a3235327af0b51ff57bf7acf1974a73014d9c3953812edc7c8d");
	check123(data, 112, "c5fbd731d19d2ae1180f001be72c2c1aaba1d7b094b3748880e24593b8e117a750e11c1bd867cc2f96dace8c8b74abd2d5c4f236be444e77d30d1916174070b9");
	check123(data, 127, "eab89674feaa34e27aebeeff3c0a4d70070bb872d5e9f186cf1dbbdee517b6e35724d629ff025a5b07185e911ada7e3c8acf830aa0e4f71777bd2d44f504f7f0");
	check123(data, 128, "1dffd5e3adb71d45d2245939665521ae001a317a03720a45732ba1900ca3b8351fc5c9b4ca513eba6f80bc7b1d1fdad4abd13491cb824d61b08d8c0e1561b3f7");
	check123(data, 129, "1d9da57fbbdab09afb3506ab2d223d06109d65c1c8ad197f50138f714bc4c3f2fe5787922639c680acad1c651f955990425954ce2cba0c5cc83f2667d878eb0f");
	check123(data, 255, "15025c9d135861ff5a549df0bfd6c398fd126613496d4e97627651e68b7b1f80407f187d7978464f0f78bfeea787600faaebbe991eddb60671cd0ce874f0a744");
	check123(data, 256, "1e7b80bc8edc552c8feeb2780e111477e5bc70465fac1a77b29b35980c3f0ce4a036a6c9462036824bd56801e62af7e9feba5c22ed8a5af877bf7de117dcac6d");

	return test.fails();
}

void check123(uint8_t *data, size_t len, const char *expected) {
	uint8_t out[64] = {};
	sha512.hash(data, len, out);
	check(out, expected);
}

void check(const uint8_t *got, const char *hex) {
	uint8_t expected[64] = {};
	for (size_t i = 0; i < sizeof(expected); i++) {
		uint32_t value = 0;
		sscanf(hex + i * 2, "%2x", &value);
		expected[i] = value;
	}
	test.truth("SHA-512 vector", memcmp(got, expected, sizeof(expected)) == 0);
}
