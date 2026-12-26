# Security validation | SuperMarketAKD beta

**Scope:** local, single-user academic prototype. Tests used temporary SQLite instances and the application itself, without testing or attempting to compromise external servers. Only normal read requests were made to the public API.

| Control | Evidence and result |
|---|---|
| Registration, formats, and limits | 38 akdLang ASSERTs passed, including invalid fields, text controls, image paths, duplicates, and price/quantity limits. |
| Injection and separation of data/commands | All variable SQL values are JSON parameters. Registration with an apostrophe was preserved. SQL and endpoint are constant; subprocess arguments are separated without a shell. Implementation review, not a complete penetration test. |
| Stock integrity | Receipt 12, withdrawal 2; excessive withdrawal rejected. Eight concurrent withdrawals of two units against stock 10: exactly five succeeded; final stock zero and consistent history. SQLite integrity_check and foreign_key_check passed. |
| External integration | HTTPS via AKNET, mandatory certificate verification according to library documentation. Redirects disabled, fixed host, digit-only EAN, 8-second timeout, 512 KiB maximum body, and verified JSON content type. |
| Response validation | Rejected foreign currency, mismatched country/barcode, negative or excessive amounts, fractional cents, impossible/future dates, and malformed structures. Reference never replaces local price. |
| Cache/outage | Live request validated a BRL 10.49 observation (December 21, 2026). A subsequent transport failure preserved the cache. Isolated test with an unavailable proxy preserved cache and local price; no reference was fabricated when cache was absent. |
| Interface | GTK3 build, CSS, asynchronous GIO protocol, price conversion, restricted paths, and decoding all 289 thumbnails passed without a display. Full visual interactions still require graphical session testing. |
| Images | Local thumbnails only. Operator-selected PNG/JPEG import up to 16 MB and 12 MP, resized and rewritten as JPEG with a random filename. Invalid image paths rejected. Graphical file selection was not visually accepted. |

## Protections and outstanding limitations

- One external request process at a time, a five-second minimum UI interval, no automatic retries. No credentials or tokens, GET only, and no price, inventory, or personal data sent to the external service. Barcode and ordinary connection metadata are transmitted.
- Third-party reference prices may be outdated, promotional, incorrect, or unavailable. They are never treated as sale prices. Confirm product/EAN, date, and location before making commercial decisions.
- Execution assumes a trusted local directory controlled by the user. The script creates the database with umask 077. No built-in login, role-based authorization, protection against tampering by someone with file access, signed history, database encryption, or immutable audit trail. Do not expose the database file over a network.
- At the time of the inventory security validation, there was no lot or expiry management, fractional weighing, fiscal printing, NFC-e, POS integration, disaster recovery, or automated backups. A later simulated POS lab is documented in [PDVAKD.md](PDVAKD.md); it is not a commercial integration. Real multi-operator deployment requires RBAC, authentication, auditable logs, backups, retention, a controlled environment, and separate security review.
- Certificate checking, body limits, and redirect policy were checked against AKNET documentation and usage code; independent TLS/dependency audits and fuzzing were not performed. This is limited functional/security validation, not a security certification.

Validated compiler: commit `1e6d1c37e773afb30d7d61ebfea4d27eea37578d` of the akdLang repository, whose banner still identifies SV 1.0.0-alpha.1 (the frozen snapshot used for these tests). No compiler or compiler-repository changes were made.
