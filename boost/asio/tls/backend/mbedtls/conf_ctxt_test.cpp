#include <gtest/gtest.h>
#include "boost/asio/tls/handshake_type.hpp"
#include "boost/asio/tls/backend/mbedtls/conf_ctxt.hpp"
#include "boost/asio/tls/certs/google_cert_v3.hpp"
#include "boost/asio/tls/certs/digicert_ha_ev_root_ca.hpp"

using namespace boost::asio::tls;
using namespace boost::asio::tls::backend::mbedtls;

TEST(ConfCtxtTest, MultiTenantCAIsolation) {
  boost::asio::tls::backend::mbedtls::conf_ctxt conf_a;
  boost::asio::tls::backend::mbedtls::conf_ctxt conf_b;

  // Initialize two completely separate configurations for two different tenants.
  EXPECT_TRUE(conf_a.setup(boost::asio::tls::endpoint_type::tls_client, boost::asio::tls::backend::mbedtls::conf_ctxt::verify_none, 0, "tenant_a"));
  EXPECT_TRUE(conf_b.setup(boost::asio::tls::endpoint_type::tls_client, boost::asio::tls::backend::mbedtls::conf_ctxt::verify_none, 0, "tenant_b"));

  // Verify they both have blank CA lists natively.
  ASSERT_EQ(conf_a.get_native_ca_chain()->version, 0);
  ASSERT_EQ(conf_b.get_native_ca_chain()->version, 0);

  // Add the Google root certificate to Tenant A's trust store.
  int added_a = conf_a.add_ca_cert((const unsigned char*)google_cert_v3, sizeof(google_cert_v3));
  EXPECT_GT(added_a, 0);

  // Tenant A must now have a parsed cert. Tenant B MUST remain absolutely isolated.
  EXPECT_GT(conf_a.get_native_ca_chain()->version, 0);
  EXPECT_EQ(conf_b.get_native_ca_chain()->version, 0);

  // Add a different root certificate (Digicert) to Tenant B's trust store.
  int added_b = conf_b.add_ca_cert((const unsigned char*)digicert_ha_ev_root_ca, sizeof(digicert_ha_ev_root_ca));
  EXPECT_GT(added_b, 0);

  // Now both have chains, but they must point to independent configurations.
  EXPECT_GT(conf_a.get_native_ca_chain()->version, 0);
  EXPECT_GT(conf_b.get_native_ca_chain()->version, 0);
  EXPECT_NE(conf_a.get_native_ca_chain(), conf_b.get_native_ca_chain());
}
