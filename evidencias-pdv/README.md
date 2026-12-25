# PDVAKD | Evidências de execução, 25/12/2026

**Gate PDV: aprovado.** 19 cenários de integração com executáveis akdLang e SQLite real descartável, 4 verificações headless de GTK/Cairo e 1 validação do laboratório isolado = **24 cenários aprovados**. Compilação dos quatro executáveis e das duas pontes C concluída.

| Campanha | Resultado |
|---|---|
| Disputa última unidade (dois caixas) | 1 venda, 1 recusa, saldo 0 |
| Repetição simultânea do mesmo UUID | 10 respostas de sucesso idempotente, somente 1 baixa |
| 100 caixas disputando 10 unidades | 10 vendas, 90 recusas por estoque insuficiente, saldo 0 |
| 1.000 vendas com até 24 processos | total 199.000 centavos, troco 1.000 centavos, saldo 0 |
| Rollback induzido na segunda baixa | primeira baixa revertida, venda permaneceu aberta; recuperação aprovada |
| Reconciliação | valores/itens/movimentos reconciliados, SQLite integrity_check e foreign_key_check OK |
| PDF | arquivo real de teste, identificado como fixture não fiscal, mesmo renderizador Cairo/Pango |
| SuperMarketAKD | 61 cenários obrigatórios aprovados; consulta Open Prices opcional bloqueada nesta execução, 10 visuais pendentes |
| PDVAKD visual | 7 fluxos a executar em sessão GTK; ambiente cloud não abriu janela. |

Os números de vendas são cargas internas aos cenários, não casos adicionais. Nenhum banco original, dinheiro ou dados pessoais foi utilizado. O arquivo PDF é evidência do renderizador, não de uma venda comercial. A consulta de preço externa é independente do preço de venda.

- `resultado-pdv.json`, `junit-pdv.xml`, `integracao.log`: resultados dos 19 cenários de integração.
- `gtk-headless.log`, `laboratorio.log`: cinco verificações adicionais.
- `fontes.sha256`, `binarios.sha256`, `ambiente.log`: rastreabilidade.
- `regressao-estoque/`: regressão executada separadamente, relatório de 61 casos obrigatórios.
- Caminhos temporários do compilador e headers foram anonimizados nos logs públicos; os resultados e hashes não foram alterados.

O gate não é homologação fiscal, comercial ou visual. Não há TEF/PIX ou equipamento físico em teste.
