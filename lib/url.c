#import error
#import scanner

pub typedef {
	char scheme[10];
	char hostname[254];
	char port[10];
	char path[1024];
} t;

// Parses URL string s and returns the parsed struct.
// Sets err for invalid input.
pub t parse(const char *s, error.t *err) {
	if (err->set) {
		t r = {};
		return r;
	}
	scanner.t *b = scanner.from_str(s);
	t r = parse_inner(b, err);
	scanner.free(b);
	return r;
}

t parse_inner(scanner.t *b, error.t *err) {
	t r = {};

	// http
	if (!scanner.read_until(b, ':', r.scheme, sizeof(r.scheme))) {
		error.set(err, "failed to parse scheme");
		return r;
	}
	// ://
	if (!scanner.skip_literal(b, "://")) {
		error.set(err, "failed to parse scheme");
		return r;
	}

	// hostname
	size_t n = 0;
	while (scanner.more(b) && !strchr(":/?#", scanner.peek(b))) {
		if (n == sizeof(r.hostname) - 1) {
			error.set(err, "component too long");
			break;
		}
		r.hostname[n++] = scanner.get(b);
	}
	r.hostname[n] = 0;
	if (r.hostname[0] == 0) {
		error.set(err, "missing hostname");
		return r;
	}

	// :port
	if (scanner.eat(b, ':')) {
		int i = 0;
		while (isdigit(scanner.peek(b))) {
			if (i + 1 == sizeof(r.port)) {
				error.set(err, "port too long");
				return r;
			}
			r.port[i++] = scanner.get(b);
		}
		if (i == 0) {
			error.set(err, "missing URL port");
			return r;
		}
	}

	// path
	r.path[0] = '/';
	if (scanner.peek(b) == '/') {
		int i = 0;
		while (scanner.more(b) && scanner.peek(b) != '#') {
			if (i + 1 == sizeof(r.path)) {
				error.set(err, "path too long");
				return r;
			}
			r.path[i++] = scanner.get(b);
		}
	}

	// ignore the "#" and the rest.
	return r;
}
