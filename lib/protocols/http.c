#import enc/urlencode
#import enc/httpchunked
#import ioutil
#import error
#import lists/mime
#import os/fs
#import os/net
#import reader
#import scanner
#import strbuilder
#import ascii
#import writer

pub enum {
	UNKNOWN_METHOD = 0,
	GET = 1,
	POST = 2,
	HEAD,
}

/*
 * Given a method name string returns the method's enum value.
 * Returns UNKNOWN_METHOD (=0) if the string doesn't match any method.
 */
pub int method_from_string(const char *s) {
	if (ascii.casecmp(s, "GET")) {
		return GET;
	}
	if (ascii.casecmp(s, "POST")) {
		return POST;
	}
	if (ascii.casecmp(s, "HEAD")) {
		return HEAD;
	}
	return UNKNOWN_METHOD;
}

pub typedef {
	char name[1024];
	char value[1024];
} header_t;

pub typedef {
	char name[1024];
	char value[1024];
	size_t valuelen;
} kv_t;

pub typedef {
	char version[10]; // "HTTP/1.0"
	char method[10]; // GET
	char path[1024]; // /img/index.html
	kv_t params[100]; // ?a=123&b=foo
	size_t nparams;
	header_t headers[100]; // Accept: */*
	size_t nheaders;

	// ...
	int err;
	char uri[1024];
	char filename[1024];
	char query[1024];
} request_t;

pub typedef {
	char version[10]; // "HTTP/1.0"
	int status; // 200
	header_t headers[100]; // Content-Type: text/html
	size_t nheaders;

} response_t;

// Returns a new instance of a request.
// The caller must call freereq when done.
pub request_t *newreq(int method, const char *path) {
	request_t *r = calloc!(1, sizeof(request_t));
	const char *methodstring = NULL;
	switch (method) {
		case GET: { methodstring = "GET"; }
		case POST: { methodstring = "POST"; }
		case HEAD: { methodstring = "HEAD"; }
		default: {
			panic("unknown HTTP method: %d", method);
		}
	}
	strcpy(r->method, methodstring);
	strcpy(r->uri, path);
	strcpy(r->version, "HTTP/1.1");
	return r;
}

pub void freereq(request_t *r) {
	free(r);
}

pub void reqparams(request_t *r, const char *name, *value) {
	reqparam(r, name, value, strlen(value));
}

pub void reqparam(request_t *r, const char *name, const char *data, size_t datalen) {
	kv_t *h = &r->params[r->nparams++];
	strcpy(h->name, name);
	memcpy(h->value, data, datalen);
	h->valuelen = datalen;
}

pub bool set_header(request_t *r, const char *name, *value) {
	header_t *h = &r->headers[r->nheaders++];
	strcpy(h->name, name);
	strcpy(h->value, value);
	return true;
}

// Writes request r to writer w.
// Returns the number of bytes written or -1 on error.
pub int write_request(writer.t *w, request_t *r, error.t *err) {
	if (err->set) {
		return -1;
	}
	strbuilder.str *sb = strbuilder.new();

	// GET /foo
	strbuilder.addf(sb, "%s %s", r->method, r->uri);

	// Query params
	for (size_t i = 0; i < r->nparams; i++) {
		if (i == 0) {
			strbuilder.adds(sb, "?");
		} else {
			strbuilder.adds(sb, "&");
		}
		kv_t *param = &r->params[i];
		strbuilder.adds(sb, param->name);
		strbuilder.adds(sb, "=");

		uint8_t tmp[1000] = {};
		writer.t *w2 = writer.static_buffer(tmp, sizeof(tmp));
		urlencode.write(w2, param->value, param->valuelen);
		writer.free(w2);

		strbuilder.adds(sb, (char *) tmp);
	}

	strbuilder.adds(sb, " ");
	strbuilder.adds(sb, r->version);
	strbuilder.adds(sb, "\r\n");

	// Headers.
	for (size_t i = 0; i < r->nheaders; i++) {
		header_t *h = &r->headers[i];
		strbuilder.adds(sb, h->name);
		strbuilder.adds(sb, ": ");
		strbuilder.adds(sb, h->value);
		strbuilder.adds(sb, "\r\n");
	}

	strbuilder.adds(sb, "\r\n");

	const char *s = strbuilder.str_raw(sb);
	int len = writer.write(w, (uint8_t *) s, strlen(s));
	bool ok = (len == (int)strlen(s));
	strbuilder.free(sb);
	if (!ok) {
		error.set(err, "failed to write HTTP request");
		return -1;
	}
	return len;
}

pub header_t *get_header(request_t *r, const char *name) {
	header_t *h = NULL;
	for (size_t i = 0; i < r->nheaders; i++) {
		h = &r->headers[i];
		if (!strcmp(name, h->name)) {
			return h;
		}
	}
	return NULL;
}

