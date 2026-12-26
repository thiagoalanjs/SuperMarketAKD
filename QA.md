# SuperMarketAKD | Reproducible acceptance test suite

This suite demonstrates the end-to-end business rules and integrations of a native akdLang application: GTK3 (a C bridge limited to presentation), native akdLang libraries, SQLite, and the Open Prices API. The main test harness compiles and runs real application code, using Python only for orchestration and independent SQLite inspection. All 38 domain scenarios use akdLang `ASSERT`.

## Running the suite

From the project directory with the corrective changes applied:

```bash
python3 homologar.py
python3 homologar.py --live
```

The first command does not depend on the external service. It simulates an outage and tests an explicitly identified synthetic JSON response in a disposable database. The second adds **one live HTTPS request**, which may be blocked if the service does not respond or lacks a valid observation. The reference is not a guaranteed current supermarket price.

Prerequisites: akdLang compiler on PATH, Python 3, C compiler, pkg-config, and GTK3 development headers, as documented in the README. Use `AKDLANGC` to select another compiler binary. The suite does not modify the existing database; it builds a temporary copy and creates only a results directory within the project.

## Quality gate and scenario count

- BUILD-01: build the C/GTK3 bridge and both akdLang executables.
- AKD-01 through AKD-38: 38 individual ASSERTs covering the in-memory database, domain rules, input validation, and pricing.
- INT-01 through INT-15: 15 scenarios with real processes, independent SQLite inspection, concurrency, persistence, and caching.
- GUI-01 through GUI-07: seven **headless** scenarios covering CSS parsing, monetary conversion, image filenames, decoding all 289 catalog images, asynchronous GIO subprocesses, history text, and dynamic catalog options. The 289 images are verified assets, not 289 UI test cases.
- LIVE-01: one optional scenario using the live external API.
- VIS-01 through VIS-10: ten separate manual visual scenarios, pending execution on Ubuntu (see [visual test plan](VISUAL_TEST_PLAN.md)).

There are 61 mandatory automated scenarios, or 62 with the optional live request. A scenario may contain multiple checks; internal assertions do not count as extra cases. The current harness reports APROVADO (passed), FALHOU (failed), BLOQUEADO (blocked), NÃO EXECUTADO (not run), or PENDENTE VISUAL (visual verification pending). The automated gate requires all 61 mandatory scenarios to pass. Exit status is 0 for a passed mandatory gate (including live when requested and passed), 1 for failure, and 2 when live was requested but blocked. Visual results are reported separately.

## Evidence

In `evidencias/<UTC>/`: `relatorio.html` (open in a browser), `resultado.json`, pipeline-compatible `junit.xml`, step logs with commands and exit statuses, and `fontes.sha256` for source/catalog/image traceability. The report includes binary hashes and the compiler version. The HTML table links to each log. `evidencias-correcao/` contains the actual cloud test run.

The gate is not a security certification. It verifies local invariants and rejection of incompatible inputs and external data. Authentication, RBAC, multi-user production deployment, immutable auditing, independent TLS verification, and complete visual testing remain outside this scope.
