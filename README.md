# SuperMarketAKD | Academic beta

**An applied demonstration of [akdLang](https://github.com/thiagoalanjs/akdlang)** (Academic Knowledge Development Language), designed to exercise the language in a realistic inventory and point-of-sale workflow.

SuperMarketAKD is a native desktop application for Ubuntu/Linux. Business rules, persistence, external API integration and sales calculations are implemented in akdLang; C/GTK3/GIO provides the native presentation bridge. No web server or external database is required.

> **Project status:** Educational and experimental beta. This project showcases the language's capabilities and provides an integration-testing reference for developers. It is not a commercial or production-ready supermarket management system, and its point-of-sale payments are simulated.

## What this example demonstrates

- Modular akdLang source files and integration with native libraries.
- SQLite persistence (AKDB), external HTTP requests (AKNET) and JSON processing (AKJSON).
- Stock and price validation, transactional sales, and concurrency across multiple checkout instances.
- Native graphical interfaces through a C-based bridge, while keeping domain logic in akdLang.
- Reproducible functional and security checks, including failure paths and simulated payments.

## Screenshots

Actual desktop captures from local beta testing on December 25, 2026. The interface is shown in Brazilian Portuguese; some controls have been refined since these captures.

### Inventory management

![SuperMarketAKD inventory dashboard and product registration dialog](docs/screenshots/inventory-dashboard.png)

*Inventory dashboard: product catalog, department filters, stock movements, external price references and product registration.*

### Point of sale (PDVAKD)

![PDVAKD checkout showing a completed simulated sale and change](docs/screenshots/pdv-sale.png)

*Completed laboratory checkout: a BRL 12.99 item, BRL 20.00 in simulated cash, and BRL 7.01 in change. No real payment or fiscal document is issued.*

## Installation and usage

With the akdLang beta compiler installed and available as `akdlangc`:

```bash
sudo apt install build-essential pkg-config libgtk-3-dev python3
./build.sh
./run.sh
```

Alternatively, build with `AKDLANGC=/path/to/akdlangc ./build.sh`. SQLite creates `dados/estoque.db` on first launch. The repository contains neither a prepopulated database nor precompiled executables. Stock starts at zero and retail prices are unset; no inventory quantities or store prices are fabricated. The `run.sh` script uses umask 077.

## Features

- Starter catalog of **289 items across 12 departments**, including 209 generic product types and 80 products with barcodes returned by the external source. There are 71 product photos from Open Food Facts and 218 clearly identified original illustrations. There is no universal list of all Brazilian supermarket SKUs; the catalog is extensible.
- Search by name, SKU, or barcode; filter by department and replenishment status.
- Dashboard showing product count, available units, low stock (quantity at or below 5), and inventory value at retail prices.
- Product registration, barcode association, local PNG/JPEG photo, stock receipts and withdrawals with a reason, and product movement history.
- Retail prices stored as integer cents (zero means unset). Stock cannot become negative through supported operations.
- On-demand asynchronous external API requests. Each reference shows the observation date, location, and retrieval time. External references **never** change the retail price automatically.
- SQLite cache with an explicit warning when the external service is unavailable. Without a cache, no value is fabricated.
- Inventory tracks whole SKU/package units, including produce cataloged by 1 kg packages or individual units. It is not a fiscal or weighing system.

## Corrective update (December 25, 2026)

- Product registration uses selectors for department, brand, and packaging; brand and packaging accept new values.
- Validation against the 12 official departments; errors preserve entered form values.
- Empty history state and cache preservation when reassociating the same EAN.
- Improved dialog contrast and automatic selection of newly registered products.
- No schema migration or overwrite of the existing SQLite database.

**Validation:** 61 mandatory scenarios, one live HTTPS request, and one separate upgrade test passed. Ten visual scenarios remained pending at the time of this report. See [acceptance testing](QA.md), [campaign results](evidencias-correcao/resultado.json), [upgrade log](evidencias-correcao/07-upgrade.log), and [visual test plan](VISUAL_TEST_PLAN.md).

## PDVAKD integration (laboratory)

A second native executable connects to the same SQLite database. Carts, sales, change, and atomic stock deductions are implemented in akdLang. Payments are **simulated**, without fiscal documents. To test two registers without modifying your existing database, follow the [PDVAKD guide](PDVAKD.md). Concurrent operations can be reproduced with `./test-pdv.sh`.

## Live price API

[Open Prices](https://prices.openfoodfacts.org/api/docs), maintained by Open Food Facts, is a collaborative service. A current request does not imply a price collected today, and many barcodes may lack BRL observations. The endpoint queries barcodes with currency, country, and product-type filters. The application checks the same fields in the response, ignores incompatible observations, and displays the actual observation date.

For example, select SKU/barcode `7896791904336` (Leite Fermentado Desnatado com Preparado de Fruta) and click **Consultar preço externo** (Check external price). On December 25, 2026, the validation returned BRL 10.49, observed on December 21, 2026, at Internacional Supermercado in Cariacica (ES). During a subsequent unsuccessful request, the previous cached reference remained available. These values are not hardcoded in the application.

Generic products have no fabricated EAN. Associate a real barcode from the package before requesting a reference. If that barcode is already registered, use the existing product. The collaborative source does not replace commercial distributor, wholesaler, or contracted store price integrations.

## Architecture

```text
SuperMarketAKD/
  main.akdl            # graphical entry point
  worker.akdl          # commands and business logic
  lib/estoque.akdl     # SQLite, registration, price, movements
  lib/precos.akdl      # HTTPS API, validation, reference and cache
  native/              # FFI + GTK3/GIO, no stock or price calculations
  dados/catalogo.csv   # initial catalog and image attribution
  dados/imagens/       # local thumbnails
  testes/              # akdLang, integration and headless UI tests
  SECURITY.md          # controls, results and limitations
```

Native akdLang libraries: AKDB, AKNET, AKJSON, AKCSV, AKSTR, AKREGEX, AKCONVERT, AKTIME, AKMATH, and AKSYS. SQLite uses parameterized queries; a trigger applies stock movements and records events atomically. Price operations preserve integer cents. GTK invokes the worker as a subprocess with separate arguments; external operations do not block the window.

## Testing

After `./build.sh`:

```bash
./test.sh
# Optional: requires internet access and an available observation:
AKD_TEST_LIVE=1 ./test.sh
```

The deterministic test campaign uses temporary databases and an explicitly identified test reference, never the user's database. Live mode makes a real request and fails if the API is unavailable or no record exists. CSS, thumbnails, and the GIO protocol were also validated headlessly. The full window and click flow require confirmation in a graphical Ubuntu session; they were not visually accepted in the headless environment.

## Data sources and licenses

Product data: Open Food Facts/Open Prices, licensed under ODbL (contents under DbCL), retrieved December 25, 2026. Product images: Open Food Facts contributors, CC BY-SA; thumbnails were adapted (resized and placed on white backgrounds). For each external image, `dados/catalogo.csv` contains its URL and attribution. The EAN links to the corresponding product at https://world.openfoodfacts.org/product/EAN (replace EAN with the barcode). Remaining illustrations are original, not product photographs.

- https://openfoodfacts.github.io/documentation/docs/Product-Opener/api/tutorials/license-be-on-the-legal-side/
- https://openfoodfacts.github.io/open-prices/guides/data/
- https://creativecommons.org/licenses/by-sa/3.0/
- https://opendatacommons.org/licenses/odbl/1-0/

No images, registrations, or stock movements are uploaded to external services. Local photos remain in the application directory. Shared catalog data retains its original license; operational store data remains separate by nature and use.