pub const char *get_res_header(response_t *r, const char *name) {
	header_t *h = NULL;
	for (size_t i = 0; i < r->nheaders; i++) {
		h = &r->headers[i];
		if (ascii.casecmp(name, h->name)) {
			return h->value;
		}
	}
	return NULL;
}

bool parse_query(request_t *r) {
	// Read full path
	char *pathp = r->path;
	const char *p = r->uri;
	while (*p != '\0' && *p != '?') {
		*pathp++ = *p++;
	}

	// Read query string
	if (*p == '?') {
		p++;
		char *qsp = r->query;
		while (*p != '\0') {
			*qsp++ = *p++;
		}
	}

	// Extract filename from path. "/path/blog/file1.html" ==> "file1.html"
	const char *filename = strrchr(r->path, '/');
	if (filename) {
		if (*filename == '/') {
			filename++;
		}
		strcpy(r->filename, filename);
	}
	return true;
}

// Reads the status line and headers into res.
pub void read_response_head(reader.t *r, response_t *res) {
	char line[4096] = {};
	bool has_length = false;
	bool has_encoding = false;
	if (!read_line(r, line, sizeof(line))) {
		panic("failed to read status line");
	}
	if (!parse_status_line(line, res)) {
		panic("failed to parse status line");
	}
	while (true) {
		if (!read_line(r, line, sizeof(line))) {
			panic("failed to read header line");
		}
		// Empty line means end of headers.
		if (line[0] == 0) {
			break;
		}
		if (res->nheaders == nelem(res->headers)) {
			panic("too many response headers");
		}
		header_t *h = &res->headers[res->nheaders++];
		if (!parse_header(line, h)) {
			panic("failed to parse header");
		}
		if (ascii.casecmp(h->name, "Content-Length")) {
			if (has_length) { panic("repeated HTTP Content-Length"); }
			has_length = true;
		}
		if (ascii.casecmp(h->name, "Transfer-Encoding")) {
			if (has_encoding) { panic("repeated HTTP Transfer-Encoding"); }
			has_encoding = true;
		}
	}
	if (has_length && has_encoding) {
		panic("HTTP response contains both Content-Length and Transfer-Encoding");
	}
}

bool parse_status_line(const char *line, response_t *r) {
	// HTTP/1.1
	for (int i = 0; i < 8; i++) {
		if (*line == 0) {
			return false;
		}
		r->version[i] = *line++;
	}
	r->version[8] = 0;
	if (strcmp(r->version, "HTTP/1.0") && strcmp(r->version, "HTTP/1.1")) {
		return false;
	}

	// space
	if (*line != ' ') {
		return false;
	}
	line++;

	// 200
	r->status = 0;
	for (int i = 0; i < 3; i++) {
		int n = ascii.num_from_ascii(*line);
		if (n < 0) {
			return false;
		}
		r->status = r->status * 10 + n;
		line++;
	}
	if (r->status < 100 || r->status > 599) {
		panic("invalid HTTP status code: %d", r->status);
	}

	// space
	if (*line != ' ') {
		return false;
	}
	line++;

	// Ignore the rest of the line.
	return true;
}

bool parse_header(const char *line, header_t *h) {
	// name
	size_t n = 0;
	while (*line != 0 && *line != ':') {
		if (n + 1 == sizeof(h->name)) {
			panic("HTTP header name buffer too small");
		}
		h->name[n++] = *line++;
	}
	h->name[n] = 0;

	// colon
	if (n == 0 || *line != ':') {
		return false;
	}
	line++;

	// space
	if (*line != ' ') {
		return false;
	}
	line++;

	// value
	n = 0;
	while (*line != 0) {
		if (n + 1 == sizeof(h->value)) {
			panic("HTTP header value buffer too small");
		}
		h->value[n++] = *line++;
	}
	h->value[n] = 0;
	return true;
}

// Returns a reader for the response body.
pub reader.t *response_body(reader.t *r, response_t *head, error.t *err) {
	if (err->set) { return NULL; }
	if (head->status < 200) {
		error.set(err, "expected status >= 200");
		return NULL;
	}
	if (head->status == 204 || head->status == 304) {
		return ioutil.limitreader(r, 0);
	}

	// read_response_head rejects conflicting framing headers.
	const char *encoding = get_res_header(head, "Transfer-Encoding");
	if (encoding) {
		if (!ascii.casecmp(encoding, "chunked")) {
			error.set(err, "unsupported Transfer-Encoding: %s", encoding);
			return NULL;
		}
		return httpchunked.newreader(r);
	}

	// If content-length is given, then it's easy.
	const char *lenstr = get_res_header(head, "Content-Length");
	if (lenstr) {
		scanner.t *s = scanner.from_str(lenstr);
		uint64_t length = 0;
		bool valid = scanner.read_uint(s, &length) && !scanner.more(s);
		scanner.free(s);
		if (!valid) {
			error.set(err, "invalid Content-Length: %s", lenstr);
			return NULL;
		}
		return ioutil.limitreader(r, length);
	}

	// If no body info present, assume "read until EOF".
	return reader.new(r, response_body_read, NULL);
}

