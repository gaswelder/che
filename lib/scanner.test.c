#import scanner
#import test

int main() {
	check("0", 0);
	check("00042", 42);
	check("18446744073709551615", 0xffffffffffffffff);
	check("42x", 42);
	return test.fails();
}

void check(const char *input, uint64_t expected) {
	scanner.t *s = scanner.from_str(input);
	uint64_t value = 123;
	if (!scanner.read_uint(s, &value)) {
		panic("failed to read value");
	}
	test.truth("value == expected", value == expected);
	scanner.free(s);
}
