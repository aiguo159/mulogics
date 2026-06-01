## boost::asio::tls

A TLS (Transport Layer Security) layer for Boost.Asio that supports two
backends — **mbedTLS** and **BoringSSL** — selectable at compile time.  The
stream interface is modelled after `boost::asio::ssl::stream` but the backend
is a template parameter, so both backends can coexist in the same binary.

---

### Background: boost::asio::ssl

The Boost library ships `boost::asio::ssl`, a TLS stream built on OpenSSL.
This implementation draws inspiration from it and shares structural
similarities (the `detail/` split, async-op objects), but replaces OpenSSL
with lighter, more security-focused libraries and removes several layers of
indirection.

---

### Backends

| Backend  | Header                          | Bundle struct           |
|----------|---------------------------------|-------------------------|
| mbedTLS  | `boost/asio/tls_mbedtls.hpp`   | `boost::asio::tls_mbedtls`  |
| BoringSSL| `boost/asio/tls_boringssl.hpp` | `boost::asio::tls_boringssl` |

Each backend is exposed as a **bundle struct** — a plain `struct` whose nested
type aliases and static members mirror each other so that backend-generic code
can be written with a single type alias:

```cpp
#include "boost/asio/tls_mbedtls.hpp"
using tls = boost::asio::tls_mbedtls;   // swap to tls_boringssl anytime

tls::context  ctx;
ctx.setup(tls::endpoint_type::tls_client, tls::context::verify_must);

boost::system::error_code ec;
tls::ca_cert_loader::load_system(ctx, ec);

boost::asio::io_context ioc;
tls::stream<boost::asio::ip::tcp::socket> sock(ioc, ctx);
```

Using a `struct` (rather than a `namespace`) means the bundle can be passed as
a template argument:

```cpp
template <typename Tls>
void setup(typename Tls::context& ctx) { ... }

setup<boost::asio::tls_mbedtls>(ctx);
```

#### Bundle struct members

| Member | Description |
|--------|-------------|
| `context` | TLS configuration context (shared across sessions) |
| `verify_context` | Per-handshake verification context passed to callbacks |
| `rfc2818_verification` | RFC 2818 hostname checker |
| `host_name_verification` | Convenience wrapper around `rfc2818_verification` |
| `ca_cert_loader` | Loads CA certificates from file, directory, or OS trust store |
| `stream<S>` | Alias for `tls::stream<S, backend_type>` |
| `backend_type` | The underlying backend trait struct |
| `backend` | `tls::backend_id` compile-time constant (`mbedtls` or `boringssl`) |
| `is_mbedtls()` / `is_boringssl()` | Convenience constexpr predicates |

#### Backend discrimination

```cpp
if constexpr (tls::backend == boost::asio::tls::backend_id::mbedtls) { ... }
// or
if (tls::is_boringssl()) { ... }
```

---

### File Structure

```
boost/asio/
  tls_mbedtls.hpp          ← entry point: tls_mbedtls bundle struct
  tls_boringssl.hpp         ← entry point: tls_boringssl bundle struct

  tls/
    handshake_type.hpp      ← enum class handshake_type { client, server }
    backend_id.hpp          ← enum class backend_id { mbedtls, boringssl }
    error.hpp               ← tls error codes (boost::asio::error::tls_errors)
    host_name_verification.hpp  ← tls::host_name_verification<Backend>
    stream.hpp              ← tls::stream<Stream, Backend>

    backend/
      mbedtls.hpp           ← mbedtls_backend trait struct (aggregates all below)
      boringssl.hpp         ← boringssl_backend trait struct

      mbedtls/
        types.hpp           ← mbedtls native types; endpoint_type enum
        error.hpp / .ipp
        verify_context.hpp  ← wraps (mbedtls_x509_crt*, depth, flags*)
        x509_cert_ctxt.hpp  ← owns a mbedtls_x509_crt chain
        conf_ctxt.hpp       ← TLS configuration context (setup, CA, debug fn)
        engine.hpp          ← per-connection TLS engine
        ca_cert_loader.hpp  ← load_system / load_file / load_dir
        rfc2818_verification.hpp / impl/
        host_name_verification.hpp

      boringssl/
        error.hpp / .ipp
        verify_context.hpp  ← wraps X509_STORE_CTX*
        context.hpp         ← wraps SSL_CTX*
        engine.hpp          ← per-connection TLS engine
        ca_cert_loader.hpp  ← load_system / load_file / load_dir
        rfc2818_verification.hpp / impl/

    detail/                 ← backend-agnostic async-op building blocks
      stream_core.hpp
      handshake_op.hpp
      shutdown_op.hpp
      read_op.hpp
      write_op.hpp
      io.hpp

    certs/                  ← embedded test certificates (PEM, C arrays)
    utils/                  ← command-line diagnostic tools (see below)
```

