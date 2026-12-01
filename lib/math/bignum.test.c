#import math/bignum
#import test

typedef void binary_operation_t(bignum.t *, const bignum.t *, const bignum.t *);
typedef void shift_operation_t(bignum.t *, const bignum.t *, size_t);

int main() {
	addition_checks();
	subtraction_checks();
	comparison_checks();
	product_checks();
	division_checks();
	modulo_checks();
	shift_checks();
	in_place_checks();
	sign_checks();
	conversion_checks();
	growth_checks();
	large_addition_checks();
	large_product_checks();
	return test.fails();
}

void addition_checks() {
	check_binary("add zero to zero", bignum.add, 0, 0, 0);
	check_binary("add to zero", bignum.add, 0, 7, 7);
	check_binary("add zero", bignum.add, 7, 0, 7);
	check_binary("add carries across one digit", bignum.add, 65535, 1, 65536);
	check_binary("add carries across two digits", bignum.add, 4294967295, 1, 4294967296);
	check_binary("add two negatives", bignum.add, -65535, -1, -65536);
	check_binary("add mixed signs gives positive", bignum.add, -7, 10, 3);
	check_binary("add mixed signs gives negative", bignum.add, 7, -10, -3);
	check_binary("add opposite values gives zero", bignum.add, 7, -7, 0);
	check_binary("add crosses negative digit boundary", bignum.add, -65536, 1, -65535);
}

void subtraction_checks() {
	check_binary("subtract zero from zero", bignum.sub, 0, 0, 0);
	check_binary("subtract zero", bignum.sub, 7, 0, 7);
	check_binary("subtract from zero", bignum.sub, 0, 7, -7);
	check_binary("subtract equal values", bignum.sub, 7, 7, 0);
	check_binary("subtract borrows across one digit", bignum.sub, 65536, 1, 65535);
	check_binary("subtract borrows across two digits", bignum.sub, 4294967296, 1, 4294967295);
	check_binary("subtract gives negative", bignum.sub, 3, 7, -4);
	check_binary("subtract negatives gives negative", bignum.sub, -7, -3, -4);
	check_binary("subtract negatives gives positive", bignum.sub, -3, -7, 4);
	check_binary("subtract positive from negative", bignum.sub, -7, 3, -10);
	check_binary("subtract negative from positive", bignum.sub, 7, -3, 10);
}

void comparison_checks() {
	check_comparison("zero equals zero", 0, 0, 0);
	check_comparison("equal nonzero values", 65536, 65536, 0);
	check_comparison("less across digit boundary", 65535, 65536, -1);
	check_comparison("greater across digit boundary", 65536, 65535, 1);
	check_comparison("negative is less than positive", -7, 3, -1);
	check_comparison("positive is greater than negative", 3, -7, 1);
	check_comparison("negative is less than zero", -1, 0, -1);
	check_comparison("zero is greater than negative", 0, -1, 1);
	check_comparison("larger negative magnitude is less", -65536, -65535, -1);
	check_comparison("smaller negative magnitude is greater", -65535, -65536, 1);
}

void product_checks() {
	check_binary("multiply zero", bignum.mul, 0, 7, 0);
	check_binary("multiply by zero", bignum.mul, 7, 0, 0);
	check_binary("multiply by one", bignum.mul, 65537, 1, 65537);
	check_binary("multiply carries within digits", bignum.mul, 65535, 65535, 4294836225);
	check_binary("multiply crosses two-digit boundary", bignum.mul, 65536, 65536, 4294967296);
	check_binary("multiply mixed signs", bignum.mul, -65537, 65537, -4295098369);
	check_binary("multiply two negatives", bignum.mul, -65537, -65537, 4295098369);
}

void division_checks() {
	check_binary("divide zero", bignum.div, 0, 7, 0);
	check_binary("divide truncates positive quotient", bignum.div, 10, 3, 3);
	check_binary("divide negative numerator", bignum.div, -10, 3, -3);
	check_binary("divide negative denominator", bignum.div, 10, -3, -3);
	check_binary("divide two negatives", bignum.div, -10, -3, 3);
	check_binary("divide smaller numerator", bignum.div, 3, 10, 0);
	check_binary("divide across digit boundary", bignum.div, 65536, 256, 256);
	check_binary("divide negative fraction truncates to zero", bignum.div, -1, 2, 0);
}

void modulo_checks() {
	check_binary("modulo zero", bignum.mod, 0, 7, 0);
	check_binary("modulo positive numerator", bignum.mod, 10, 3, 1);
	check_binary("modulo negative numerator is nonnegative", bignum.mod, -10, 3, 2);
	check_binary("modulo negative exact multiple", bignum.mod, -9, 3, 0);
	check_binary("modulo smaller numerator", bignum.mod, 3, 10, 3);
	check_binary("modulo small negative numerator", bignum.mod, -3, 10, 7);
	check_binary("modulo one", bignum.mod, 7, 1, 0);
	check_binary("modulo crosses digit boundary", bignum.mod, 65536, 65535, 1);
}

