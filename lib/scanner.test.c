#import scanner
#import test

int main() {
	test_read_uint("0", 0);
	test_read_uint("00042", 42);
	test_read_uint("18446744073709551615", 0xffffffffffffffff);
	test_read_uint("42x", 42);
	test_read_hex("0", 0);
	test_read_hex("000aF", 175);
	test_read_hex("FFFFFFFFFFFFFFFF", 0xffffffffffffffff);
	test_read_hex("10;name=value", 16);
	return test.fails();
}

void test_read_uint(const char *input, uint64_t expected) {
	scanner.t *s = scanner.from_str(input);
	uint64_t value = 123;
	if (!scanner.read_uint(s, &value)) {
		panic("failed to read value");
	}
	test.truth("value == expected", value == expected);
	scanner.free(s);
}

void test_read_hex(const char *input, uint64_t expected) {
	scanner.t *s = scanner.from_str(input);
	uint64_t value = 123;
	if (!scanner.read_hex(s, &value)) {
		panic("failed to read hexadecimal value");
	}
	test.truth("value == expected", value == expected);
	scanner.free(s);
}
