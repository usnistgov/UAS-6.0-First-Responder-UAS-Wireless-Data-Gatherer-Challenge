#include "secrets.h"

// Temporary secrets: put these in only for the one-time provision build.
// After provisioning, delete this file or keep it outside your repo.

// Sanitize PEM strings before storing in NVS.
// Fixes common copy/paste issues: CRLF, stray \r, BOM, trailing spaces, hidden chars at ends of lines.
static String sanitizePem(const char *pem) {
  String s = String(pem);

  // Normalize Windows line endings
  s.replace("\r\n", "\n");
  s.replace("\r", "\n");

  // Remove UTF-8 BOM if present (EF BB BF)
  if (s.length() >= 3 &&
      (uint8_t)s[0] == 0xEF &&
      (uint8_t)s[1] == 0xBB &&
      (uint8_t)s[2] == 0xBF) {
    s.remove(0, 3);
  }

  // Trim global whitespace
  s.trim();

  // Trim whitespace at the end of each line (and remove accidental indentation)
  String out;
  out.reserve(s.length() + 4);
  int start = 0;
  while (start < s.length()) {
    int end = s.indexOf('\n', start);
    if (end < 0) end = s.length();
    String line = s.substring(start, end);
    line.trim();
    out += line;
    out += "\n";
    start = end + 1;
  }
  // Canonicalize PEM delimiter lines (remove extra spaces people accidentally paste)
  out.replace("-----BEGIN  CERTIFICATE-----", "-----BEGIN CERTIFICATE-----");
  out.replace("-----END  CERTIFICATE-----",   "-----END CERTIFICATE-----");

  out.replace("-----BEGIN  PRIVATE KEY-----", "-----BEGIN PRIVATE KEY-----");
  out.replace("-----END  PRIVATE KEY-----",   "-----END PRIVATE KEY-----");

  out.replace("-----BEGIN  RSA PRIVATE KEY-----", "-----BEGIN RSA PRIVATE KEY-----");
  out.replace("-----END  RSA PRIVATE KEY-----",   "-----END RSA PRIVATE KEY-----");


  return out;
}

// NTP WiFi (internet connected)
static const char *PROV_NTP_SSID = "UAS_NTP";
static const char *PROV_NTP_PSK  = "REDACTED";

// UAS6 WiFi (operational network)
static const char *PROV_UAS6_SSID = "uas6";
static const char *PROV_UAS6_PSK  = "REDACTED";

// PEM blocks: keep them exactly as PEM with newlines.
static const char *PROV_CA_PEM = R"PEM(
-----BEGIN CERTIFICATE-----
PLACE CA CERT HERE
-----END CERTIFICATE-----
)PEM";

static const char *PROV_CLIENT_CERT_PEM = R"PEM(
-----BEGIN CERTIFICATE-----
PLACE CLIENT CERT HERE
-----END CERTIFICATE-----
)PEM";

static const char *PROV_CLIENT_KEY_PEM = R"PEM(
-----BEGIN PRIVATE KEY-----
PLACE CLIENT PRIVATE KEY HERE
-----END PRIVATE KEY-----
)PEM";

void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("FoxNode Provision Build: writing secrets to NVS");

  if (!secretsInit()) {
    Serial.println("ERROR: secretsInit failed");
    while (true) delay(1000);
  }

  // Guard: do not overwrite if already provisioned
  if (secretsHasWiFi(WifiProfile::NTP) && secretsHasWiFi(WifiProfile::UAS6) && secretsHasMtls()) {
    Serial.println("Secrets already provisioned. Not overwriting.");
    Serial.println("If you want to rotate secrets, call secretsClearAll() then reflash.");
    while (true) delay(1000);
  }

  bool ok1 = secretsSetWiFi(WifiProfile::NTP,  PROV_NTP_SSID,  PROV_NTP_PSK);
  bool ok2 = secretsSetWiFi(WifiProfile::UAS6, PROV_UAS6_SSID, PROV_UAS6_PSK);

  // Sanitize PEM to remove CRLF / stray characters that can break mbedTLS parsing.
  String ca  = sanitizePem(PROV_CA_PEM);
  String crt = sanitizePem(PROV_CLIENT_CERT_PEM);
  String key = sanitizePem(PROV_CLIENT_KEY_PEM);

  bool ok3 = secretsSetMtls(ca, crt, key);

  Serial.printf("WiFi NTP write:  %s\n", ok1 ? "OK" : "FAIL");
  Serial.printf("WiFi UAS6 write: %s\n", ok2 ? "OK" : "FAIL");
  Serial.printf("mTLS write:      %s\n", ok3 ? "OK" : "FAIL");

  if (ok1 && ok2 && ok3) {
    Serial.println("Provisioning complete. Next: flash the normal FoxNode firmware.");
  } else {
    Serial.println("Provisioning failed. Check NVS capacity and PEM sizes.");
  }

  while (true) delay(1000);
}

void loop() {}