# Design, Implementation, and Usage of `boost::asio::tls`

`boost::asio::tls` is a modern, asynchronous C++ TLS wrapper deeply integrated with Boost.Asio but powered by the lightweight [mbedTLS](https://tls.mbed.org/) cryptography engine. It is modeled structurally after `boost::asio::ssl` (which binds OpenSSL) but heavily modified to fit modern networking standards, tight memory constraints, and high-concurrency multi-tenant backend bounds.

---

## 1. Design Overview

The architecture divides responsibilities across three discrete layers to separate transport I/O from cryptographic state calculations:

1. **`tls::conf_ctxt` (Configuration Context)** 
   The factory and configuration state defining a specific TLS tenant. It owns the TLS protocol settings (e.g., modern TLS 1.3 only), verification strictness (`verify_none`, `verify_optional`, `verify_must`), and the `x509_cert_ctxt` chain of Trusted Root Certificates.
2. **`tls::detail::engine` (Cryptographic State Machine)**
   A memory-bound abstraction representing a single mbedTLS handshake and crypto state. The engine holds no network sockets. Instead, it exposes memory-buffer hooks and processes ciphertext strictly in memory using mbedTLS's non-blocking `BIO` abstractions. 
3. **`tls::stream<Stream>` (The I/O Stream Adapter)**
   The high-level frontend presented to application developers. `tls::stream` owns an underlying transport stream (like `boost::asio::ip::tcp::socket`). During an `async_read` or `async_write`, the stream bridges the `engine` and the network by actively pushing ciphertext chunks across the boundary, decrypting/encrypting them, and handing the plaintext payload over to your Boost.Asio event handlers.

---

## 2. Key Implementation Details

### The Decoupled Memory Engine (`detail::engine`)
Historically, tying TLS libraries directly to POSIX socket descriptors leads to terrible portability and threading issues. `boost::asio::tls` sidesteps this by never exposing your TCP socket to `mbedTLS`. 
The `engine` installs custom BIO (Basic I/O) memory callbacks `bio_send` and `bio_recv`. When the user requests a `stream.write()`, the stream hands the plaintext string to the `engine`, which asks `mbedTLS` to encrypt it. `mbedTLS` fires the BIO callbacks, writing purely to a local `std::vector` inside the engine. The stream then takes that populated `std::vector` and feeds it into the underlying ASIO socket. 

### Lazy Allocations & Memory Optimizations
Because standard TLS records hold up to 16KB of payload, classical implementations aggressively pre-allocate 17KB input arrays and 17KB output arrays for every single connection immediately. This costs **~34MB of upfront memory for 1,000 idle connections**. 
`boost::asio::tls` combats this with dynamic, MTU-scaled buffers. The `engine` defaults its `initial_buffer_size` to `1536` bytes (a typical TCP MTU). The `std::vector` arrays natively resize themselves up to `max_tls_record_size` incrementally **only** when an overly large TLS record is encountered on the wire, drastically minimizing idle memory overhead.

### Multi-Tenant Certificate Isolation
In older architectures, X509 Root CA stores were loaded globally into process-wide singletons. `boost::asio::tls` natively assigns `x509_cert_ctxt` CA trust chains individually to every `conf_ctxt`. In modern environments, a server SNI router can instantiate dozens of isolated `conf_ctxt` objects locally without CA boundary bleeding or singleton locks.

### Robust Hostname Verification
`rfc2818_verification` runs modern compliance logic when establishing trust contexts:
- **Zero-Recursion Validation**: The algorithm evaluates asterisk wildcards `*.domain.com` iterators using a backtracking fallback tracker rather than deep recursion, preventing malignant certificates from blowing out the operating system call stack.
- **Strict SAN Checking:** Legacy fallback lookups against the X.509 `Common Name (CN)` fields are disallowed by default, requiring names to be explicitly bound to the `Subject Alternative Name` extension block following RFC 6125.

### Move Semantics & Async Safe
The library provides $O(1)$ C++11 move-constructors (`stream(stream&&)`) and move-assignment operators. As `tls::stream` passes between memory containers, the `engine` and `stream_core` internally fix up the C-style `this` pointers bound inside the opaque `mbedTLS` hooks context to prevent dangling pointer faults.

---

## 3. Usage Guide

### A. Initialization & Setup
First, instantiate the required PSA underlying cryptographic backend, and configure a client `conf_ctxt` requiring mandatory peer verification.

```cpp
#include <boost/asio.hpp>
#include <boost/asio/tls/conf_ctxt.hpp>
#include <boost/asio/tls/stream.hpp>
#include <boost/asio/tls/rfc2818_verification.hpp>
#include <psa/crypto.h>

using namespace boost::asio;

int main() {
    // 1. Boot up mbedTLS crypto routines
    psa_crypto_init();

    // 2. Generate a local TLS Configuration Context
    tls::conf_ctxt tls_conf;
    tls_conf.setup(tls::endpoint_type::tls_client, 
                   tls::conf_ctxt::verify_must, 
                   0, "my_custom_application");

    // 3. Bind a Trusted Root CA (Isolated locally to this specific conf)
    boost::system::error_code ec;
    tls_conf.add_ca_cert("path/to/my_root_ca.pem", ec);
```

### B. Binding a Stream & Verifying Hostnames
Attach a `stream` primitive to the base configuration, then resolve and dial your downstream target.

```cpp
    io_context ioc;
    tls::stream<ip::tcp::socket> stream(ioc);

    // 1. Bind to the configuration and announce the Hostname (For SNI routing)
    stream.setup(&tls_conf, "api.example.com", ec);
    
    // 2. Lock verification algorithm to RFC 2818 guidelines
    stream.set_verify_callback(tls::rfc2818_verification("api.example.com"));

    // 3. Connect the underlying TCP Socket
    ip::tcp::resolver resolver(ioc);
    auto endpoints = resolver.resolve("api.example.com", "443", ec);
    boost::asio::connect(stream.lowest_layer(), endpoints, ec);

    // 4. Negotiate TLS Ciphers 
    stream.handshake(ec);
```

### C. Standard Read & Write
Once handshaken, interact with the stream identically to a native unencrypted TCP channel. `boost::asio` will intercept and translate traffic to/from the `tls::engine`. 

```cpp
    // Write an HTTP payload
    std::string request = "GET / HTTP/1.1\r\nHost: api.example.com\r\n\r\n";
    boost::asio::write(stream, boost::asio::buffer(request), ec);

    // Block awaiting bytes
    char reply[1024];
    size_t bytes = stream.read_some(boost::asio::buffer(reply), ec);
```

### D. Advanced: Session Resumption
To avoid the huge 2-RTT penalty and expensive RSA/EC evaluations of a full handshake handshake, you may cache session characteristics and reuse them.

```cpp
    mbedtls_ssl_session cached_session;
    mbedtls_ssl_session_init(&cached_session);

    // After a successful handshake on `stream_A`:
    if (stream_A.get_session(&cached_session)) {
        // ... Session was cacheable. Store `cached_session` locally ...
    }

    // Days later, creating a new connection towards the same hostname:
    tls::stream<ip::tcp::socket> stream_B(ioc);
    stream_B.setup(&tls_conf, "api.example.com", ec);
    
    // Attempt TLS Resumption Fast-path!
    stream_B.set_session(&cached_session);
    
    boost::asio::connect(stream_B.lowest_layer(), endpoints, ec);
    stream_B.handshake(ec); // Proceeds significantly faster
```