void shift_checks() {
	check_shift("left shift by zero", bignum.shift_left, 65537, 0, 65537);
	check_shift("left shift across bit 15", bignum.shift_left, 65537, 15, 2147516416);
	check_shift("left shift by one digit", bignum.shift_left, -65537, 16, -4295032832);
	check_shift("left shift across bit 17", bignum.shift_left, 1, 17, 131072);
	check_shift("left shift across bit 31", bignum.shift_left, 1, 31, 2147483648);
	check_shift("left shift across bit 32", bignum.shift_left, 1, 32, 4294967296);
	check_shift("large signed left shift", bignum.shift_left, -1, 62, -4611686018427387904);
	check_shift("right shift by zero", bignum.shift_right, -65537, 0, -65537);
	check_shift("right shift truncates toward zero", bignum.shift_right, -65537, 4, -4096);
	check_shift("right shift by one digit", bignum.shift_right, 65537, 16, 1);
	check_shift("right shift removes all digits", bignum.shift_right, 65535, 16, 0);
	check_shift("right shift beyond magnitude", bignum.shift_right, -1, 64, 0);

	bignum.t *a = bignum.from_int(1);
	bignum.shift_left(a, a, 32767);
	test.truth("shift beyond former capacity", bignum.bit_length(a) == 32768 && bignum.bit(a, 32767));
	bignum.shift_left(a, a, 0);
	test.truth("zero shift of large number", bignum.bit_length(a) == 32768 && bignum.bit(a, 32767));
	bignum.set_int(a, 0);
	bignum.shift_left(a, a, 8192);
	test.truth("shift zero", bignum.bit_length(a) == 0 && !bignum.is_negative(a));
	bignum.free(a);
}

void in_place_checks() {
	check_in_place("addition with carry", bignum.add, 65535, 1, 65536);
	check_in_place("subtraction with borrow", bignum.sub, 65536, 1, 65535);
	check_in_place("subtraction changes sign", bignum.sub, 3, 7, -4);
	check_in_place("signed multiplication", bignum.mul, -65537, 65537, -4295098369);
	check_in_place("signed division", bignum.div, 10, -3, -3);
	check_in_place("nonnegative modulo", bignum.mod, -10, 3, 2);

	bignum.t *a = bignum.from_int(-65537);
	bignum.t *expected = bignum.from_int(-131074);
	bignum.add(a, a, a);
	test.truth("addition aliases both inputs", bignum.cmp(a, expected) == 0);
	bignum.set_int(expected, 0);
	bignum.sub(a, a, a);
	test.truth("subtraction aliases both inputs", bignum.cmp(a, expected) == 0 && !bignum.is_negative(a));
	bignum.set_int(a, -65537);
	bignum.set_int(expected, 4295098369);
	bignum.mul(a, a, a);
	test.truth("multiplication aliases both inputs", bignum.cmp(a, expected) == 0);
	bignum.free(expected);
	bignum.free(a);
}

// Each case tests one operation against an explicit expected value.
void check_binary(const char *label, binary_operation_t *operation, int64_t x, int64_t y, int64_t expected_value) {
	bignum.t *a = bignum.from_int(x);
	bignum.t *b = bignum.from_int(y);
	bignum.t *expected = bignum.from_int(expected_value);
	bignum.t *result = bignum.from_int(0);
	operation(result, a, b);
	test.truth(label, bignum.cmp(result, expected) == 0);
	bignum.free(result);
	bignum.free(expected);
	bignum.free(b);
	bignum.free(a);
}

void check_comparison(const char *label, int64_t x, int64_t y, int expected) {
	bignum.t *a = bignum.from_int(x);
	bignum.t *b = bignum.from_int(y);
	test.truth(label, bignum.cmp(a, b) == expected);
	bignum.free(b);
	bignum.free(a);
}

// Test each output/input alias explicitly, restoring the original operands between them.
void check_in_place(const char *label, binary_operation_t *operation, int64_t x, int64_t y, int64_t expected_value) {
	bignum.t *a = bignum.from_int(x);
	bignum.t *b = bignum.from_int(y);
	bignum.t *expected = bignum.from_int(expected_value);
	char message[128] = {};
	operation(a, a, b);
	snprintf(message, sizeof(message), "%s aliases first input", label);
	test.truth(message, bignum.cmp(a, expected) == 0);
	bignum.set_int(a, x);
	bignum.set_int(b, y);
	operation(b, a, b);
	snprintf(message, sizeof(message), "%s aliases second input", label);
	test.truth(message, bignum.cmp(b, expected) == 0);
	bignum.free(expected);
	bignum.free(b);
	bignum.free(a);
}

void check_shift(const char *label, shift_operation_t *operation, int64_t value, size_t bits, int64_t expected_value) {
	bignum.t *a = bignum.from_int(value);
	bignum.t *original = bignum.from_int(value);
	bignum.t *expected = bignum.from_int(expected_value);
	bignum.t *result = bignum.from_int(0);
	char message[128] = {};
	operation(result, a, bits);
	test.truth(label, bignum.cmp(result, expected) == 0);
	snprintf(message, sizeof(message), "%s leaves source unchanged", label);
	test.truth(message, bignum.cmp(a, original) == 0);
	operation(a, a, bits);
	snprintf(message, sizeof(message), "%s in place", label);
	test.truth(message, bignum.cmp(a, expected) == 0);
	bignum.free(result);
	bignum.free(expected);
	bignum.free(original);
	bignum.free(a);
}

