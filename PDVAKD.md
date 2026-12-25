# PDVAKD — laboratório de integração com SuperMarketAKD

Protótipo acadêmico nativo para exigir da akdLang (AKDB, AKJSON, AKREGEX, AKSTR, AKTIME, AKCONVERT e AKSYS) em uma aplicação transacional. O C/GTK3/GIO/Cairo/Pango cuida da interface, entrada de teclado, subprocessos e PDF. O **domínio**, incluindo carrinho persistente, cálculos, validações, concorrência, revalidação de preço e rollback, está em akdLang.

## Experimente sem arriscar o estoque existente

Na raiz do repositório, com o compilador e dependências GTK3 instalados:

```bash
./build.sh
LAB="$(./pdv-lab.sh)"
cd "$LAB"
./run.sh &                       # SuperMarketAKD
./pdv-run.sh CAIXA-01 &           # Caixa A
./pdv-run.sh CAIXA-02 &           # Caixa B
wait
```

O laboratório cria uma pasta independente e não copia seu banco operacional ou fotos locais. O catálogo real é o da aplicação; somente três produtos recebem saldos e preços explicitamente de teste: SKU-0001, SKU-0002 e EAN 7896791904336. Por padrão o restante mantém saldo e preço zerados. Para o laboratório, não é necessário comprar leitor ou impressora.

- Digite **SKU-0001** nos dois PDVs, pressione Enter e veja R$ 12,99. Existe uma única unidade. No primeiro caixa, informe R$ 20,00 e confirme. O troco é R$ 7,01. No segundo, a venda é recusada sem baixa adicional.
- No estoque, clique **Atualizar estoque**; o saldo deve ser zero e o histórico deve identificar a venda pelo UUID.
- Em um caixa vendido, salve o comprovante PDF não fiscal. Um leitor USB no modo teclado pode preencher o mesmo campo de EAN, mas o periférico físico não foi homologado.
- Abra Novo carrinho; teste preço alterado, remoção, pagamento insuficiente e cancelamento.
- Cada carrinho tem UUID visível e persistente. Fechar a janela não equivale a cancelar. Para recuperar uma operação depois de fechar, execute `./pdv-run.sh CAIXA-01 UUID` usando o identificador mostrado. O caixa original é recuperado do banco. Repita a finalização com o mesmo valor se houver dúvida, sem duplicar baixas.

Para usar o banco existente intencionalmente, execute os mesmos comandos na raiz original **sem** criar o LAB. Atenção: a confirmação altera realmente o estoque SQLite desse diretório, embora o dinheiro seja simulado. Faça backup com as aplicações fechadas antes de experimentar com dados importantes. Não use este protótipo comercialmente.

## Arquitetura e invariantes

- `lib/pdv.akdl`: biblioteca de domínio. Tabelas novas `pdv_carrinhos` e `pdv_itens`; a tabela de produtos, referências e o histórico de estoque permanecem os mesmos. Migração aditiva, idempotente, sem alterar colunas existentes.
- `pdv_worker.akdl`: executável CLI nativo para os comandos init, new, add, remove, summary, checkout, cancel. SQLite compartilhado no diretório `dados`.
- `pdv_main.akdl` + `native/pdv.akdl`: entrada akdLang e interface FFI.
- `native/pdv.c`: janela, entrada EAN/SKU, exibição de centavos vindos do worker, checkout assíncrono e PDF local não fiscal.
- Preço capturado no item, revalidado na conclusão; estoque revalidado na mesma transação. Sem reserva antecipada. Os totais e troco são inteiros de 64 bits em centavos, com limites de 40 itens distintos, 1–1000 unidades por item e preço máximo já existente.
- A transação adquire o lock de escrita antes de consultar o carrinho. A biblioteca reaproveita Fcc_MOVIMENTO e o trigger de estoque; se uma baixa ou o registro final falhar, todas as baixas são revertidas.
- Repetir o checkout do mesmo UUID e mesmo pagamento não baixa estoque novamente. UUID com pagamento divergente é rejeitado; carrinhos vendidos/cancelados não podem ser editados.
- Fronteiras: pagamento exclusivamente simulado em dinheiro, sem descontos, fechamento de caixa, estorno de venda, controle fiscal, autorização/RBAC, integração TEF/PIX, impressora real ou PostgreSQL. A sessão GTK visual não foi validada na nuvem. Adicionar e finalizar usam subprocesso assíncrono; operações de leitura e remoção ainda podem aguardar o SQLite. O feedback da inclusão fica logo abaixo do campo SKU/EAN. SQLite local e concorrência de processos no mesmo computador não equivalem a certificação distribuída em rede.

## Testes reproduzíveis

```bash
./test-pdv.sh
./test-pdv-add.sh           # GIO + worker real, sem display
./test-pdv-add.sh --visual  # clique e Enter via GTK, em sessão gráfica
PDV_STRESS=100 ./test-pdv.sh
python3 homologar.py
python3 homologar.py --live
```

As campanhas usam bancos descartáveis, nunca o banco do usuário. Os resultados do PDV são salvos em `evidencias-pdv-local/`, com logs, JUnit, JSON, SHA-256 e PDF de fixture. Os testes automáticos do estoque continuam separados. A referência Open Prices é consulta real opcional, pode estar indisponível e não participa da decisão de preço no PDV.

## Roteiro visual pendente

| ID | Passo | Resultado esperado |
|---|---|---|
| PVIS-01 | Inicialize laboratório e dois caixas. | Janelas distintas, IDs e estoque compartilhado. |
| PVIS-02 | Digite EAN/SKU e Enter; adicione, remova, confira total. | Carrinho corresponde ao worker e não altera estoque antes da venda. |
| PVIS-03 | Nos dois caixas, adicione SKU-0001 e tente concluir. | Um vende; outro recebe aviso, sem saldo negativo. |
| PVIS-04 | Tente recebido insuficiente; corrija e confirme. | Erro mantém carrinho; após sucesso, troco e estado corretos. |
| PVIS-05 | Salve PDF de uma venda. | Arquivo válido, sem finalidade fiscal, com SKU, itens, caixa, total e troco. |
| PVIS-06 | Feche e recupere por UUID; abra Novo carrinho. | Venda/carrinho recuperado; não há duplicidade. |
| PVIS-07 | Clique Atualizar estoque no SuperMarketAKD. | Estoque e histórico refletem a baixa do PDV. |

Registre screenshot e resultado observado. Estes cenários estão pendentes de interação gráfica, não foram marcados como aprovados com base em execução headless.
