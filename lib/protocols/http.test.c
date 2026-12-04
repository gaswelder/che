#import protocols/http
#import error
#import ioutil
#import reader
#import test
#import writer

int main() {
	request();
	response();
	return test.fails();
}

void request() {
	http.request_t r = {};

	reader.t *re = reader.string("GET /path/blog/file1.html?a=1&b=2 HTTP/1.0\r\n"
        "Host: example.net\r\n"
        "Accept: application/json; charset=utf-8\r\n\r\n");
    test.truth("parsing", http.read_request(re, &r));
	reader.free(re);

	test.streq(r.method, "GET");
	test.streq(r.uri, "/path/blog/file1.html?a=1&b=2");
	test.streq(r.version, "HTTP/1.0");

	test.streq(r.path, "/path/blog/file1.html");
	test.streq(r.query, "a=1&b=2");
	test.streq(r.filename, "file1.html");

	http.header_t *h = http.get_header(&r, "Accept");
	test.streq(h->name, "Accept");
	test.streq(h->value, "application/json; charset=utf-8");
}

void response() {
	const char *data = "HTTP/1.1 200 OK\r\n"
		"Date: Wed, 11 Sep 2024 21:14:21 GMT\r\n"
		"Connection: keep-alive\r\n"
		"Keep-Alive: timeout=5\r\n"
		"Content-Length: 116\r\n"
		"\r\n"
		"d8:completei0e10:incompletei1e8:intervali600e5:peersld2:ip9:127.0.0.17:peer id20:123456789012345678904:porti6881eeee";
	http.response_t r = {};
	reader.t *re = reader.string(data);
	http.read_response_head(re, &r);
	test.streq(http.get_res_header(&r, "Keep-Alive"), "timeout=5");
	test.streq(http.get_res_header(&r, "Content-Length"), "116");
	test.streq(http.get_res_header(&r, "content-length"), "116");
	error.t err = {};
	reader.t *body = http.response_body(re, &r, &err);
	if (!body) {
		panic("null body");
	}
	uint8_t data[117] = {};
	writer.t *out = writer.static_buffer(data, sizeof(data) - 1);
	test.truth("body length", ioutil.rwpipe(body, out) == 116);
	test.streq((char *) data, "d8:completei0e10:incompletei1e8:intervali600e5:peersld2:ip9:127.0.0.17:peer id20:123456789012345678904:porti6881eeee");
	writer.free(out);
	reader.free(body);
	reader.free(re);
}
