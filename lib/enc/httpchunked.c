#import reader
#import scanner

typedef {
	reader.t *in; // raw source
	bool chunk_in_progress; // whether we're reading a chunk
	size_t remaining; // how many of current chunk left to read
	bool done; // whether the stream has ended
	char line[4096]; // line buffer
} chunked_t;

pub reader.t *newreader(reader.t *in) {
	chunked_t *c = calloc!(1, sizeof(chunked_t));
	c->in = in;
	return reader.new(c, chunked_read, OS.free);
}

int chunked_read(void *ctx, uint8_t *buf, size_t size) {
	chunked_t *c = ctx;
	if (c->done) {
		return EOF;
	}
	if (size == 0) { 
		panic("zero buffer");
	}
	if (!c->chunk_in_progress) {
		c->chunk_in_progress = true;
		c->remaining = read_length(c);
		// Zero-length chunk means end of stream.
		if (c->remaining == 0) {
			c->done = true;
		}
	}
	int n = 0;
	if (c->remaining > 0) {
		n = reader.read(c->in, buf, min(size, c->remaining));
		if (n <= 0) {
			panic("reader failed");
		}
		c->remaining -= n;
	}
	if (c->remaining == 0) {
		// Every chunk is terminated by an empty line.
		if (!read_line(c->in, c->line, sizeof(c->line))) {
			panic("failed to read line");
		}
		if (c->line[0] != 0) {
			panic("expected an empty line, after chunk, got %s", c->line);
		}
		c->chunk_in_progress = false;
	}
	return n;
}

uint64_t read_length(chunked_t *c) {
	if (!read_line(c->in, c->line, sizeof(c->line))) {
		panic("failed to read line");
	}
	scanner.t *s = scanner.from_str(c->line);
	uint64_t length = 0;
	if (!scanner.read_hex(s, &length)) {
		scanner.free(s);
		panic("invalid HTTP chunk size");
	}
	if (scanner.more(s)) {
		panic("unexpected data after HTTP chunk size");
	}
	scanner.free(s);
	return length;
}

bool read_line(reader.t *r, char *line, size_t len) {
	size_t n = 0;
	while (true) {
		int c = reader.read1(r);
		if (c == EOF) {
			return false;
		}
		if (c == '\r') {
			line[n] = 0;
			if (reader.read1(r) != '\n') {
				panic("expected \n after \r");
			}
			return true;
		}
		if (n + 1 == len) {
			// +1 because we want to terminate with zero.
			panic("HTTP line exceeds buffer size: %zu", len);
		}
		line[n++] = c;
	}
}
