# Host tests for netd. They build with the system compiler and need no iPod.
#   make -C system/netd/tests          (both tests)
#   make -C system/netd/tests tls      (the TLS memory test; needs the Mbed TLS checkout at ../../../tls/mbedtls)
BUILD := build
CC    ?= cc

MBED := $(abspath ../../../tls/mbedtls)
MBED_MODULES := aes asn1parse asn1write bignum bignum_core bignum_mod bignum_mod_raw \
    chacha20 chachapoly cipher cipher_wrap constant_time ctr_drbg ecdh ecdsa ecp ecp_curves \
    entropy entropy_poll gcm hkdf md memory_buffer_alloc oid pk pk_ecc pk_wrap pkparse \
    platform platform_util poly1305 psa_crypto psa_crypto_aead psa_crypto_cipher \
    psa_crypto_client psa_crypto_driver_wrappers_no_static psa_crypto_ecp psa_crypto_hash \
    psa_crypto_mac psa_crypto_random psa_crypto_rsa psa_crypto_slot_management psa_util \
    rsa rsa_alt_helpers sha256 sha512 ssl_ciphersuites ssl_client ssl_debug_helpers_generated \
    ssl_msg ssl_tls ssl_tls12_client ssl_tls13_client ssl_tls13_generic ssl_tls13_keys \
    x509 x509_crt pem base64
MBED_SRCS := $(addprefix $(MBED)/library/,$(addsuffix .c,$(MBED_MODULES)))

LWIP := $(abspath ../../../lwip/src/include)
# port/ is not on the include path: its assert.h, stdio.h and time.h stand in for the
# iPod's missing libc and would hide the host's.
TLS_FLAGS := -std=gnu99 -O1 -w -I.. -I../../../sdk -Ihost_include -I$(MBED)/include -I$(MBED)/library -I$(LWIP) \
             -include host_shims.h '-DMBEDTLS_CONFIG_FILE="port/netd_mbedtls_config.h"'

all: bnep tls

bnep: $(BUILD)/test_bnep
	$(BUILD)/test_bnep

$(BUILD)/test_bnep: test_bnep.c ../bnep.c ../bnep.h
	@mkdir -p $(BUILD)
	$(CC) -std=c99 -Wall -Wextra -I.. -o $@ test_bnep.c ../bnep.c

tls: $(BUILD)/test_tls_arena
	$(BUILD)/test_tls_arena

$(BUILD)/test_tls_arena: test_tls_arena.c ../netd_tls.c ../tls_roots.c host_shims.c $(MBED_SRCS)
	@mkdir -p $(BUILD)
	$(CC) $(TLS_FLAGS) -o $@ test_tls_arena.c ../netd_tls.c ../tls_roots.c host_shims.c $(MBED_SRCS)

clean:
	rm -rf $(BUILD)
.PHONY: all bnep tls clean
