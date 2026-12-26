# GTK3 visual acceptance test plan (Ubuntu)

The following cases **were not run graphically in the cloud**. Run them in a fresh, disposable project copy, never against an operational database. Save screenshots without third-party data. Automated evidence is recorded separately; this plan does not claim visual acceptance.

## Preparation

1. Extract the package into a new directory with the source code and catalog.
2. Install README dependencies if necessary. Run `./build.sh` and `./run.sh`.
3. Record compiler version (`akdlangc --version`), distribution, theme, screen resolution, and time. Create `evidencias-visuais/` and a `resultado-visual.csv` record (ID; result; observed; file; time).
4. Use the unique SKU `QA-VIS-001` for test registration. If registration generates a SKU automatically, record the displayed SKU. Do not use a production database. No real sales or purchases occur.

| ID | Steps | Expected result | Suggested evidence |
|---|---|---|---|
| VIS-01 | Open the window. | Dashboard cards and 289 starter products; no fabricated stock or prices; readable title. | VIS-01.png |
| VIS-02 | Open department selector, choose Padaria (Bakery); repeat with light and dark themes. | All options readable, highlighted option white on green, only selected department shown. | VIS-02-claro.png and VIS-02-escuro.png |
| VIS-03 | Search by name, SKU, and EAN; toggle Reposição (Replenishment); clear filters. | Correct matches, threshold respected, full list restored. | VIS-03.png |
| VIS-04 | Select a product with a photo and one with an illustration; open and cancel image selection. | Correct image and attribution; cancellation leaves image unchanged. | VIS-04.png |
| VIS-05 | Register a unique product named Teste de estoque in Padaria; receive 12 units and withdraw 2. | Product appears; balance 10, two history entries with +12 and -2 deltas. | VIS-05.png |
| VIS-06 | Attempt to withdraw 11 units from the VIS-05 product. | Rejection warning; balance still 10; no extra history entry. | VIS-06.png |
| VIS-07 | Save local price 12.99 for the same product; close and reopen app. | Balance 10, BRL 12.99 price, and history preserved. | VIS-07.png |
| VIS-08 | Select EAN 7896791904336; request an external reference. Change selection while waiting. | Responsive UI and spinner/status; valid reference displays source, date, and value without changing retail price. Unavailable service displays explicit cache warning or SEM DADOS (NO DATA). Reselect to verify. | VIS-08.png |
| VIS-09 | In dark theme, open Cadastrar produto (Register product). Select department, brand, packaging; enter new brand and packaging. Try duplicate SKU. Correct SKU and confirm. | Readable labels and options, inline error preserving values; new values available in a new form. | VIS-09.png |
| VIS-10 | Filter Bebidas (Beverages) and register a new Padaria item. Open history. | Filters clear after success, new SKU selected, history shows “Nenhuma movimentação realizada.” (No stock movements recorded.) | VIS-10.png |

Mark a case **PASSED** only after comparing actual and expected results; **FAILED** for discrepancies; **BLOCKED** when execution is impossible; **NOT RUN** if not tested yet. Record actual results. Do not turn an API outage into a passed live request.

## Demonstration release criteria

- Mandatory automated gate passed.
- Visual scenarios executed without blocking discrepancies.
- Live request demonstrated at least once; offline cache verified separately.
- The demonstration does not constitute commercial certification or absolute security.
