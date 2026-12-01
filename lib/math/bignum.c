// Limited only by addressable storage; digit and bit counts must not overflow size_t.
const size_t MAX_DIGITS = (size_t) -1 / 16;

pub typedef {
	uint32_t *digits; // Little-endian base-2^16 digits
	size_t n; // Significant digits
	size_t capacity;
	bool negative;
} t;

// Allocates a number with the given value.
// The caller must call free when done.
pub t *from_int(int64_t value) {
	t *out = calloc!(1, sizeof(t));
	set_int(out, value);
	return out;
}

// Frees the number.
pub void free(t *a) {
	if (!a) { return; }
	OS.free(a->digits);
	OS.free(a);
}

// Copies the value, retaining independent ownership. r may equal a.
pub void set(t *r, const t *a) {
	if (r == a) { return; }
	reserve(r, a->n);
	if (a->n != 0) { memcpy(r->digits, a->digits, a->n * sizeof(uint32_t)); }
	r->n = a->n;
	r->negative = a->negative;
}

// Replaces the value of an existing number, reusing its storage.
pub void set_int(t *out, int64_t value) {
	uint64_t magnitude = value;
	if (value < 0) {
		magnitude = (uint64_t) 0 - (uint64_t) value;
	}
	reserve(out, 4);
	out->n = 0;
	while (magnitude != 0) {
		out->digits[out->n++] = magnitude & 65535;
		magnitude = magnitude >> 16;
	}
	out->negative = value < 0;
}

void reserve(t *a, size_t needed) {
	if (needed <= a->capacity) { return; }
	if (needed > MAX_DIGITS) { panic("big-number allocation size overflow"); }
	size_t capacity = a->capacity;
	if (capacity == 0) { capacity = 4; }
	while (capacity < needed) {
		if (capacity > MAX_DIGITS / 2) { capacity = needed; }
		else { capacity *= 2; }
	}
	uint32_t *digits = realloc(a->digits, capacity * sizeof(uint32_t));
	if (!digits) { panic("could not allocate big number"); }
	a->digits = digits;
	a->capacity = capacity;
}

// Converts a nonnegative integer to uint64_t. Leaves out unchanged on failure.
pub bool to_uint64(const t *a, uint64_t *out) {
	if (a->negative || a->n > 4) {
		return false;
	}
	uint64_t value = 0;
	for (size_t i = a->n; i > 0; i--) {
		value = (value << 16) | a->digits[i - 1];
	}
	*out = value;
	return true;
}

// Number of significant magnitude bits. Zero has length zero.
pub size_t bit_length(const t *a) {
	if (a->n == 0) {
		return 0;
	}
	size_t length = (a->n - 1) * 16;
	uint32_t top = a->digits[a->n - 1];
	while (top != 0) {
		length++;
		top = top >> 1;
	}
	return length;
}

// Multiplies a by 2^bits, preserving its sign. r may equal a.
pub void shift_left(t *r, const t *a, size_t bits) {
	size_t length = bit_length(a);
	if (length == 0) {
		set_int(r, 0);
		return;
	}
	if (bits > MAX_DIGITS * 16 - length) {
		panic("big-number allocation size overflow");
	}
	size_t n = (length + bits + 15) / 16;
	reserve(r, n);
	size_t whole = bits / 16;
	size_t part = bits % 16;
	bool negative = a->negative;
	// Descending writes preserve source digits when shifting in place.
	for (size_t i = n; i > 0; i--) {
		size_t index = i - 1;
		uint32_t v = 0;
		if (index >= whole) {
			v = digit(a, index - whole) << part;
			if (part != 0 && index > whole) {
				v |= digit(a, index - whole - 1) >> (16 - part);
			}
		}
		r->digits[index] = v & 65535;
	}
	r->n = n;
	r->negative = negative;
}

// Reads a magnitude bit, numbered from the least significant bit. Out-of-range bits are zero.
pub bool bit(const t *a, size_t index) {
	return (digit(a, index / 16) & (uint32_t) 1 << (index % 16)) != 0;
}

uint32_t digit(const t *a, size_t index) {
	if (index < a->n) {
		return a->digits[index];
	}
	return 0;
}

void normalize(t *a) {
	while (a->n > 0 && a->digits[a->n - 1] == 0) {
		a->n--;
	}
	if (a->n == 0) {
		a->negative = false;
	}
}

// Reports whether the integer is negative. Zero is always nonnegative.
pub bool is_negative(const t *a) {
	return a->negative;
}

// Puts -a into r. r may equal a.
pub void negate(t *r, const t *a) {
	bool negative = !a->negative && a->n != 0;
	set(r, a);
	r->negative = negative;
}

// Compares integers. Returns -1, 0, or 1.
pub int cmp(const t *a, const t *b) {
	if (a->negative != b->negative) {
		if (a->negative) {
			return -1;
		}
		return 1;
	}
	int result = compare_magnitude(a, b);
	if (a->negative) {
		return -result;
	}
	return result;
}

int compare_magnitude(const t *a, const t *b) {
	if (a->n > b->n) {
		return 1;
	}
	if (a->n < b->n) {
		return -1;
	}
	size_t n = a->n;
	while (n > 0) {
		n--;
		if (a->digits[n] > b->digits[n]) {
			return 1;
		}
		if (a->digits[n] < b->digits[n]) {
			return -1;
		}
	}
	return 0;
}

