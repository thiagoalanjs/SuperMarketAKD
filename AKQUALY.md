# AKQUALY no SuperMarketAKD

Suíte nativa em `testes/test_akqualy.akdl`, com 28 casos escritos em akdLang e executados por `Fcc_TEST`. Importa diretamente as bibliotecas de produção `estoque`, `precos` e `pdv`. Cada caso que usa persistência cria um SQLite em memória independente; não abre `dados/estoque.db`.

## Execução

Requer compilador akdLang atualizado com AKQUALY e runtime SQLite disponível. Na raiz do SuperMarketAKD:

```bash
./test-akqualy.sh
# Ou informe o compilador recém-compilado:
AKDLANGC="$HOME/Área de trabalho/akade-lang/akdlangc" ./test-akqualy.sh
```

Não é necessário GTK, o build da aplicação, conexão com API externa ou catálogo de imagens para esta suíte. O runner compila um binário temporário e executa nos modos normal e GC stress. Gera em `evidencias-akqualy-local/<execucao>/` os arquivos `ambiente.log`, `build.log` e, por modo, `resultado.json`, `junit.xml`, `execucao.log` e `exit-code.txt`. Qualquer falha ou teste ignorado torna a execução reprovada.

| Área | Casos |
|---|---:|
| Cadastro | 6 |
| Estoque | 5 |
| Preço local | 2 |
| Validação de respostas externas (fixtures JSON) | 6 |
| PDV | 9 |
| Total | 28 |

Verifica saldo, histórico, preço, troco, cancelamento, idempotência e rejeições no fechamento. PDV-08 simula dois carrinhos disputando as mesmas unidades **sequencialmente**; não é teste de concorrência real.

## Evidência inicial

Compilador fonte: `thiagoalanjs/akade-lang@9a34631acfbd313b66d33543df4764eed38154cf`. Aplicação: `thiagoalanjs/SuperMarketAKD@b7a4ef1896a158174ac23b52994f40d1967c2606`.

- Normal: 28/28, exit 0.
- GC stress: 28/28, exit 0.
- Controle negativo (cópia temporária, troco esperado alterado de 402 para 403 centavos): 27/28, exit 1; JUnit registrou falha em PDV-02. A suíte publicada conserva o valor correto.

Esta suíte complementa os testes existentes. Não substitui testes gráficos GTK, concorrência de processos, testes de rede real, segurança abrangente ou integração fiscal/pagamentos.
