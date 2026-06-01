/*
 *  Modified from mbedtls sample program programs/ssl/ssl_client1.c,
 *  with the following copyright:
 *
 *  Copyright (C) 2006-2015, ARM Limited, All Rights Reserved
 *  SPDX-License-Identifier: Apache-2.0
 *
 *  Licensed under the Apache License, Version 2.0 (the "License"); you may
 *  not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 *  WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *  This file is part of mbed TLS (https://tls.mbed.org)
 */

#include <cstring>
#include <thread>

#include "mbedtls/platform.h"
#include "mbedtls/debug.h"

#include "boost/asio/tls/backend/mbedtls/ca_cert_loader.hpp"

#define GET_REQUEST "GET / HTTP/1.1\r\nHost: www.yahoo.com\r\nConnection: close\r\n\r\n"

#define DEBUG_LEVEL 1

namespace mbt = boost::asio::tls::backend::mbedtls;
namespace tls = boost::asio::tls;

static void my_debug(
    void *ctx, int level, const char *file, int line, const char *str)
{
  ((void) level);

  mbedtls_fprintf((FILE *)ctx, "dbg:%s@%04d: %s", file, line, str);
  fflush((FILE *)ctx);
}

void snd_req(const mbedtls_ssl_config *conf, const char *host, const char *port)
{
  mbedtls_net_context server_fd;
  mbedtls_ssl_context ssl;
  int ret, len;
  uint32_t flags;
  unsigned char buf[1024];

  // Start the connection
  mbedtls_printf("Connecting to tcp/%s/%s... ", host, port);
  fflush(stdout);

  mbedtls_net_init(&server_fd);
  if ((ret = mbedtls_net_connect(&server_fd, host, port, MBEDTLS_NET_PROTO_TCP))
    != 0)
  {
    mbedtls_printf("failed\n  ! mbedtls_net_connect returned: %d\n\n", ret);
    return;
  }

  mbedtls_printf("ok\n");

  mbedtls_ssl_init(&ssl);
  if ((ret = mbedtls_ssl_setup(&ssl, conf)) != 0) {
    mbedtls_printf("failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret);
    mbedtls_net_free(&server_fd);
    return;
  }

  if ((ret = mbedtls_ssl_set_hostname(&ssl, host)) != 0) {
    mbedtls_printf("failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret);
    mbedtls_ssl_free(&ssl);
    mbedtls_net_free(&server_fd);
    return;
  }

  mbedtls_ssl_set_bio(&ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL);

  // Handshake
  mbedtls_printf("Performing the SSL/TLS handshake ... ");
  fflush(stdout);

  while((ret = mbedtls_ssl_handshake(&ssl)) != 0) {
    if(ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
      mbedtls_printf(
          "failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n", -ret);
      mbedtls_ssl_free(&ssl);
      mbedtls_net_free(&server_fd);
      return;
    }
  }

  mbedtls_printf("ok\n");

  // Verify the server certificate
  mbedtls_printf("Verifying peer X.509 certificate ...");

  /* In real life, we probably want to bail out when ret != 0 */
  if((flags = mbedtls_ssl_get_verify_result(&ssl)) != 0) {
    char vrfy_buf[512];

    mbedtls_printf("failed\n");

    mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), " ! ", flags);

    mbedtls_printf("%s\n", vrfy_buf);
  } else {
    mbedtls_printf("ok\n");
  }

  // Write the GET request
  mbedtls_printf("> Write to server:");
  fflush(stdout);

  len = snprintf((char *) buf, sizeof(buf), GET_REQUEST);

  while((ret = mbedtls_ssl_write(&ssl, buf, len)) <= 0) {
    if(ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
      mbedtls_printf("failed\n  ! mbedtls_ssl_write returned %d\n\n", ret);
      mbedtls_ssl_free(&ssl);
      mbedtls_net_free(&server_fd);
      return;
    }
  }

  len = ret;
  mbedtls_printf("%d bytes written\n\n%s", len, (char *) buf);

  // Read the HTTP response
  mbedtls_printf("< Read from server:");
  fflush(stdout);

  do {
    len = sizeof(buf) - 1;
    memset(buf, 0, sizeof(buf));
    ret = mbedtls_ssl_read(&ssl, buf, len);

    if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
    { continue; }

    if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) {
      mbedtls_printf("peer closed\n");
      break;
    }

    if (ret < 0) {
      mbedtls_printf("failed\n  ! mbedtls_ssl_read returned %d\n\n", ret);
      break;
    }

    if (ret == 0) {
      mbedtls_printf("\n\nEOF\n\n");
      break;
    }

    len = ret;
    mbedtls_printf("%d bytes read\n\n%s", len, (char *) buf);
  } while(1);

  mbedtls_ssl_close_notify(&ssl);
  mbedtls_ssl_free(&ssl);
  mbedtls_net_free(&server_fd);
}

int main(void)
{
#if defined(MBEDTLS_DEBUG_C)
  mbedtls_debug_set_threshold(DEBUG_LEVEL);
#endif

  mbt::conf_ctxt conf;

  if (!conf.setup(tls::endpoint_type::tls_client,
      mbt::conf_ctxt::verify_mode::verify_optional, 3000)) {
    mbedtls_printf("failed\n  ! conf_ctxt::setup failed\n\n");
    return MBEDTLS_EXIT_FAILURE;
  }

  conf.set_dbg_fn(stdout, my_debug);

  mbedtls_printf("Loading the system CA certificates ..."); fflush(stdout);
  boost::system::error_code ec;
  int n = mbt::ca_cert_loader::load_system(conf, ec);
  if (n <= 0) {
    mbedtls_printf("failed\n  ! ca_cert_loader::load_system: %s\n\n",
        ec.message().c_str());
    return MBEDTLS_EXIT_FAILURE;
  }
  mbedtls_printf("ok (%d cert(s) loaded)\n", n);

  {
    std::thread tr1(snd_req, conf.get_ssl_conf(), "www.yahoo.com", "443");
    //std::thread tr2(snd_req, conf.get_ssl_conf(), "www.google.com", "443");
    tr1.join();
    //tr2.join();
  }

#if defined(_WIN32)
  mbedtls_printf(" + Press Enter to exit this program.\n");
  fflush(stdout); getchar();
#endif

  return MBEDTLS_EXIT_SUCCESS;
}