void sign_checks() {
	bignum.t *zero = bignum.from_int(0);
	bignum.negate(zero, zero);
	test.truth("negating zero is nonnegative", !bignum.is_negative(zero));
	bignum.t *negative = bignum.from_int(-66051);
	test.truth("negative magnitude length", bignum.bit_length(negative) == 17);
	test.truth("negative magnitude bit", bignum.bit(negative, 16));
	bignum.set_int(negative, 1);
	test.truth("assignment resets sign", !bignum.is_negative(negative));
	bignum.free(negative);
	bignum.free(zero);
}

void conversion_checks() {
	bignum.t *a = bignum.from_int(0);
	uint64_t value = 42;
	test.truth("zero converts to uint64", bignum.to_uint64(a, &value) && value == 0);
	bignum.set_int(a, 1);
	bignum.shift_left(a, a, 63);
	test.truth("uint64 high bit", bignum.to_uint64(a, &value) && value == ((uint64_t) 1 << 63));
	bignum.shift_left(a, a, 1);
	bignum.t *one = bignum.from_int(1);
	bignum.sub(a, a, one);
	test.truth("maximum uint64", bignum.to_uint64(a, &value) && value == (uint64_t) -1);
	bignum.add(a, a, one);
	value = 42;
	test.truth("uint64 overflow rejected", !bignum.to_uint64(a, &value));
	test.truth("overflow leaves output unchanged", value == 42);
	bignum.set_int(a, -1);
	test.truth("negative uint64 rejected", !bignum.to_uint64(a, &value));
	test.truth("negative leaves output unchanged", value == 42);
	bignum.set_int(a, -9223372036854775807 - 1);
	bignum.t *magnitude = bignum.from_int(0);
	bignum.negate(magnitude, a);
	test.truth("minimum int64 assignment", bignum.is_negative(a)
		&& bignum.to_uint64(magnitude, &value) && value == ((uint64_t) 1 << 63));
	bignum.free(magnitude);
	bignum.free(one);
	bignum.free(a);
}

void growth_checks() {
	bignum.t *a = bignum.from_int(0);
	bignum.t *b = bignum.from_int(0);
	bignum.t *one = bignum.from_int(1);
	bignum.set(a, one);
	bignum.shift_left(a, a, 16384);
	bignum.sub(a, a, one);
	bignum.set(b, a);
	bignum.add(a, a, one);
	test.truth("carry grows beyond old limit", bignum.bit_length(a) == 16385 && bignum.bit(a, 16384));
	test.truth("copy owns independent storage", bignum.bit_length(b) == 16384 && bignum.bit(b, 0));
	bignum.set(b, b);
	test.truth("copy aliases itself", bignum.bit_length(b) == 16384);
	bignum.free(a);
	bignum.shift_right(b, b, 16383);
	test.truth("copy survives source destruction", bignum.cmp(b, one) == 0);
	bignum.set_int(b, -7);
	bignum.set(b, one);
	test.truth("copy replaces previous value and sign", bignum.cmp(b, one) == 0);
	bignum.free(b);
	bignum.free(one);
}

void large_addition_checks() {
	// Full 4096-bit inputs must add exactly, even when a new digit is needed.
	bignum.t *a = bignum.from_int(1);
	bignum.t *sum = bignum.from_int(0);
	bignum.t *one = bignum.from_int(1);
	bignum.shift_left(a, a, 4096);
	bignum.sub(a, a, one);
	bignum.add(sum, a, a);
	test.truth("4097-bit sum", bignum.bit(sum, 4096) && !bignum.bit(sum, 0));
	bignum.sub(sum, sum, a);
	test.truth("in-place subtraction", bignum.cmp(sum, a) == 0);
	bignum.sub(sum, sum, a);
	bignum.t *zero = bignum.from_int(0);
	test.truth("canonical zero", bignum.cmp(sum, zero) == 0 && bignum.bit_length(sum) == 0);
	bignum.add(a, a, zero);
	test.truth("in-place addition with shorter input", bignum.cmp(a, sum) > 0);
	bignum.free(zero);
	bignum.free(one);
	bignum.free(sum);
	bignum.free(a);
}

void large_product_checks() {
	bignum.t *a = bignum.from_int(1);
	bignum.t *b = bignum.from_int(65537);
	bignum.t *product = bignum.from_int(0);
	bignum.t *quotient = bignum.from_int(0);
	bignum.shift_left(a, a, 383);
	bignum.mul(product, a, b);
	bignum.div(quotient, product, b);
	test.truth("large multiplication/division round trip", bignum.cmp(quotient, a) == 0);
	bignum.mod(product, product, b);
	test.truth("large exact-product remainder", bignum.bit_length(product) == 0);
	bignum.free(quotient);
	bignum.free(product);
	bignum.free(b);
	bignum.free(a);
}
