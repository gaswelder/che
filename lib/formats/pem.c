#import error
#import ascii
#import reader
#import linereader
#import enc/base64
#import wrap
#import writer

pub typedef {
	linereader.t *lr;
	bool ended;
	char *label;
	uint8_t *data;
	size_t size;
	size_t label_capacity;
	size_t data_capacity;
} reader_t;

// Returns a new PEM reader.
pub reader_t *newreader(reader.t *in) {
	reader_t *r = calloc!(1, sizeof(reader_t));
	r->lr = linereader.new(in);
	return r;
}

// Decodes the next PEM entry, leaving err unchanged at EOF.
pub bool next(reader_t *r, error.t *err) {
	if (err->set) { return false; }
	if (r->label) { r->label[0] = 0; }
	r->size = 0;
	if (r->ended) { return false; }
	r->ended = true;
	char *line = NULL;

	//
	// Find the begin marker
	//
	while (true) {
		if (!linereader.read(r->lr)) { return false; }
		line = linereader.line(r->lr);
		if (ascii.starts_with(line, "-----BEGIN ")) { break; }
	}
	ascii.rtrim(line, "\r\n");

	//
	// extract label name
	//
	const char *begin = line + 11;
	const char *end = strstr(begin, "-----");
	if (!end || end == begin || end[5] != 0) {
		error.set(err, "invalid PEM begin label");
		return false;
	}
	size_t label_len = end - begin;
	r->label = reserve(r->label, &r->label_capacity, label_len + 1);
	memcpy(r->label, begin, label_len);
	r->label[label_len] = 0;

	//
	// Collect payload lines.
	//
	size_t capacity = 4096;
	char *payload = calloc!(capacity, 1);
	size_t len = 0;
	while (true) {
		if (!linereader.read(r->lr)) {
			error.set(err, "missing PEM end boundary");
			free(payload);
			return false;
		}
		line = linereader.line(r->lr);
		ascii.trim(line);
		if (ascii.starts_with(line, "-----END ")) { break; }
		size_t n = strlen(line);
		payload = reserve(payload, &capacity, len + n + 1);
		memcpy(payload + len, line, n + 1);
		len += n;
	}

	//
	// Assert we're at the correct end marker.
	//
	if (!ascii.starts_with(line + 9, r->label)
		|| strcmp(line + 9 + label_len, "-----") != 0) {
		error.set(err, "mismatched PEM end boundary");
		free(payload);
		return false;
	}

	//
	// Decode the payload.
	//
	reader.t *in = reader.string(payload);
	base64.decoder_t *decoder = base64.newdecoder(in);
	size_t size = (len + 3) / 4 * 3 + 1;
	r->data = reserve(r->data, &r->data_capacity, size);
	r->size = base64.decode(decoder, r->data, size);
	base64.freedecoder(decoder);
	reader.free(in);
	free(payload);
	r->ended = false;
	return true;
}

void *reserve(void *buf, size_t *capacity, size_t size) {
	if (size > *capacity) {
		*capacity = max(*capacity * 2, size);
		buf = realloc(buf, *capacity);
		if (!buf) { panic("could not allocate PEM contents"); }
	}
	return buf;
}

// Frees the PEM reader, leaving its input open.
pub void closereader(reader_t *r) {
	linereader.free(r->lr);
	free(r->label);
	free(r->data);
	free(r);
}

// Writes data to out as a PEM block.
pub void write(writer.t *out, const char *label, const uint8_t *data, size_t size, error.t *err) {
	if (err->set) {
		return;
	}
	if (!label[0] || strchr(label, '\r') || strchr(label, '\n') || strstr(label, "-----")) {
		error.set(err, "invalid label");
		return;
	}
	writestr(out, "-----BEGIN ", err);
	writestr(out, label, err);
	writestr(out, "-----\n", err);
	if (err->set) { return; }
	writer.t *w = wrap.new(out, 64);
	base64.encoder_t *encoder = base64.newencoder(w);
	base64.encode(encoder, data, size);
	base64.closeencoder(encoder);
	wrap.close(w);
	writestr(out, "-----END ", err);
	writestr(out, label, err);
	writestr(out, "-----\n", err);
}

void writestr(writer.t *out, const char *data, error.t *err) {
	if (err->set) {
		return;
	}
	size_t size = strlen(data);
	int n = writer.write(out, (uint8_t *) data, size);
	if (n < 0 || (size_t) n != size) {
		error.set(err, "could not write PEM");
	}
}
