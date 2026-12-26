# PDVAKD | SuperMarketAKD point-of-sale integration lab

A native academic prototype exercising akdLang (AKDB, AKJSON, AKREGEX, AKSTR, AKTIME, AKCONVERT, and AKSYS) in a transactional application. C/GTK3/GIO/Cairo/Pango handles presentation, keyboard input, subprocesses, and PDF generation. The **domain logic**, including persistent carts, calculations, validation, concurrency, price revalidation, and rollback, is written in akdLang.

## Try it without risking existing inventory

From the repository root, with the compiler and GTK3 dependencies installed:

```bash
./build.sh
LAB="$(./pdv-lab.sh)"
cd "$LAB"
./run.sh &                       # SuperMarketAKD
./pdv-run.sh CAIXA-01 &           # Register A
./pdv-run.sh CAIXA-02 &           # Register B
wait
```

The lab creates an independent directory without copying the operational database or local photos. It uses the application's actual catalog. Only three products receive explicitly labeled test quantities and prices: SKU-0001, SKU-0002, and EAN 7896791904336. All others start with zero stock and unset prices. No barcode scanner or printer purchase is needed.

- Enter **SKU-0001** in both registers and press Enter to see BRL 12.99. Only one unit exists. At the first register, enter BRL 20.00 and confirm; change is BRL 7.01. The second sale is rejected without another stock deduction.
- In the inventory application, click **Atualizar estoque** (Refresh stock). The balance should be zero and the history should identify the sale by UUID.
- At a register with a completed sale, save the non-fiscal PDF receipt. A USB scanner in keyboard mode can populate the same EAN field, but physical hardware has not been validated.
- Open **Novo carrinho** (New cart). Test changed prices, item removal, insufficient payment, and cancellation.
- Each cart has a visible, persistent UUID. Closing the window does not cancel the cart. To recover an operation after closing it, run `./pdv-run.sh CAIXA-01 UUID` with the displayed identifier. The original register is recovered from the database. If necessary, retry checkout with the same payment amount without duplicating stock deductions.

To intentionally use the existing database, run the same commands in the original project root **without** creating the lab. Confirmation really changes inventory in that directory's SQLite database, even though payment is simulated. Back up important data with all applications closed before experimenting. Do not use this prototype commercially.

## Architecture and invariants

- `lib/pdv.akdl`: domain library. Adds `pdv_carrinhos` and `pdv_itens` tables; existing product, reference, and stock-history tables remain unchanged. Migration is additive and idempotent, with no existing-column changes.
- `pdv_worker.akdl`: native CLI executable for init, new, add, remove, summary, checkout, and cancel. SQLite is shared in the `dados` directory.
- `pdv_main.akdl` + `native/pdv.akdl`: akdLang entry point and FFI interface.
- `native/pdv.c`: window, EAN/SKU input, display of integer cents returned by the worker, asynchronous checkout, and local non-fiscal PDF.
- Item prices are captured and revalidated at checkout; stock is revalidated within the same transaction. There is no advance reservation. Totals and change use 64-bit integer cents, with limits of 40 distinct items, 1–1,000 units per item, and the existing maximum price.
- The transaction obtains the write lock before reading the cart. The library reuses Fcc_MOVIMENTO and the inventory trigger; failure during a deduction or final recording rolls back all deductions.
- Repeating checkout with the same UUID and payment does not deduct stock again. A mismatched payment for the same UUID is rejected, and sold/canceled carts cannot be edited.
- Scope limits: simulated cash payments only; no discounts, register closing, sale reversal, fiscal control, authorization/RBAC, TEF/PIX integration, physical printer, or PostgreSQL. The visual GTK session was not validated in the cloud. Add and checkout use asynchronous subprocesses; read and removal operations may still wait for SQLite. Add-item feedback appears immediately below the SKU/EAN field. Local SQLite and same-machine process concurrency do not constitute certification for distributed network use.

## Reproducible tests

```bash
./test-pdv.sh
./test-pdv-add.sh           # GIO + real worker, no display
./test-pdv-add.sh --visual  # GTK click and Enter, graphical session
PDV_STRESS=100 ./test-pdv.sh
python3 homologar.py
python3 homologar.py --live
```

Campaigns use disposable databases, never the user's database. POS results are saved in `evidencias-pdv-local/` with logs, JUnit, JSON, SHA-256 hashes, and a fixture PDF. Automated inventory tests remain separate. The optional Open Prices request is live, may be unavailable, and does not determine POS selling prices.

## Pending visual test plan

| ID | Step | Expected result |
|---|---|---|
| PVIS-01 | Start the lab and two registers. | Distinct windows, IDs, and shared stock. |
| PVIS-02 | Enter EAN/SKU and press Enter; add, remove, and verify total. | Cart matches the worker and does not change stock before checkout. |
| PVIS-03 | Add SKU-0001 at both registers and attempt checkout. | One sale succeeds; the other receives a warning; no negative balance. |
| PVIS-04 | Enter insufficient payment, correct it, and confirm. | Error preserves cart; correct change and state after success. |
| PVIS-05 | Save a sale PDF. | Valid non-fiscal file with SKU, items, register, total, and change. |
| PVIS-06 | Close and recover by UUID; open a new cart. | Existing sale/cart recovered without duplicates. |
| PVIS-07 | Click Refresh stock in SuperMarketAKD. | Stock and history reflect the POS deduction. |

Record screenshots and observed results. These scenarios are pending graphical interaction; they were not marked as passed on the basis of headless execution.
