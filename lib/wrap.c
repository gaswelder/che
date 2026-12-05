#import writer

// Wraps output into lines.
typedef {
	writer.t *out;
	size_t width, column;
} wrap_writer_t;

pub writer.t *new(writer.t *out, size_t width) {
	if (width == 0) { panic("line width must be positive"); }
	wrap_writer_t *s = calloc!(1, sizeof(wrap_writer_t));
	s->out = out;
	s->width = width;
	return writer.new(s, write_wrapped, OS.free);
}

int write_wrapped(void *ctx, const uint8_t *data, size_t size) {
	wrap_writer_t *s = ctx;
	size_t pos = 0;
	while (pos < size) {
		size_t n = min(size - pos, s->width - s->column);
		int written = writer.write(s->out, data + pos, n);
		if (written <= 0) {
			panic("write failed");
		}
		pos += written;
		s->column += written;
		if (s->column == s->width) { newline(s); }
	}
	return pos;
}

void newline(wrap_writer_t *s) {
	if (writer.writebyte(s->out, '\n') != 1) {
		panic("write failed");
	}
	s->column = 0;
}

// Finishes the last line and frees the writer.
pub void close(writer.t *w) {
	wrap_writer_t *s = w->data;
	if (s->column > 0) { newline(s); }
	writer.free(w);
}