int response_body_read(void *ctx, uint8_t *data, size_t size) {
	return reader.read(ctx, data, size);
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

// Reads a request, without the body, from a reader into the request r.
// Returns true on success.
pub bool read_request(reader.t *br, request_t *r) {
	memset(r, 0, sizeof(request_t));
	scanner.t *b = scanner.new(br);

	// GET /path/blog/file1.html?a=1&b=2 HTTP/1.0\r\n
	bool ok = true
		&& scanner.read_until(b, ' ', r->method, sizeof(r->method))
		&& scanner.buf_skip(b, ' ')
		&& scanner.read_until(b, ' ', r->uri, sizeof(r->uri))
		&& scanner.buf_skip(b, ' ')
		&& scanner.read_until(b, '\r', r->version, sizeof(r->version))
		&& scanner.skip_literal(b, "\r\n");
	ok = ok && parse_query(r);

	// Header: Value\r\n ...
	while (ok) {
		// Empty line terminates the headers list.
		if (scanner.skip_literal(b, "\r\n")) {
			break;
		}

		header_t *h = &r->headers[r->nheaders];
		ok = true
			&& scanner.read_until(b, ':', h->name, sizeof(h->name))
			&& scanner.skip_literal(b, ": ")
			&& scanner.read_until(b, '\r', h->value, sizeof(h->value))
			&& scanner.skip_literal(b, "\r\n");
		if (ok) r->nheaders++;
	}
	scanner.free(b);
    return ok;
}

pub void write_404(request_t *req, net.conn_t *conn) {
	const char *msg = "The file was not found on the server.";
	char buf[1000] = {};
	sprintf(buf,
        "%s 404 Not Found\n"
        "Content-Length: %ld\n"
        "Content-Type: text/plain\n"
        "\n"
        "\n"
        "%s",
        req->version,
        strlen(msg),
        msg
    );
    int r = net.write(conn, buf, strlen(buf));
	if (r < 0) {
		panic("net write failed");
	}
}

pub void write_405(request_t *req, net.conn_t *conn) {
	const char *msg = "This method is not allowed for this path.";
	char buf[1000] = {};
    sprintf(buf,
        "%s 405 Method Not Allowed\n"
        "Content-Length: %ld\n"
        "Content-Type: text/plain\n"
        "\n"
        "\n"
        "%s",
        req->version,
        strlen(msg),
        msg
    );
    int r = net.write(conn, buf, strlen(buf));
	if (r < 0) {
		panic("net write failed");
	}
}

pub void write_501(request_t *req, net.conn_t *conn) {
	const char *msg = "method not implemented\n";
	char buf[1000] = {};
    sprintf(buf,
        "%s 501 Not Implemented\n"
        "Content-Length: %ld\n"
        "Content-Type: text/plain\n"
        "\n"
        "\n"
        "%s",
        req->version,
        strlen(msg),
        msg
    );
    int r = net.write(conn, buf, strlen(buf));
	if (r < 0) {
		panic("net write failed");
	}
}

pub void serve_text(request_t *req, net.conn_t *conn, const char *s, *content_type) {
	char buf[1000] = {};
	sprintf(buf, "%s 200 OK\n"
		"Content-Length: %ld\n"
		"Content-Type: %s\n"
		"\n",
		req->version,
		strlen(s),
		content_type);
	if (net.write(conn, buf, strlen(buf)) < 0) {
		panic("net write failed");
	}
	if (net.write(conn, s, strlen(s)) < 0) {
		panic("net write failed");
	}
}

pub void servefile(request_t *req, net.conn_t *conn, const char *filepath) {
	const char *ext = fs.fileext(filepath);
	const char *content_type = mime.lookup(ext);
	if (content_type == NULL) {
		content_type = "text/plain";
	}
	size_t filesize = 0;
	if (!fs.filesize(filepath, &filesize)) {
		panic("failed to get file size");
	}
	char buf[1000] = {};
	sprintf(buf, "%s 200 OK\n"
		"Content-Length: %ld\n"
		"Content-Type: %s\n"
		"\n",
		req->version,
		filesize,
		content_type);
	if (net.write(conn, buf, strlen(buf)) < 0) {
		panic("net write failed");
	}

	FILE *f = fopen(filepath, "rb");
	if (!f) {
		panic("oops");
	}

	while (true) {
		char tmp[4096] = {};
		size_t n = fread(tmp, 1, 4096, f);
		if (n == 0) {
			break;
		}
		int r = net.write(conn, tmp, n);
		if (r < 0) {
			panic("net write failed");
		}
	}
	fclose(f);
}
