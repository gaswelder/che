#import reader
#import writer
#import error

// Pipes everything from reader r to writer w.
// Returns the number of bytes written or a negative error code.
pub int64_t rwpipe(reader.t *r, writer.t *w) {
	uint8_t buf[4096];
	int64_t total = 0;
	while (true) {
		int n = reader.read(r, buf, sizeof(buf));
		if (n == EOF) {
			break; // OK
		}
		if (n < 0) {
			return n; // some error
		}
		size_t pos = 0;
		while (pos < (size_t) n) {
			int wr = writer.write(w, buf + pos, (size_t) n - pos);
			if (wr <= 0) {
				return -1;
			}
			pos += (size_t) wr;
			total += (int64_t) wr;
		}
	}
	return total;
}

// Copies exactly count bytes from r to w.
pub void copy_exact(reader.t *r, writer.t *w, size_t count, error.t *err) {
	if (err->set) {
		return;
	}
	uint8_t buf[4096];
	while (true) {
		if (count == 0) {
			break;
		}
		size_t size = min(count, sizeof(buf));
		int n = reader.read(r, buf, size);
		if (n <= 0) {
			error.set(err, "failed to read remaining %zu bytes", count);
			return;
		}
		if (writer.write(w, buf, n) != n) {
			error.set(err, "failed to write");
			return;
		}
		count -= n;
	}
}
