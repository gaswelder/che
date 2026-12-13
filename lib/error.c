pub typedef {
	bool set;
	char msg[100];
} t;

// Returns a successful result with no error.
pub t ok() {
	t err = {};
	return err;
}

pub void set(t *err, const char *fmt, ...) {
	va_list args = {};
	va_start(args, fmt);
	vsnprintf(err->msg, sizeof(err->msg), fmt, args);
	va_end(args);
	err->set = true;
}

// Creates an error with a formatted message.
pub t new(const char *fmt, ...) {
	t err = { .set = true };
	va_list args = {};
	va_start(args, fmt);
	vsnprintf(err.msg, sizeof(err.msg), fmt, args);
	va_end(args);
	return err;
}
