#!/usr/bin/env python3
"""PSN Mock Server - Local stub server for PSN authentication and network status.

Uses only the Python standard library. Serves plain HTTP on 8433 and, when a
certificate can be generated (cryptography module or openssl in PATH), HTTPS on
8434 as well.
"""

import os
import shutil
import ssl
import subprocess
import threading
from http.server import HTTPServer, BaseHTTPRequestHandler
from socketserver import ThreadingMixIn

# Configuration
PORT = 8433
HTTPS_PORT = 8434
HOST = "127.0.0.1"

# PSN mock data
PSN_AUTH_RESPONSE = b"""<?xml version="1.0" encoding="UTF-8"?>
<auth>
  <status>success</status>
  <code>0</code>
  <message>Success</message>
  <user_id>NPWR90123</user_id>
  <account_id>ACCOUNT_ID_MOCK</account_id>
  <username>MockUser</username>
  <display_name>Mock User</display_name>
  <auth_token>MOCK_AUTH_TOKEN</auth_token>
</auth>"""

PSN_STATUS_RESPONSE = b"""<?xml version="1.0" encoding="UTF-8"?>
<network_status>
  <status>connected</status>
  <network_type>internet</network_type>
  <connection_type>wifi</connection_type>
  <is_online>true</is_online>
  <psn_status>signed_in</psn_status>
</network_status>"""

PSN_PROFILE_RESPONSE = b"""<?xml version="1.0" encoding="UTF-8"?>
<profile>
  <user_id>NPWR90123</user_id>
  <account_id>ACCOUNT_ID_MOCK</account_id>
  <username>MockUser</username>
  <display_name>Mock User</display_name>
  <region>US</region>
  <language>en</language>
  <profile_image>https://example.com/placeholder.png</profile_image>
</profile>"""

NP_AUTH_ERROR_RESPONSE = b"""<?xml version="1.0" encoding="UTF-8"?>
<error>
  <code>80433060</code>
  <message>Not signed in</message>
</error>"""


class PSNRequestHandler(BaseHTTPRequestHandler):
    """Handler for PSN-related requests."""

    def log_message(self, format, *args):
        """Suppress default logging."""
        pass

    def _route(self):
        path = self.path

        # Normalize path
        if path == "/":
            path = "/index.html"

        # Authentication endpoint
        if "/auth" in path or path.endswith("/auth"):
            self._send_response(200, PSN_AUTH_RESPONSE, "application/xml")
            return

        # Network status endpoint
        if "status" in path or "/network" in path:
            self._send_response(200, PSN_STATUS_RESPONSE, "application/xml")
            return

        # Profile endpoint
        if "/profile" in path:
            self._send_response(200, PSN_PROFILE_RESPONSE, "application/xml")
            return

        # Default 404
        self._send_response(404, b"Not Found", "text/plain")

    def do_GET(self):
        """Handle GET requests."""
        self._route()

    def do_POST(self):
        """Handle POST requests."""
        content_length = int(self.headers.get("Content-Length", 0))
        if content_length > 0:
            self.rfile.read(content_length)
        self._route()

    def _send_response(self, code, body, content_type):
        """Send a response with the given code, body, and content type."""
        try:
            self.send_response(code)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Server", "psn-mock/1.0")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass


class ThreadingHTTPServer(ThreadingMixIn, HTTPServer):
    """Threaded HTTP server for handling concurrent requests."""
    allow_reuse_address = True
    daemon_threads = True


def _generate_cert_with_cryptography(cert_path, key_path):
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.x509.oid import NameOID
    import datetime

    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "localhost")])
    now = datetime.datetime.now(datetime.timezone.utc)
    cert = (
        x509.CertificateBuilder()
        .subject_name(name)
        .issuer_name(name)
        .public_key(key.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(now - datetime.timedelta(days=1))
        .not_valid_after(now + datetime.timedelta(days=365))
        .add_extension(
            x509.SubjectAlternativeName([x509.DNSName("localhost")]),
            critical=False,
        )
        .sign(key, hashes.SHA256())
    )
    with open(key_path, "wb") as f:
        f.write(
            key.private_bytes(
                encoding=serialization.Encoding.PEM,
                format=serialization.PrivateFormat.TraditionalOpenSSL,
                encryption_algorithm=serialization.NoEncryption(),
            )
        )
    with open(cert_path, "wb") as f:
        f.write(cert.public_bytes(serialization.Encoding.PEM))


def create_self_signed_cert():
    """Create a self-signed certificate for HTTPS support."""
    cert_dir = os.path.dirname(os.path.abspath(__file__))
    cert_path = os.path.join(cert_dir, "server.crt")
    key_path = os.path.join(cert_dir, "server.key")

    # Check if cert already exists
    if os.path.exists(cert_path) and os.path.exists(key_path):
        return cert_path, key_path

    # Prefer the cryptography module when installed
    try:
        _generate_cert_with_cryptography(cert_path, key_path)
        return cert_path, key_path
    except Exception:
        pass

    # Fall back to openssl if it is on PATH
    openssl = shutil.which("openssl")
    if openssl:
        try:
            subprocess.run(
                [
                    openssl,
                    "req",
                    "-x509",
                    "-newkey",
                    "rsa:2048",
                    "-keyout",
                    key_path,
                    "-out",
                    cert_path,
                    "-days",
                    "365",
                    "-nodes",
                    "-subj",
                    "/CN=localhost",
                ],
                check=True,
                capture_output=True,
            )
            return cert_path, key_path
        except Exception as e:
            print(f"Warning: openssl failed to create a certificate: {e}")

    print(
        "Warning: could not generate a self-signed certificate "
        "(install Python's 'cryptography' package or put openssl on PATH)."
    )
    return None, None


def run_http_server():
    """Run the HTTP server (and HTTPS when a certificate is available)."""
    cert_path, key_path = create_self_signed_cert()

    httpd = ThreadingHTTPServer((HOST, PORT), PSNRequestHandler)

    # Setup HTTPS if certificate was generated
    https_server = None
    if cert_path and key_path:
        try:
            context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            context.load_cert_chain(certpath=cert_path, keyfile=key_path)
            https_server = ThreadingHTTPServer((HOST, HTTPS_PORT), PSNRequestHandler)
            https_server.socket = context.wrap_socket(
                https_server.socket, server_side=True
            )
        except Exception as e:
            print(f"Warning: could not start HTTPS server: {e}")
            if https_server is not None:
                https_server.server_close()
            https_server = None

    print(f"HTTP server running at http://{HOST}:{PORT}")
    if https_server is not None:
        print(f"HTTPS server running at https://{HOST}:{HTTPS_PORT}")
        print(f"Self-signed certificate: {cert_path}")
        threading.Thread(target=https_server.serve_forever, daemon=True).start()
    else:
        print("(HTTPS disabled - no certificate)")

    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        httpd.server_close()
        if https_server is not None:
            https_server.shutdown()
            https_server.server_close()


if __name__ == "__main__":
    run_http_server()