---

### Dependency Layers

```
tls_mbedtls.hpp / tls_boringssl.hpp   (bundle structs — user entry point)
        |
        +-- backend/mbedtls.hpp or backend/boringssl.hpp  (backend trait)
        |        |
        |        +-- backend/mbedtls/*  or  backend/boringssl/*
        |               (conf_ctxt / context, engine, ca_cert_loader, ...)
        |
        +-- tls/stream.hpp             (stream<Stream, Backend>)
        |        |
        |        +-- tls/detail/*      (handshake_op, io, stream_core, ...)
        |
        +-- tls/host_name_verification.hpp
        +-- tls/error.hpp
        +-- tls/handshake_type.hpp
        +-- tls/backend_id.hpp
```

---

### Bazel Targets

| Target | Description |
|--------|-------------|
| `//boost/asio:tls_mbedtls` | mbedTLS bundle (main entry point) |
| `//boost/asio:tls_boringssl` | BoringSSL bundle (main entry point) |
| `//boost/asio/tls/backend:mbedtls_backend` | mbedTLS backend aggregate |
| `//boost/asio/tls/backend:boringssl_backend` | BoringSSL backend aggregate |
| `//boost/asio/tls/backend/mbedtls:conf_ctxt` | configuration context only |
| `//boost/asio/tls/backend/mbedtls:engine` | per-connection engine only |
| `//boost/asio/tls/backend/mbedtls:ca_cert_loader` | CA loader only |
| `//boost/asio/tls/backend/boringssl:context` | SSL_CTX wrapper only |
| `//boost/asio/tls/backend/boringssl:engine` | per-connection engine only |
| `//boost/asio/tls/backend/boringssl:ca_cert_loader` | CA loader only |

Prefer `//boost/asio:tls_mbedtls` or `//boost/asio:tls_boringssl` for
application code. The granular targets in `backend/mbedtls/` and
`backend/boringssl/` are useful when only part of a backend is needed (e.g.,
a unit test that only exercises `conf_ctxt`).

---

### Utility Tools (`tls/utils/`)

| Binary | Backend | Description |
|--------|---------|-------------|
| `ca_chk_mbt` | mbedTLS | Connect to a host, perform TLS handshake, print cert chain |
| `ca_chk_bsl` | BoringSSL | Same, BoringSSL backend |
| `ca_list_mbt` | mbedTLS | Load a CA bundle or directory and print all certificates |
| `ca_list_bsl` | BoringSSL | Same, BoringSSL backend |

All tools default to the OS system trust store when no `--ca_file`/`--ca_dir`
flag is given.

```
ca_chk_mbt  --host www.example.com [--port 443] [--ca_file bundle.pem]
ca_list_mbt [--ca_file bundle.pem | --ca_dir /etc/ssl/certs] [--verbose]
```

---

### Tests and Sanity Binaries

| Target | Description |
|--------|-------------|
| `//boost/asio/tls:stream_test` | Both backends in one TU |
| `//boost/asio/tls:error_test` | TLS error codes |
| `//boost/asio/tls:rfc2818_verification_test` | RFC 2818 hostname matching, both backends |
| `//boost/asio/tls/backend/mbedtls:engine_test` | mbedTLS engine |
| `//boost/asio/tls/backend/mbedtls:conf_ctxt_test` | mbedTLS configuration context |
| `//boost/asio/tls/backend/boringssl:engine_test` | BoringSSL engine |
| `//boost/asio/tls:stream_sanity` | Sync TLS connect, both backends (runtime flag) |
| `//boost/asio/tls:async_stream_sanity` | Async TLS connect, both backends |
| `//boost/asio/tls/backend/mbedtls:conf_ctxt_sanity` | Raw mbedTLS sanity check |