// Puts a+b into r.
// r may equal a or b.
pub void add(t *r, const t *a, const t *b) {
	bool negative = a->negative;
	if (a->negative == b->negative) {
		add_magnitude(r, a, b);
	} else if (compare_magnitude(a, b) >= 0) {
		subtract_magnitude(r, a, b);
	} else {
		negative = b->negative;
		subtract_magnitude(r, b, a);
	}
	r->negative = negative && r->n != 0;
}

// Puts a-b into r.
// r may equal a or b.
pub void sub(t *r, const t *a, const t *b) {
	bool negative = a->negative;
	if (a->negative != b->negative) {
		add_magnitude(r, a, b);
	} else if (compare_magnitude(a, b) >= 0) {
		subtract_magnitude(r, a, b);
	} else {
		negative = !negative;
		subtract_magnitude(r, b, a);
	}
	r->negative = negative && r->n != 0;
}

void add_magnitude(t *r, const t *a, const t *b) {
	size_t n = a->n;
	if (b->n > n) {
		n = b->n;
	}
	if (n == MAX_DIGITS) { panic("big-number allocation size overflow"); }
	reserve(r, n + 1);
	uint32_t carry = 0;
	for (size_t i = 0; i < n; i++) {
		uint32_t v = digit(a, i) + digit(b, i) + carry;
		r->digits[i] = v & 65535;
		carry = v >> 16;
	}
	if (carry != 0) {
		r->digits[n++] = carry;
	}
	r->n = n;
}

// Puts |a|-|b| into r.
// Requires |a| >= |b|.
void subtract_magnitude(t *r, const t *a, const t *b) {
	size_t n = a->n;
	reserve(r, n);
	uint32_t borrow = 0;
	for (size_t i = 0; i < n; i++) {
		uint32_t v = digit(a, i) - digit(b, i) - borrow;
		r->digits[i] = v & 65535;
		borrow = v >> 31;
	}
	r->n = n;
	normalize(r);
}

// Divides the magnitude by 2^bits, truncating toward zero. r may equal a.
pub void shift_right(t *r, const t *a, size_t bits) {
	size_t length = bit_length(a);
	if (bits >= length) {
		set_int(r, 0);
		return;
	}
	size_t n = (length - bits + 15) / 16;
	reserve(r, n);
	size_t whole = bits / 16;
	size_t part = bits % 16;
	bool negative = a->negative;
	for (size_t i = 0; i < n; i++) {
		uint32_t v = digit(a, i + whole) >> part;
		if (part != 0) {
			v |= digit(a, i + whole + 1) << (16 - part);
		}
		r->digits[i] = v & 65535;
	}
	r->n = n;
	r->negative = negative;
}

// Exact signed multiplication. r may equal either input.
pub void mul(t *r, const t *a, const t *b) {
	if (a->n == 0 || b->n == 0) { set_int(r, 0); return; }
	if (a->n > MAX_DIGITS - b->n) { panic("big-number allocation size overflow"); }
	t *product = from_int(0);
	product->n = a->n + b->n;
	reserve(product, product->n);
	memset(product->digits, 0, product->n * sizeof(uint32_t));
	for (size_t i = 0; i < a->n; i++) {
		uint32_t carry = 0;
		for (size_t j = 0; j < b->n; j++) {
			uint32_t v = product->digits[i + j] + a->digits[i] * b->digits[j] + carry;
			product->digits[i + j] = v & 65535;
			carry = v >> 16;
		}
		product->digits[i + b->n] = carry;
	}
	normalize(product);
	product->negative = (a->negative != b->negative) && product->n != 0;
	set(r, product);
	free(product);
}

// Signed quotient truncated toward zero. Panics on division by zero.
pub void div(t *r, const t *a, const t *b) {
	t *quotient = from_int(0);
	t *remainder = from_int(0);
	divide_magnitude(quotient, remainder, a, b);
	quotient->negative = (a->negative != b->negative) && quotient->n != 0;
	set(r, quotient);
	free(quotient);
	free(remainder);
}

// Nonnegative remainder for a positive modulus. r may equal either input.
pub void mod(t *r, const t *a, const t *modulus) {
	if (modulus->negative) { panic("modulus must be positive"); }
	t *quotient = from_int(0);
	t *remainder = from_int(0);
	divide_magnitude(quotient, remainder, a, modulus);
	if (a->negative && remainder->n != 0) {
		subtract_magnitude(remainder, modulus, remainder);
	}
	set(r, remainder);
	free(quotient);
	free(remainder);
}

// Binary long division of magnitudes; both output temporaries start at zero.
void divide_magnitude(t *quotient, t *remainder, const t *a, const t *b) {
	if (b->n == 0) { panic("division by zero"); }
	reserve(quotient, a->n);
	if (a->n != 0) { memset(quotient->digits, 0, a->n * sizeof(uint32_t)); }
	t *one = from_int(1);
	for (size_t i = bit_length(a); i > 0; i--) {
		shift_left(remainder, remainder, 1);
		if (bit(a, i - 1)) { add(remainder, remainder, one); }
		if (compare_magnitude(remainder, b) >= 0) {
			subtract_magnitude(remainder, remainder, b);
			size_t index = (i - 1) / 16;
			quotient->digits[index] |= (uint32_t) 1 << ((i - 1) % 16);
			if (quotient->n <= index) { quotient->n = index + 1; }
		}
	}
	free(one);
}
