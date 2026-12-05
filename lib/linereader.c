#import reader

// Reads ascii lines from a reader.
pub typedef {
	reader.t *in;
	char *buf;
	size_t bufsize;
	bool ended;
} t;

// Returns a new line reader.
pub t *new(reader.t *in) {
	t *r = calloc!(1, sizeof(t));
	r->in = in;
	r->bufsize = 4096;
	r->buf = calloc!(r->bufsize, 1);
	return r;
}

// Reads the next line into b.
// Returns false if there is nothing more to read.
pub bool read(t *b) {
	size_t len = 0;
	b->buf[0] = '\0';
	if (b->ended) {
		return false;
	}
	while (true) {
		int c = reader.read1(b->in);
		if (c == EOF) {
			b->ended = true;
			break;
		}
		if (len + 2 > b->bufsize) {
			b->bufsize *= 2;
			b->buf = realloc(b->buf, b->bufsize);
			if (!b->buf) {
				panic("failed to allocate memory");
			}
		}
		b->buf[len++] = c;
		if (c == '\n') {
			break;
		}
	}
	b->buf[len] = '\0';
	return len > 0;
}

// Returns a pointer to the memory with the line.
pub char *line(t *b) {
	return b->buf;
}

// Frees the instance.
pub void free(t *b) {
	OS.free(b->buf);
	OS.free(b);
}
